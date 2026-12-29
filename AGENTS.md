# BartVsTheSpaceMutants

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/BartVsTheSpaceMutants.nex`. `make release` builds `build/release/BartVsTheSpaceMutants.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/game/main.c` | the start, the interrupt, the keys, and the order of the levels, passes and pictures |
| `src/game/tune.c` | the music on the first AY, the effects on the second |
| `src/game/load.c` | bank `load`, 22: the files of a level, from the two disks |
| `src/rules/` | the rules. They change the state and never draw |
| `src/view/` | bank `view`, 13: the background, the sprites, the panel and the scenes. They read the state |
| `src/fig*/` | banks 31 to 41: the colours of the figures, from `data/` |
| `tools/map/` | the map of the original, and the programs that write tables from it |
| `tools/art/` | the program that paints the figures |

`src/game/game.h` has the plan of the RAM. While a level runs, the original's bank 3 is at 0x0000 to 0x3FFF, where the ROM was, and 0x6000 to 0x7FFF is a window for every other page. So no file call is possible then. `orig_byte()`, `orig_word()` and `orig_put()` take an address of the original and find its page.

**One engine, five levels.** The original has a program for each level, and they differ in addresses and in details. Here the rules are the same code, with a table for each level. `tools/map/levels.py` and `actions.py` find the addresses in the player's files by the code around them, and write `src/rules/levels.h` and `actions.h`. `tables.c` copies the table of the level that starts to main memory. What only one level has is in `own.c`, `fair.c` (level 3), `plant.c` (level 5) and `pass.c`.

**Where the rules are.** `src/rules/rules.lst` is bank `rules`, 12. `list.c`, `bart.c` and `tables.c` are in bank `load`, because bank 12 is nearly full. Call them from bank 12 with `FAR()`, from `far.h`. The state is in `state.c`, in main memory. A variable that both banks use must be there: nothing warns when it is not.

**Things.** A thing runs a script of the original. `things.c` has the actions, and the scripts stay in the original's memory. Some of them change themselves, as in the original.

**Time.** A pass of the rules is 1/50 s. At 60 Hz one frame in six has no pass. A frame shows the state of the pass before, then the next pass runs.

**The picture.** Layer 2 has two pictures of 256 x 192. When the screen turns, the new one is painted on the hidden picture. What a script paints goes on the picture that shows. Figures are hardware sprites of 16 colours. A cache keeps their patterns, and gives the place of the one that was not used for the longest time to a new one.

**Colours of a figure.** `data/figures*.bin` has the difference between the painted figure and the original's, four bits for a pixel. Without the player's file it is noise.

**Sound.** The interrupt plays the original's tunes and effects from its own data. `loading` holds it while a file loads.

### Rules for a change

- After a change to `tools/map/actions.py` or `levels.py`, run it, then `tools/art/figures.py`, which reads `levels.h`.
- The rules compile on a computer with `-DHOST`. Keep the Next out of them. `test/README.md` says how to compare them with the original.
- Faults of the original that a player can see stay, with a comment.
- An array in a bank is made with `BANK_ARRAY` or `BANK_TABLE`, from `src/bank.h`.
- The debug build has the least room: look at `sp.py size` after a change to the rules.
