// Runs the built more-dynamite.dll against a real dirttown.exe on 64-bit Linux. The game is mapped
// as data and never started. The game's own check is then run on a made-up site full of holes.
// Usage: test_against_game <dirttown.exe> <more-dynamite.dll>
#include "pe_map.h"
static Image game; static PatchLedger ledger; static uint8_t* stub; static int setting = -1;
static bool W(void*, uint8_t* at, const uint8_t* b, uint32_t n) { memcpy(at, b, n); return true; }
static MS void Log(const char*, const char* t) { printf("  mod says: %s\n", t); }
static MS int ConfigInt(const char*, const char* key, int fallback, int low, int high) {
    CHECK(!strcmp(key, "max_charges"));
    const int v = setting < 0 ? fallback : setting; return v < low ? low : v > high ? high : v;
}
static MS int Patch(const char*, const ModLoaderPatch* p, uint32_t n) {
    uint32_t at; return ApplyPatches(&ledger, game.base, game.code_begin, game.code_end, p, n, W, 0, &at) == PATCH_OK;
}
static MS int HookCall(const char* mod, uint32_t call, uint32_t target, void* fn, void** original) {
    ModLoaderPatch p; WriteStub(stub, fn); *original = game.base + target;
    return CallPatch(call, target, game.base, stub, &p) && Patch(mod, &p, 1);
}

static uint8_t site[0x30000];
enum { kHoles = 220, kHole = 0xa0 };
static uint8_t holes[kHoles * kHole];
template <class T> static void Put(uint8_t* p, uint32_t o, T v) { memcpy(p + o, &v, sizeof v); }

// Has `player` load holes one by one, through the game's own function. Returns how many it accepted.
static int Load(int player, int already_by_others) {
    memset(holes, 0, sizeof holes);
    for (int i = 0; i < kHoles; ++i) {
        uint8_t* h = holes + i * kHole;
        Put<float>(h, 0x30, 1.5f); Put<uint64_t>(h, 0x40, 1000 + i); Put<int32_t>(h, 0x58, -1); Put<int32_t>(h, 0x84, -1);
        if (i < already_by_others) { h[0x34] = 1; Put<int32_t>(h, 0x48, player + 1); }
    }
    auto apply = (MS uint8_t (*)(uint8_t*, uint8_t*, int))(game.base + 0xd30e30);
    int ok = 0;
    for (int i = already_by_others; i < kHoles; ++i) {
        uint8_t ask[0x80] = {}; ask[0] = 2; Put<uint64_t>(ask, 8, 1000 + i); Put<int32_t>(ask, 0x14, player);
        if (!apply(site, ask, -1)) { CHECK(!holes[i * kHole + 0x34]); break; }
        CHECK(holes[i * kHole + 0x34] == 1 && *(int32_t*)(holes + i * kHole + 0x48) == player);
        ++ok;
    }
    return ok;
}
// Follows the call that reads the limit to whatever it now reaches.
static int Limit() {
    const uint8_t* c = game.base + 0x6f380b; CHECK(c[0] == 0xe8);
    return ((MS int (*)(void*, const char*, int))(c + 5 + *(int32_t*)(c + 1)))(0, "max_charges", 3);
}
int main(int c, char** v) {
    CHECK(c == 3);
    game = Map(v[1], true); Image mod = Map(v[2], false);
    stub = (uint8_t*)mmap((void*)0x13ff00000, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    CHECK(stub != MAP_FAILED);
    // Stand-ins: log lines and the text they build do nothing, no hole is under water, and the
    // number reader answers with its fallback, as it does when the data file has no such name.
    CHECK(!strcmp((const char*)game.base + 0x1db37ea, "max_charges"));
    for (uint32_t f : { 0x1aff790u, 0x1cd0760u, 0x1cb3930u, 0x1cb6c90u, 0x1cb3910u }) game.base[f] = 0xc3;
    const uint8_t no[] = { 0x31,0xc0,0xc3 }, fallback[] = { 0x44,0x89,0xc0,0xc3 };
    memcpy(game.base + 0xd30cf0, no, 3); memcpy(game.base + 0x19ef3f0, fallback, 4);
    // The places that stop your own fourth charge must all read the one setting.
    for (uint32_t at : { 0xd35300u, 0xd35e7eu, 0xd366dbu }) { const uint8_t cmp[] = { 0x39,0x86,0xf8,0x16,0x01,0x00 }; CHECK(!memcmp(game.base + at, cmp, 6)); }
    Put<uint8_t*>(site, 0x9e8, holes); Put<uint64_t>(site, 0x9f0, kHoles); Put<float>(site, 0x116e0, 1.5f);
    Put<int32_t>(site, 0x116f8, Limit()); Put<int32_t>(site, 0x15c14, 0);

    CHECK(Limit() == 3 && Load(0, 0) == 3 && Load(1, 0) == 3 && Load(4, 9) == 3);
    puts("unmodified game: 3 each, refused at the 4th");

    auto init = (MS int (*)(const ModLoaderApi*))Export(mod, "ModLoaderInit"); CHECK(init);
    ModLoaderApi api = {}; api.build_id = game.build; api.game = game.base;
    api.Log = (decltype(api.Log))Log; api.ConfigInt = (decltype(api.ConfigInt))ConfigInt;
    api.Patch = (decltype(api.Patch))Patch; api.HookCall = (decltype(api.HookCall))HookCall;
    api.abi = 1; CHECK(!init(&api)); api.abi = 2; api.build_id = "000000000000"; CHECK(!init(&api)); api.build_id = game.build;
    CHECK(Limit() == 3 && Load(1, 0) == 3); puts("  left alone on an old loader or another game build");
    const int want = v[0] && getenv("CHARGES") ? atoi(getenv("CHARGES")) : -1; setting = want;
    CHECK(init(&api));
    const int expect = want < 0 ? 12 : want < 3 ? 3 : want > 99 ? 99 : want;
    CHECK(Limit() == expect); Put<int32_t>(site, 0x116f8, Limit());
    printf("  setting %d: you can load %d\n", want, Limit());
    for (int p = 0; p < 8; ++p) { CHECK(Load(p, 0) == 99); CHECK(Load(p, 60) == 99); }
    puts("  charges from players 1 to 8 are accepted up to 99 each, and refused after that\nall passed");
}
