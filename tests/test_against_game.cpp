// Runs the built more-dynamite.dll against a real dirttown.exe on 64-bit Linux. The game is mapped
// as data and never started. The game's own check is then run on a made-up site full of holes.
// Usage: test_against_game <dirttown.exe> <more-dynamite.dll>
#include "pe_map.h"
static Image game; static PatchLedger ledger; static uint8_t* stub; static int setting = -1, gap = 50, stubs = 0;
static bool W(void*, uint8_t* at, const uint8_t* b, uint32_t n) { memcpy(at, b, n); return true; }
static MS void Log(const char*, const char* t) { printf("  mod says: %s\n", t); }
static MS int ConfigInt(const char*, const char* key, int fallback, int low, int high) {
    const bool is_gap = !strcmp(key, "gap"); CHECK(is_gap || !strcmp(key, "max_charges"));
    const int v = is_gap ? gap : setting < 0 ? fallback : setting; return v < low ? low : v > high ? high : v;
}
static MS int Patch(const char*, const ModLoaderPatch* p, uint32_t n) {
    uint32_t at; return ApplyPatches(&ledger, game.base, game.code_begin, game.code_end, p, n, W, 0, &at) == PATCH_OK;
}
static MS int HookCall(const char* mod, uint32_t call, uint32_t target, void* fn, void** original) {
    ModLoaderPatch p; uint8_t* s = stub + 64 * stubs++; WriteStub(s, fn); *original = game.base + target;
    return CallPatch(call, target, game.base, s, &p) && Patch(mod, &p, 1);
}

