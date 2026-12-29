# Tests

## The rules, on a PC

The rules in `src/rules` compile with `-DHOST`. The programs in `rules/` step them beside a trace of the original, pass by pass: they start each pass from what the original had, and compare what comes out.

| Program | What it steps |
|---|---|
| `bart.c` | Bart in level 1 |
| `things.c` | the things of level 1 |
| `levels.c` | all rules, in any level |

```
cc -DHOST -Isrc -o levels test/rules/levels.c src/rules/*.c
./levels LEVEL TRACE MEMORY [COLOURS]
```

`MEMORY` is the 64K of the original when the trace starts, with its bank 3 at C000. A row of `TRACE` for `levels.c` has 362 bytes, written when the original counts a pass:

| Offset | Bytes | What |
|---|---|---|
| 0 | 2 | number of the frame |
| 2 | 252 | the nine things |
| 254 | 84 | Bart: his parts, as things |
| 338 | 2 | the camera |
| 340 | 6 | keys, in the air, hold, count of passes, passes that he is safe, run |
| 346 | 8 | the part of the list that comes, and the part that stays |
| 354 | 4 | the floors that are near |
| 358 | 4 | how far Bart can go, left and right |

`COLOURS` has 668 bytes for each row: the colours of the picture, from 5800, and the shot of level 3. The addresses of all of these are in `docs/map.md` and `src/rules/levels.h`.

A trace has nothing of the time, the menu, or the doors and the lift of level 5. The original uses the R register for chance, so the program tries each value.

## The program, on a Next emulator

`next/stage.sh` starts the NEX from NextZXOS with pinesy-harness, does the steps that it gets, and saves pictures. `next/stage.lua` lists the steps: keys, and bytes of a variable to set or print.

```
BART_HARNESS=... test/next/stage.sh NAME "15 poke level 3;18 tap SPACE" 30 22 25 28
```
