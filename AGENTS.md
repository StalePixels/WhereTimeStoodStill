# WhereTimeStoodStill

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
- `make` builds `build/debug/WhereTimeStoodStill.nex`. `make release` builds `build/release/WhereTimeStoodStill.nex`,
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

It is a new engine that plays the original from the player's disk image. `docs/map.md` says what is in that file and how the original plays. Read it first.

| Path | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start: the original's memory, the art, the interrupt |
| `src/play.c` | main memory | a game: its start, a pass, the time, the clock, the controls, and the calls from one bank of the rules to the other |
| `src/rules/` | banks 16 and 19, `shared.c` in main memory | the rules |
| `src/load/` | bank 18 | the start: it paints the scenery and the people |
| `src/view/` | bank 17; `panel.c` and `title.c` in bank 22 | the plateau, people, what hides them, shots; the panel, the menus, the messages, the first page |
| `src/tune/` | bank 23 | the music and the effects |
| `src/ground0/` to `ground3/`, `data/` | banks 100 to 103 | what is ground and what is an object, for each pixel of the scenery |
| `tools/map/` | | the map of the disk, and the decoders of its pictures |
| `tools/art/paint.py` | | the colours of the scenery |

**The rules change the state and never the picture. The picture reads the state and never changes it.** The state is that of the original, at its addresses: `B3(a)` is a byte of the original's bank 3, `L8D(a)` a variable at 0x8D.., and `RECS` the eight who are near. `src/rules/rules.h` names them, and the order of a pass is in `pass` of `src/play.c`. There is no picture and no time in `src/rules/`.

**Faults of the original are kept**, with a comment at each. `docs/map.md` lists them.

**Memory.** The program needs 2 MB. Nothing reads the card after the start, so the ROM is out from then on. `src/game.h` has the pages. While the rules run, bank 3 of the original is in MMU0 and MMU1 and bank 1 in MMU2 and MMU3: `orig_in`. The view uses MMU2 and MMU3 as windows, so the rules call `orig_in` again before each pass.

**Two banks of rules.** `src/rules/rules.lst` and `src/acts/acts.lst` say which file is in which. What both need is in `shared.c`. For the few other calls `play.c` has `far_leaves`, `far_comes`, `far_ground` and `far_free`, which go through main memory.

**Time.** `time_of_pass` works out how long the original takes for a pass, from who is near and whether the window moves. `pass_shown` takes frames from that until it is used up. On each frame the view puts the window and the people between their last place and the new one.

**The plateau** scrolls with the offset registers of Layer 2. The picture of 256 x 192 wraps, and `need` in `world.c` draws only the columns and rows of cells that come in. All 512 large tiles are in RAM in colour. Where two maps meet their scenery differs a little, so the window is drawn again there, as in the original.

**The paint.** `scenery` in `load.c` gives each pixel a colour from the material of its large tile, from whether the original has it set, from whether the one above and left of it is set, and from a texture. `data/ground*.bin` says which pixels are ground. Run `python3 tools/art/paint.py` after a change to the materials or colours: it writes `src/load/looks.h`, `src/view/colours.h` and `data/`. `figures` does the same for people, with a colour for each part of the body.

**People and things.** `figures_list` makes a list from back to front after a pass. `figures_make` prepares the sprites of one picture in the set of patterns that is not shown, and `figures_send` shows it. When a mask is over someone, `tile_cover` takes the hidden pixels out of a copy.

**The tilemap** has the frame, the panel, the menus and the messages, above the sprites. `src/view/panel.h` has its tiles. `now` is the whole screen after a pass, and only cells that are another now go to the hardware.

**The sound** runs in the interrupt, 50 times in a second. The effects are heard when the music is off, as in the original.

**The loading screen** has a mask. `tools/art/loading.py` paints `art/loading/screen.png` from the original, then `tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading` write its palette and mask.

## The tools of the map

They need the disk image in `original/`, and write to `build/map/`. Run them in this order:

1. `python3 tools/map/memory.py` makes the memory of the running game, bank by bank.
2. `python3 tools/map/trace.py` follows the code and writes `code.lst`. It needs `z88dk-dis`, or its path in `Z88DK_DIS`. `python3 tools/map/show.py BANK FROM TO` prints a part of it, with `None` for the memory below 0xC000.
3. `python3 tools/map/items.py` writes `tools/map/map.json`: what each part of the file is.
4. `python3 tools/map/check.py` lists the bytes that are in no item.

`scenery.py` draws the maps and `figures.py` the people.

## Rules for a change

- In a bank, give an array a pointer at file level and use that, as the comments `WORKAROUND(z88dk #3217)` say. Never put an initialised `static` that is not `const` inside a function of a bank.
- Run `sp.py audit` after a new call between banks.
- `test/README.md` has the tests. After a change of the view, run `test/world.py` as well.