// The same places in each version of the game.
struct Build {
    const char* id; uint32_t name, read_call, read_int, load, water; std::vector<uint32_t> quiet; uint32_t alloc;
    std::vector<std::pair<uint32_t, std::vector<uint8_t>>> own;   // what stops your own next charge: all read the one setting
    uint32_t holes; bool behind; uint32_t deepest, limit, player;
    uint32_t gap_name, gap_call, fire, on_foot, gap, tick, take, give, move;   // firing them
};
static const Build kBuilds[] = {
    { "8bc760ee0dcf", 0x1db37ea, 0x6f380b, 0x19ef3f0, 0xd30e30, 0xd30cf0, { 0x1aff790, 0x1cd0760, 0x1cb3930, 0x1cb6c90, 0x1cb3910 }, 0,
      { { 0xd35300, { 0x39,0x86,0xf8,0x16,0x01,0x00 } }, { 0xd35e7e, { 0x39,0x86,0xf8,0x16,0x01,0x00 } }, { 0xd366db, { 0x39,0x86,0xf8,0x16,0x01,0x00 } } },
      0x9e8, false, 0x116e0, 0x116f8, 0x15c14,
      0x1db3838, 0x6f391d, 0xd38380, 0xd14640, 0x5bc8, 0x174bc, 0x1cfa9f0, 0x1cfa970, 0x19cffc8 },
    { "d92831bb5c11", 0x1bae050, 0x6f648e, 0x746a50, 0xcb7110, 0xcb6fd0, { 0x197e0d0, 0xf4b500, 0x18a4bd8, 0x18a4bd0, 0x1b24c80, 0x1b24c70, 0x1b24c60, 0x1b24d70 }, 0x1b24ce0,
      { { 0xcb8f26, { 0x44,0x39,0x81,0x00,0xe1,0x00,0x00 } }, { 0xcbf980, { 0x39,0x86,0x00,0xe1,0x00,0x00 } }, { 0xcbfb26, { 0x44,0x39,0x86,0x00,0xe1,0x00,0x00 } } },
      0xad8, true, 0xe0e8, 0xe100, 0x11b14,
      0x1bae0a5, 0x6f6590, 0xcbab00, 0xc33d50, 0x3e50, 0x129e4, 0x1b24ce0, 0x1b24c60, 0x18a4bd8 },
};
static const Build* B;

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
    auto apply = (MS uint8_t (*)(uint8_t*, uint8_t*, int))(game.base + B->load);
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
    const uint8_t* c = game.base + B->read_call; CHECK(c[0] == 0xe8);
    return ((MS int (*)(void*, const char*, int))(c + 5 + *(int32_t*)(c + 1)))(0, "max_charges", 3);
}
static int Gap() {
    const uint8_t* c = game.base + B->gap_call; CHECK(c[0] == 0xe8);
    return ((MS int (*)(void*, const char*, int))(c + 5 + *(int32_t*)(c + 1)))(0, "stagger_ticks", 3);
}
static MS void* Take(uint64_t n) { return malloc(n); }
static MS void Give(void* p) { free(p); }
static MS void* Move(void* a, const void* b, uint64_t n) { return memmove(a, b, n); }
static void Jump(uint32_t at, void* to) { uint8_t c[12] = { 0x48,0xb8,0,0,0,0,0,0,0,0, 0xff,0xe0 }; memcpy(c + 2, &to, 8); memcpy(game.base + at, c, 12); }
// Presses the detonator with the game's own function. Player 0 has 24 charges, loaded in this order, player 1 has one more.
static void Fire(int ticks) {
    Jump(B->take, (void*)Take); Jump(B->give, (void*)Give); Jump(B->move, (void*)Move);
    const uint8_t yes[] = { 0xb0,1,0xc3 }; memcpy(game.base + B->on_foot, yes, 3);
    memset(holes, 0, sizeof holes);
    for (int i = 0; i < kHoles; ++i) {
        uint8_t* h = holes + i * kHole; Put<int32_t>(h, 0x84, -1);
        if (i < 25) { h[0x34] = 1; Put<int32_t>(h, 0x48, i == 24); Put<int32_t>(h, 0x80, i); }
    }
    Put<int32_t>(site, B->gap, Gap()); Put<int32_t>(site, B->tick, 1000); Put<int32_t>(site, B->player, 0);
    ((MS void (*)(uint8_t*))(game.base + B->fire))(site);
    for (int i = 0; i < kHoles; ++i) CHECK(*(int32_t*)(holes + i * kHole + 0x84) == (i < 24 ? 1000 + i * ticks : -1));
}
int main(int c, char** v) {
    CHECK(c == 3);
    game = Map(v[1], true); for (auto& k : kBuilds) if (!strcmp(k.id, game.build)) B = &k;
    CHECK(B); printf("game %s\n", game.build); Image mod = Map(v[2], false);
    stub = (uint8_t*)mmap((void*)0x13ff00000, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    CHECK(stub != MAP_FAILED);
    // Stand-ins: log lines and the text they build do nothing, no hole is under water, and the
    // number reader answers with its fallback, as it does when the data file has no such name.
    CHECK(!strcmp((const char*)game.base + B->name, "max_charges"));
    CHECK(!strcmp((const char*)game.base + B->gap_name, "stagger_ticks"));
    for (uint32_t f : B->quiet) { const uint8_t same[] = { 0x48,0x89,0xc8,0xc3 }; memcpy(game.base + f, same, 4); }   // return the first thing given
    static uint8_t scratch[4096]; if (B->alloc) { uint8_t c[] = { 0x48,0xb8,0,0,0,0,0,0,0,0, 0xc3 }; const uint8_t* s = scratch; memcpy(c + 2, &s, 8); memcpy(game.base + B->alloc, c, sizeof c); }
    const uint8_t no[] = { 0x31,0xc0,0xc3 }, fallback[] = { 0x44,0x89,0xc0,0xc3 };
    memcpy(game.base + B->water, no, 3); memcpy(game.base + B->read_int, fallback, 4);
    // The places that stop your own fourth charge must all read the one setting.
    for (auto& p : B->own) CHECK(!memcmp(game.base + p.first, p.second.data(), p.second.size()));
    static uint8_t list[0x400]; uint8_t* at = B->behind ? list : site + B->holes;
    if (B->behind) Put<uint8_t*>(site, B->holes, list);
    Put<uint8_t*>(at, 0, holes); Put<uint64_t>(at, 8, kHoles); Put<float>(site, B->deepest, 1.5f);
    Put<int32_t>(site, B->limit, Limit()); Put<int32_t>(site, B->player, 0);

    CHECK(Limit() == 3 && Load(0, 0) == 3 && Load(1, 0) == 3 && Load(4, 9) == 3);
    puts("unmodified game: 3 each, refused at the 4th");

    auto init = (MS int (*)(const ModLoaderApi*))Export(mod, "ModLoaderInit"); CHECK(init);
    ModLoaderApi api = {}; api.build_id = game.build; api.game = game.base;
    api.Log = (decltype(api.Log))Log; api.ConfigInt = (decltype(api.ConfigInt))ConfigInt;
    api.Patch = (decltype(api.Patch))Patch; api.HookCall = (decltype(api.HookCall))HookCall;
    api.abi = 1; CHECK(!init(&api)); api.abi = 2; api.build_id = "000000000000"; CHECK(!init(&api)); api.build_id = game.build;
    CHECK(Limit() == 3 && Load(1, 0) == 3); puts("  left alone on an old loader or another game build");
    const int want = v[0] && getenv("CHARGES") ? atoi(getenv("CHARGES")) : -1; setting = want;
    if (getenv("GAP")) gap = atoi(getenv("GAP"));
    CHECK(init(&api));
    const int expect = want < 0 ? 12 : want < 3 ? 3 : want > 99 ? 99 : want;
    CHECK(Limit() == expect); Put<int32_t>(site, B->limit, Limit());
    printf("  setting %d: you can load %d\n", want, Limit());
    for (int p = 0; p < 8; ++p) { CHECK(Load(p, 0) == 99); CHECK(Load(p, 60) == 99); }
    puts("  charges from players 1 to 8 are accepted up to 99 each, and refused after that");
    const int g = gap < 20 ? 20 : gap > 3000 ? 3000 : gap, ticks = g == 50 ? 3 : (g * 60 + 500) / 1000;
    Fire(ticks); printf("  gap %d: 24 charges go off %d ticks apart, in order. The friend's charge stays\nall passed\n", gap, ticks);
}
