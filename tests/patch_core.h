// All-or-nothing patching. No Windows calls in here, so the tests can run it anywhere.
#pragma once
#include "../sdk/mod_loader.h"

struct PatchedRange { uint32_t begin, end; };

struct PatchLedger {
    static const uint32_t kMax = 1024;
    PatchedRange ranges[kMax];
    uint32_t count;
};

enum PatchResult {
    PATCH_OK = 0,
    PATCH_BAD_INPUT,    // empty, too large, or outside the game's code
    PATCH_MISMATCH,     // the game does not hold the expected bytes
    PATCH_CONFLICT,     // overlaps a patch that is already in
    PATCH_WRITE_FAILED  // the memory could not be written
};

// write(ctx, address, bytes, size) returns true on success.
typedef bool (*PatchWriter)(void* ctx, uint8_t* at, const uint8_t* bytes, uint32_t size);

inline PatchResult ApplyPatches(PatchLedger* ledger, uint8_t* image, uint32_t code_begin, uint32_t code_end,
                                const ModLoaderPatch* p, uint32_t n, PatchWriter write, void* ctx,
                                uint32_t* failed_rva) {
    *failed_rva = 0;
    if (!p || !n || n > PatchLedger::kMax - ledger->count) return PATCH_BAD_INPUT;
    for (uint32_t i = 0; i < n; ++i) {
        *failed_rva = p[i].rva;
        if (!p[i].size || p[i].size > MOD_LOADER_MAX_PATCH) return PATCH_BAD_INPUT;
        if (p[i].rva < code_begin || p[i].rva >= code_end || p[i].size > code_end - p[i].rva) return PATCH_BAD_INPUT;
        const uint32_t end = p[i].rva + p[i].size;
        for (uint32_t k = 0; k < ledger->count; ++k)
            if (p[i].rva < ledger->ranges[k].end && ledger->ranges[k].begin < end) return PATCH_CONFLICT;
        for (uint32_t k = 0; k < i; ++k)
            if (p[i].rva < p[k].rva + p[k].size && p[k].rva < end) return PATCH_CONFLICT;
        for (uint32_t b = 0; b < p[i].size; ++b)
            if (image[p[i].rva + b] != p[i].expect[b]) return PATCH_MISMATCH;
    }
    for (uint32_t i = 0; i < n; ++i) {
        if (!write(ctx, image + p[i].rva, p[i].replace, p[i].size)) {
            *failed_rva = p[i].rva;
            while (i--) write(ctx, image + p[i].rva, p[i].expect, p[i].size);  // undo
            return PATCH_WRITE_FAILED;
        }
    }
    for (uint32_t i = 0; i < n; ++i) {
        PatchedRange r = { p[i].rva, p[i].rva + p[i].size };
        ledger->ranges[ledger->count++] = r;
    }
    *failed_rva = 0;
    return PATCH_OK;
}

// Works out the patch that points a call at `stub`. False if the call cannot reach that far.
// The expected bytes hold the call to target_rva, so ApplyPatches refuses anything else.
inline bool CallPatch(uint32_t call_rva, uint32_t target_rva, const uint8_t* image, const uint8_t* stub, ModLoaderPatch* out) {
    const int64_t to = (int64_t)(intptr_t)stub - (int64_t)((intptr_t)image + call_rva + 5);
    if (to < INT32_MIN || to > INT32_MAX) return false;
    const uint32_t now = target_rva - (call_rva + 5), then = (uint32_t)(int32_t)to;
    out->rva = call_rva;
    out->size = 5;
    out->expect[0] = out->replace[0] = 0xe8;
    for (int i = 0; i < 4; ++i) {
        out->expect[1 + i] = (uint8_t)(now >> (8 * i));
        out->replace[1 + i] = (uint8_t)(then >> (8 * i));
    }
    return true;
}

// jmp [rip+0] ; address. 14 bytes that reach any function from close to the game.
inline void WriteStub(uint8_t* at, const void* function) {
    static const uint8_t jump[6] = { 0xff, 0x25, 0, 0, 0, 0 };
    for (int i = 0; i < 6; ++i) at[i] = jump[i];
    for (int i = 0; i < 8; ++i) at[6 + i] = (uint8_t)((uint64_t)(uintptr_t)function >> (8 * i));
}

// The game stores its build id and version as neighbouring strings: "8bc760ee0dcf\0" "0.2.0\0".
inline bool FindBuildId(const uint8_t* s, uint64_t n, char out[13]) {
    out[0] = 0;
    for (uint64_t i = 0; i + 20 <= n; ++i) {
        if (s[i] || s[i + 13]) continue;                       // a 0 on each side of 12 characters
        uint32_t k = 0;
        for (; k < 12; ++k) {
            const uint8_t c = s[i + 1 + k];
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) break;
        }
        if (k != 12) continue;
        uint32_t dots = 0, digits = 0; uint64_t v = i + 14;    // then digits.digits.digits
        for (; v < n && s[v]; ++v) {
            if (s[v] >= '0' && s[v] <= '9') ++digits;
            else if (s[v] == '.' && digits) { ++dots; digits = 0; }
            else break;
        }
        if (v >= n || s[v] || dots != 2 || !digits) continue;
        for (k = 0; k < 12; ++k) out[k] = (char)s[i + 1 + k];
        out[12] = 0;
        return true;
    }
    return false;
}
