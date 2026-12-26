# More Dynamite

Load up to **12 charges at once** in [Dirt Town](https://store.steampowered.com/app/5275590/Dirt_Town/) instead of 3. You can pick any number from 3 to 99.

> **Early test build.** The mod passes automated checks against the real game file. It has not been confirmed in a running game yet.

| | |
| --- | --- |
| Game build | `8bc760ee0dcf` (public, December 20 2026, Steam 27535554) |
| Windows | 10 or 11, 64-bit |
| Needs | Mod Loader 0.7.0 or newer |
| Who installs it | **Everyone in the session**, host and guests |

## Install

1. Install Mod Loader with `ModLoaderSetup.exe`.
2. Unzip `more-dynamite.zip` into the game's `mods` folder. You should end up with `mods\more-dynamite\more-dynamite.dll`.
3. Start the game. `mods\mod-loader.log` should say `more-dynamite 0.1.0: active`.

**Change the number:** edit `max_charges` in `mods\more-dynamite\config.ini`, then restart the game.
**Remove it:** fire your charges, save, then delete the `mods\more-dynamite` folder.

## Good to know

- **The limit is per player.** With 5 players at 12 each, the crew can load 60.
- **Friends can use different numbers.** Each player's setting is their own limit.
- **Why everyone needs it:** each player's game counts the others' charges, and without the mod it refuses the fourth.
- **Work up to big numbers.** Every blast throws rock and changes the ground for everyone. Try 6, then 12, before going higher, above all in co-op.
- **Nothing else changes.** Drilling, blast size and the safe distance stay as they are.
- A game update turns it off until the mod is updated. The game then runs normally, with 3 charges.

## Build

```
winget install LLVM.LLVM
python build.py
```

The result is `dist\more-dynamite.zip`. To check it against your own copy of the game on Linux or WSL, run `tests/run.sh /path/to/dirttown.exe`. How it works is in [docs/HOW_IT_WORKS.md](docs/HOW_IT_WORKS.md). The `sdk` folder is a copy of the one in Mod Loader.

## Licence

[MIT](LICENSE). Unofficial, and not connected to Skyturns. No game files or code from other mods are included, and none should be committed here.
