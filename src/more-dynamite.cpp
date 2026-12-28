// More Dynamite: more than 3 loaded charges at once in Dirt Town.
//
// The game reads its limit from a data file, once for each site. This mod takes over that one
// read. Every player's game also counts the charges the others load, and refuses any over its
// own limit, so the mod raises that check too. Everyone in the session needs it.
// See docs/HOW_IT_WORKS.md.
#include "../sdk/mod_loader.h"

static const char kMod[] = "more-dynamite";

enum { kDefault = 12, kLowest = 3, kHighest = 99 };

// Where things are in each version of the game this mod knows.
struct Build {
    const char* id;
    uint32_t read_call, read_int;   // the call that reads the limit, and the function it calls
    // The check on a charge being loaded, by any player: mov <register>, [rsi+limit] ; mov eax, [rsi+player]
    // The limit becomes the highest number, so friends with different settings accept each other's charges.
    ModLoaderPatch check;
};
static const Build kBuilds[] = {
    { "8bc760ee0dcf",               // public, December 20 2026 (Steam 27535554)
      0x6f380b, 0x19ef3f0,
      { 0xd31030, 13, { 0x44,0x8b,0x8e,0xf8,0x16,0x01,0x00, 0x8b,0x86,0x14,0x5c,0x01,0x00 },
                      { 0x41,0xb9,kHighest,0,0,0, 0x90,     0x8b,0x86,0x14,0x5c,0x01,0x00 } } },
    { "d92831bb5c11",               // staging5, December 26 2026 (Steam 27700264)
      0x6f648e, 0x746a50,
      { 0xcb72ed, 13, { 0x44,0x8b,0x96,0x00,0xe1,0x00,0x00, 0x8b,0x86,0x14,0x1b,0x01,0x00 },
                      { 0x41,0xba,kHighest,0,0,0, 0x90,     0x8b,0x86,0x14,0x1b,0x01,0x00 } } },
};
static int g_charges = kDefault;

// The game's reader for a whole number: table, name, and what to use if the name is missing.
typedef int (*ReadIntFn)(void* table, const char* name, int fallback);
static ReadIntFn g_original;

static int MaxCharges(void*, const char*, int) { return g_charges; }

MOD_LOADER_EXPORT int ModLoaderInit(const ModLoaderApi* api) {
    if (api->abi < 2) {
        api->Log(kMod, "This mod needs a newer Backhoe. Run the newest BackhoeSetup.exe.");
        return 0;
    }
    const Build* b = 0;
    for (const Build& k : kBuilds) if (ModLoaderSame(api->build_id, k.id)) b = &k;
    if (!b) {
        api->Log(kMod, "This game build is not supported yet, so the limit stays at 3. Look for a mod update.");
        return 0;
    }
    g_charges = api->ConfigInt(kMod, "max_charges", kDefault, kLowest, kHighest);

    if (!api->Patch(kMod, &b->check, 1)) return 0;
    // If this one fails, the raised check above does nothing by itself: the game still stops you at 3.
    if (!api->HookCall(kMod, b->read_call, b->read_int, (void*)&MaxCharges, (void**)&g_original)) return 0;

    char text[] = "You can load 12 charges at once.";
    text[13] = g_charges >= 10 ? (char)('0' + g_charges / 10) : ' ';
    text[14] = (char)('0' + g_charges % 10);
    api->Log(kMod, text);
    return 1;
}
