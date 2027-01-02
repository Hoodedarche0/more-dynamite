<img src="assets/logo.png" width="128" alt="Powder Monkey logo: a bundle of eight red sticks with a lit fuse">

# Powder Monkey

*Called More Dynamite until version 0.2.0. Its folder and its download keep the old name, so updates keep working.*

Load up to **12 charges at once** in [Dirt Town](https://store.steampowered.com/app/5275590/Dirt_Town/) instead of 3. You can pick any number from 3 to 99, and how much time there is between them.

> **Works in the game.** 12 charges confirmed on December 25 2026, playing alone. More than 12, and co-op, still need testing.

| | |
| --- | --- |
| Game build | `8bc760ee0dcf` (public, December 20 2026) and `d92831bb5c11` (staging5, December 26 2026) |
| Windows | 10 or 11, 64-bit |
| Needs | [Backhoe](https://github.com/Hoodedarche0/Backhoe), a free mod manager |
| Who installs it | **Everyone in the session**, host and guests |

## Install

1. Install [Backhoe](https://github.com/Hoodedarche0/Backhoe/releases/latest) 0.10 or newer.
2. Download [`more-dynamite.zip`](https://github.com/Hoodedarche0/more-dynamite/releases/latest). Do not unzip it.
3. Close the game, open Backhoe, and drop the zip on the window.

By hand instead: unzip it into the game's `mods` folder, so you get `mods\more-dynamite\more-dynamite.dll`.

**Blast timing (0.2.0):** set the time between charges, from 20 to 3000 thousandths of a second. The game uses 50. They go off in the order you loaded them, so load them in the order you want. Only the one who fires them needs to set it.

**Change the number:** click **Settings** on Powder Monkey in Backhoe. It counts the next time the game starts.
**Remove it:** fire your charges, save, then delete the `mods\more-dynamite` folder.

## Good to know

- **The limit is per player.** With 5 players at 12 each, the crew can load 60.
- **Friends can use different numbers.** Each player's setting is their own limit.
- **Why everyone needs it:** each player's game counts the others' charges, and without the mod it refuses the fourth.
- **Spread the holes out.** Charges go off almost together, but one by one, so a charge can clear the rock its neighbour was meant to break. In a test, charges 2 to 2.5 m apart broke about 21 m3 each, and charges 1 to 1.5 m apart about 13. A crater reaches up to 3 m out, so wider still should do better.
- **Stay back until the last one.** The game checks that you are far enough away when you press the button, not before each charge. With 24 charges half a second apart, the last goes off 11.5 seconds later.
- **Work up to big numbers.** Every blast throws rock and changes the ground for everyone. Try 6, then 12, before going higher, above all in co-op.
- **Nothing else changes.** Drilling, blast size and the safe distance stay as they are.
- A game update turns it off until the mod is updated. The game then runs normally, with 3 charges.

## Build

```
winget install LLVM.LLVM
python build.py
```

The result is `dist\more-dynamite.zip`. To check it against your own copy of the game on Linux or WSL, run `tests/run.sh /path/to/dirttown.exe`. How it works is in [docs/HOW_IT_WORKS.md](docs/HOW_IT_WORKS.md). The `sdk` folder is a copy of the one in Backhoe.

## Licence

[MIT](LICENSE). Unofficial, and not connected to Skyturns. No game files or code from other mods are included, and none should be committed here.
