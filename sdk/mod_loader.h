// SDK for Backhoe, a mod loader for Dirt Town. One header, plain C ABI. MIT licensed.
//
// A mod is a 64-bit DLL at  <game>\mods\<name>\<name>.dll  that exports:
//
//     MOD_LOADER_EXPORT int ModLoaderInit(const ModLoaderApi* api);
//
// Return 1 if the mod is active, 0 if it chose not to run. ModLoaderInit is called
// once, early in startup, on the loader's own thread. The api pointer stays valid
// for as long as the game runs.
#pragma once
#include <stdint.h>

#define MOD_LOADER_ABI 2   // 1: loader 0.2.0   2: 0.7.0, adds HookCall
#define MOD_LOADER_MAX_PATCH 32

#ifdef __cplusplus
#define MOD_LOADER_EXPORT extern "C" __declspec(dllexport)
#else
#define MOD_LOADER_EXPORT __declspec(dllexport)
#endif

// One in-memory change. `expect` must match the running game exactly.
typedef struct ModLoaderPatch {
    uint32_t rva;                       // offset from the start of dirttown.exe
    uint32_t size;                      // bytes, 1..MOD_LOADER_MAX_PATCH
    uint8_t expect[MOD_LOADER_MAX_PATCH];   // what the game must contain now
    uint8_t replace[MOD_LOADER_MAX_PATCH];  // what to write
} ModLoaderPatch;

typedef struct ModLoaderApi {
    uint32_t abi;            // MOD_LOADER_ABI; refuse to run if it is lower than you need
    const char* build_id;    // the 12 hex digits the game shows, "" if not recognised
    uint8_t* game;           // base address of dirttown.exe

    // One line in mods\mod-loader.log
    void (*Log)(const char* mod, const char* text);

    // Applies every patch or none. Returns 1 on success. Fails, changing nothing, if
    // any expected bytes differ or another mod already patched the same place.
    int (*Patch)(const char* mod, const ModLoaderPatch* patches, uint32_t count);

    // Reads  key = value  from the [settings] section of mods\<mod>\config.ini,
    // limited to low..high. Returns fallback if the key is missing.
    int (*ConfigInt)(const char* mod, const char* key, int fallback, int low, int high);

    // ---- abi 2. Check api->abi >= 2 before using anything below.

    // Sends one call in the game's code to your function instead. call_rva is the address of a
    // 5-byte call (E8) and target_rva the game function it calls now. *original receives that
    // function, so yours can still run it. Your function must take and return exactly what the
    // game's does. Returns 1 on success. Fails, changing nothing, if the call is not there, goes
    // somewhere else, or was already taken by another mod.
    int (*HookCall)(const char* mod, uint32_t call_rva, uint32_t target_rva, void* function, void** original);
} ModLoaderApi;

#ifdef __cplusplus
static inline bool ModLoaderSame(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
#endif
