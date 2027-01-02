# How More Dynamite works

Addresses are offsets from the start of `dirttown.exe`, build `8bc760ee0dcf`. "Site" is the game's object for the world you are in.

| What | Where |
| --- | --- |
| The limit, 3 unless the data file says otherwise | site `+0x116f8`, 32-bit |
| The call that reads `max_charges` when a site loads | `0x6f380b`, calls `0x19ef3f0` |
| Stops you: finding a hole, and two hints | `0xd35300`, `0xd35e7e`, `0xd366db`, `0xd37504` |
| Checks a charge from any player, also over the network | function `0xd30e30`, reads the limit at `0xd31030` |
| Fires your charges | function `0xd38380` |
| Holes | list at site `+0x9e8`, count `+0x9f0`, 0xa0 bytes each: loaded `+0x34`, player `+0x48`, order `+0x80`, fire time `+0x84` |

The mod makes two changes in memory:

1. It takes over the call that reads `max_charges` and answers with the number from `config.ini`. All the places that stop you follow it.
2. The check at `0xd31030` uses 99 instead of the setting. It runs on every player's game for every charge, so this lets players with different settings accept each other's charges. Your own limit still holds, because the game stops you before it gets there.

Only holes with your player number count towards your limit. The hole list and the list built when firing both grow as needed, so there is no fixed room to run out of. The game sets off charges one after another, with its own delay between them.

## Blast timing

When you fire, `0xd38380` sorts your charges by the order they were loaded and gives each one a fire time: now, plus its place in the row times `stagger_ticks`. That number is at site `+0x5bc8`, 3 unless the data file says otherwise, and the game runs 60 ticks a second. The call that reads it is at `0x6f391d`. The mod answers it with the gap from `config.ini`, and leaves the call alone when that is 50, the game's own. On staging5 the call is at `0x6f6590`, the number at `+0x3e50` and the function at `0xcbab00`.

Each player's game only times that player's own charges, so friends do not need the same gap.

## After a game update

Find the text `max_charges`: one place loads it, just before the call to hook. Find the text `max_charges loaded`: the check that leads there is the one to raise.

## Build `d92831bb5c11` (staging5, December 26 2026)

The same two changes, in new places: the settings call at `0x6f648e`, and the check at `0xcb72ed`, which now uses register r10d. The limit is at site+`0xe100`.
