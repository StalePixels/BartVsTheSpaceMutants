# Bart vs the Space Mutants Enhancer

The Simpsons: Bart vs. the Space Mutants of 1991 for the 128K Spectrum, by Arc Developments and Ocean, as a program of its own for the ZX Spectrum Next. It is the same game: the same five levels, rules, timing, music and sounds. The figures and the streets have the colours of the Next, nothing flickers, and the levels load without a wait for the disk. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

Aliens want to build a machine, and they need things from Springfield for it. Only Bart sees them for what they are, with his X-ray specs. Take away or cover up what they need, level by level.

<img src="docs/screenshots/fair.png" width="256" height="192" alt="Bart jumps over a ball at the fair"> <img src="docs/screenshots/street.png" width="256" height="192" alt="Bart in the street, with somebody who may be an alien"> <img src="docs/screenshots/museum.png" width="256" height="192" alt="Bart by the pictures in the museum">

## Get the game

The game is on SPUN, the Next's package manager: [Bart vs the Space Mutants Enhancer](https://spun.nextbestnetwork.com/catalogue/d4x1gi). On a Next with SPUN:

```
.spun get d4x1gi
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/d4x1gi/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/bart_vs_the_space_mutants](https://www.stalepixels.com/dev/spooge/bart_vs_the_space_mutants/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `BartVsTheSpaceMutants.nex`.
- The two sides of the original disk. The program reads its pictures, levels and tunes from them. Put them in the folder of the NEX. When they are not there and the Next is on a WiFi network, the program downloads them at the first start.

| File | Bytes | CRC32 |
|---|---|---|
| `The Simpsons - Bart Vs The Space Mutants - Side 1 (Erbe).dsk` | 216320 | `A00C2816` |
| `The Simpsons - Bart Vs The Space Mutants - Side 2 (Erbe).dsk` | 216320 | `F1CDFF77` |

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Keys |
|---|---|
| left, right | O or 6 or 1, P or 7 or 2 |
| up, down | Q or 9 or 4, A or 8 or 3 |
| fire | SPACE or 0 or 5 |

A joystick that is set to Sinclair 1 or 2 works too.

- Up jumps. Bart runs while up is held, also after the jump.
- Fire uses the spray can in level 1, the catapult in level 3 and the dart gun in level 4.
- Hold down for the objects: fire goes to the next one, and when you let go of down, Bart uses it. The X-ray specs show who is an alien.
- Up at the door of a shop goes in. There, left and right choose, fire buys and down leaves.

What an alien leaves is a letter of a name. With all the letters somebody of the family helps at the end of the level.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/BartVsTheSpaceMutants.nex
make release    build/release/BartVsTheSpaceMutants.nex
```

The build does not need the original. The tools for the figures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
