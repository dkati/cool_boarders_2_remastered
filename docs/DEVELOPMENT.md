# Development

How to build the PC game, where things are, how to test, how to make an internal release, and how to decompile and name
functions. Run every command from the repository's main folder.

**Contents**

1. [Quick start](#quick-start)
2. [Make commands](#make-commands)
3. [Where things are](#where-things-are)
4. [How the port works](#how-the-port-works)
5. [Rules for the code](#rules-for-the-code)
6. [Tests](#tests)
7. [HD pictures](#hd-pictures)
8. [Internal releases](#internal-releases)
9. [Setup for the decompilation](#setup-for-the-decompilation) (PS1 files, only if you decompile)
10. [Decompiling a function](#decompiling-a-function)
11. [Giving things real names](#giving-things-real-names)
12. [Name guide](#name-guide)

## Quick start

**You need:** Windows, [Git](https://git-scm.com/download/win) (for its shell) and `make` (`choco install make`).
No Linux, no PS1 tools and no disc are needed to build.

In PowerShell or Git Bash:

```
make setup
make
```

- `make setup` gets the compiler, once ([The compiler](#the-compiler)).
- `make` builds the game and the workshop and puts `cb2.exe` and `cb2workshop.exe` into the main folder. It stops with
  "... is running" if one of them is open: close it and try again.
- Without `make`, the same is done by `sh tools/port/get_gcc.sh`, `sh port/build.sh` and `sh editor/build.sh`. The
  programs are then in `build/`.

**To play**, the game needs your own disc image of the US version: a `.cue` with `.bin` files of 2352 bytes a sector.

- `port/discs.c` finds the discs of all three versions (US, Japanese, European) by the program on them: anywhere in
  `original_rom/`, or beside the game and in the folders there.
- Without one, `port/first_start.c` asks for it. You can also drop the image on the exe; that one is kept in `cb2.ini`.
- The settings in `cb2.ini` are explained in the workshop's Settings tab.

## Make commands

`make help` lists them. None of them touches your discs, saves, boards, settings or playlist.

| Command | What it does |
| --- | --- |
| `make setup` | Get the compiler (once, 112 MB) |
| `make` | Build the game and the workshop |
| `make game` / `make workshop` | Only `cb2.exe` / only `cb2workshop.exe` |
| `make test` | Test without playing (needs the discs in `original_rom/`) |
| `make check` | Everything: both compilers, the PS1 files, all tests |
| `make release` | The two zips of a release in `release/`: the game, and the HD pictures ([below](#internal-releases)) |
| `make clean` | Delete what was built. In `release/` only `dkatis_test_files.zip` stays; the rest, the zips of `make release` too, goes to the Recycle Bin |
| `make distclean` | `make clean`, plus the PS1 build and the split assembly |
| `make ps1` | Build the PS1 files and compare them with the disc (WSL) |

## Where things are

| Folder | What is in it |
| --- | --- |
| `src/` | The game, decompiled to C: `src/game.c` and `src/game/` the main program, `src/ovl/` the overlays, `src/ovl/shared/` the race code (one file per function) |
| `include/` | Headers shared by the PS1 and PC builds (`common.h`) |
| `port/` | The PC side: Windows, graphics, sound, discs, and the new features |
| `port/generated/` | Generated C: function addresses and variable sizes ([below](#the-generated-code)) |
| `editor/` | The workshop (`cb2workshop.exe`): boards, clothes, settings, controls, guide |
| `picker/` | `cb2pick.exe`: starts `cb2.exe --course N`, a free ride on that course (`port_picked_course` in port/platform.c) |
| `tools/` | Build scripts, the recompiler (`tools/recomp/`), tests (`tools/port/`), the HD picture tool (`tools/hd/`), release scripts, decompilation helpers |
| `asm/`, `assets/`, `build/` | Made by the build and by splat. Not in git |
| `release/` | The zips that `make release` makes. Not in git |
| `original_rom/`, `disc/` | Your disc images and their files. Never in git |
| `textures/` | HD pictures made from your discs ([below](#hd-pictures)). Never in git |

The main files of `port/`:

| File | What it does |
| --- | --- |
| `platform.c` | Window, keyboard, frame timing, test options |
| `gpu.c` | The PS1's GPU in software (always runs) |
| `video.c`, `video_shaders.h` | The same primitives drawn by Direct3D 11 in high resolution |
| `weather.c` | The weather and the time of day of a race: what falls, its light and haze (which `gpu.c` and `video_shaders.h` put in), the sound of the rain |
| `tracks.c` | The boards' lines in the snow |
| `cups.c` | The four cups, their prizes, and the PC's own progress on the memory card (the menus are in `src/ovl/cups_menu.h`) |
| `endless.c` | ENDLESS: its clock, the order of the courses, the best run, and all its numbers. The race's part is in `src/ovl/shared/endless.h` and `endless_race.h`. `CB2_ENDLESS=6` ends each course after 6 seconds, for tests |
| `challenges.c`, `challenges.h` | The three challenges of each course (the run shows them with `src/ovl/shared/challenges.h`) |
| `prize_boards.c` | The boards that are won, drawn in code |
| `hd_pictures.c` | HD versions of the game's pictures from the folder `textures` |
| `version.c` | The versions at the bottom left of the main menu: the game's from `VERSION`, the pictures' from `textures/version.txt`, which `make release` writes |
| `update.c` | Looks for a newer release on GitHub when the game starts, and asks. The tag of a release has to be its version (`1.2.0`), and `VERSION` the same. To see the question: `CB2_UPDATE=9.9.9` |
| `sound.c`, `music.c` | Voices, CD music and movie sound; the player's playlist |
| `discs.c`, `disc.c`, `cdrom.c` | Finding the discs and reading them |
| `settings.c` | `cb2.ini`, shared with the workshop |
| `state.c` | Save and load state of a paused race |
| `own_boards.c`, `board_file.h` | The player's boards |
| `clothes.c`, `own_clothes.c` | The player's clothes: their files and painting; putting them on the riders |
| `rivals.c`, `rival_*.h` | Jicchi, Nick, Kelly, Boss, Gray and Snowman as riders to choose |
| `killing_session.c` | The Japanese and European discs |
| `units.c` | Feet or metres |
| `suits.c` | The extra suits of Cindy and Irin |
| `new_grabs*.c` | The new tricks |

## How the port works

The port is a static recompilation, with hand-written C replacing it over time. It has three parts.

**1. The recompiler** (`tools/recomp/`) turns every MIPS function of the game (main program and overlays) into plain C.
That C is ugly and register-based (`r.a0 = r.s1 + 0x10;`), but a PC compiler builds it. Delay slots, overlays, jump
tables and GTE instructions are handled.

**2. The runtime** (`port/`) is the PS1 hardware the game talks to, written for the PC:

- **Memory:** 2 MB of RAM at the PS1's addresses, for what the game loads and allocates, and the scratchpad. The
  game's variables are not in it: the main program and every overlay have a block of their own
  (`tools/port/gen_vars.py`), filled from the disc when they start (`port/vars.c`).
- **GTE** (3D maths) and **GPU** (polygons, sprites): in software. `video.c` draws the same with Direct3D.
- **Disc:** files, music and movies are read straight from the disc image.
- **Controllers, window, sound output:** Windows functions. Sound is mixed in `port/sound.c`.
- **Library functions** listed in `port/native.txt` (`LoadImage`, `DrawOTag`, `CdRead`, `VSync`, `strlen`, ...):
  ordinary C functions that use the pieces above.
- **Other discs** (`port/killing_session.c`):
  - Killing Session's sectors come after those of the game's disc, and `ks_name` says which files are read from it.
    Its menu pictures (setting `killing_session_menus`) have their titles at other places; their tables are next to
    the game's own in `mode_sel.c` and `main_sel.c` (`port_other_menus`). Its SBC has only NEW and LOAD, so TIME,
    TRICK, CUPS and ENDLESS are on a panel beside it when it is open (`_other_rows`).
  - The European disc gives its songs (the game's tunes 26 to 40) and its title screen.

**3. Swap-in:** every function in `src/`, including those inside `#ifdef NON_MATCHING`, replaces its recompiled
version. All of the game is C now, so no converted PS1 code is in the program; the recompiler still makes the tables
of the functions. The PS1's board editor (`src/ovl/bdedit.c`) is only in the PS1 build: `editor/` replaces it.

**64-bit:** the program is 64-bit, but it keeps all the game's memory below 4 GB, because files, some of the game's data
and the GPU's lists hold addresses in 4 bytes. Variables with pointers in them are larger than on the PS1 and get
places of their own (`tools/port/ptrvars.py`, `gen_vars.py`, `port/vars.c`). So give arrays of pointers their length
in the C declaration.

### The generated code

`port/generated/` holds the addresses of the PS1's functions and the sizes of its variables, no game data.

- **Changing code** inside a function: nothing to do.
- **Adding or renaming a function or a variable in `src/`, or changing a structure with pointers:** make these files
  again.
  1. Do the [Setup for the decompilation](#setup-for-the-decompilation) once.
  2. Run `make ps1`, then `make`. With the PS1 files (`build/*.elf`), Python and a clang for Windows (llvm-mingw,
     `CLANG=path`) there, the build makes these files again.
  3. Commit them with your change.

### The compiler

- `make setup` downloads the [WinLibs](https://winlibs.com/) GCC 16 build (112 MB, checked with its SHA256) and unpacks
  it to `~/.local/share/winlibs-gcc-16.2.0` (about 1 GB). Set `CB2_GCC_DIR` for another place.
- It is not in this repository because GitHub takes no files over 100 MB.
- Nothing is installed in Windows: to remove it, delete the folder.
- `sh port/build.sh clang` builds with clang instead (`build/portclang/`), to see whether a problem comes from the
  compiler.

## Rules for the code

**Compiling**

- GCC builds with `-O3 -Wall -Wextra` and prints **no warnings**; keep it so. Only generated files are compiled with
  warnings off.
- "function called through a non-compatible type" means GCC turns that call into a crash.

**Memory**

- `AROUND(p)` (`include/common.h`) is for code that reaches an array from its last element, or the variable before it:
  a modern compiler assumes nothing is there. Two names for the same memory are just as dangerous, so there are none.
- The PS1 has memory at address 0, so the original sometimes goes on with a NULL pointer. The PC version must check.

**Where new things go**

- **A new setting** goes in the table in `port/settings.c` and gets its text in `editor/settings_page.c`. The game
  reads it through a small `port_...()` function there.
- **A new feature players can see** goes in the README's list with a ✅, once it was played.
- **Save states** (`port/state.c`) hold the PS1's memory and the game's variables when the race began and at the pause.
  Loading starts the race again and puts back the second.
  - A state has no code addresses, so it survives new builds.
  - It does not survive changes to the game's variables or to structures in memory (`src/`, `include/`): then old
    states are refused. Raise `STATE_VERSION` if the sizes stay the same.
  - A new variable of `Race_Loop` that lives longer than one picture goes into its list of `STATE_VAR`.
  - A choice that `port/` remembers about the player goes into `state_start`.
- **Rivals:** `port/rivals.c` makes Jicchi, Nick and Kelly from the competition's files. The game has each of them as
  one of its first riders, with `port_rival(player)` for the look, name and abilities. `port/rival_clothes.h` paints
  their new clothes; `port/rival_guests.h` does the same for Boss, Gray and Snowman in the competition.
- **Workshop:** `editor/editor.h` says what is where. It shares `port/settings.c` (cb2.ini), `port/music.c` and
  `port/clothes.c` with the game. A board's file format is in `port/board_file.h`.

## Tests

`make test` runs the tests; `make check` runs them with everything else. Each can also run alone, after
`sh port/build.sh`. They need no window and no player, and most print `0 wrong`.

| Command | What it tests |
| --- | --- |
| `sh tools/port/videotest.sh` | Direct3D (`video.c`) against the software GPU (`gpu.c`): they must agree at the PS1's size. Sample pictures in `build/videotest/` |
| `sh tools/port/soundtest.sh` | The mixed music against the disc's, and how often the sound card runs out of data |
| `sh tools/port/musictest.sh FILES...` | Plays music files through the playlist's code |
| `sh tools/port/disctest.sh` | Finding the discs: other names, other places, one big `.bin` |
| `sh tools/port/kstest.sh` | What is taken from the other discs |
| `sh tools/port/boardtest.sh [PICTURE]` | The workshop; pictures of its window in `build/boardtest/` |
| `sh tools/port/statetest.sh` | Every kind of race: save, then load with a second program whose code is at other places |
| `sh tools/port/rivaltest.sh` | The rivals as riders to choose |
| `sh tools/port/vartest.sh` | The game's variables in the PC program |
| `sh tools/port/windowtest.sh` | Minimizing the game's window again and again |
| `sh tools/port/gtetest.sh 20000` | The library functions against the PS1's, with random input. `... 20000 ps1` also those that take pointers |

### Test options

Environment variables for running the game in tests:

| Variable | What it does |
| --- | --- |
| `CB2_HEADLESS=1` | No window, no sound, no waiting |
| `CB2_MODERN=1` | With `CB2_HEADLESS`: draw with Direct3D in a hidden window (`CB2_WIDE=1`: 1280 x 720) |
| `CB2_FAST=1` | No 60 fps limit |
| `CB2_FRAMES=n` | Stop after n frames |
| `CB2_SHOT=n,n` | Screenshots at those frames, in `build/port/shot_n.bmp` |
| `CB2_INPUT=frame:button,...` | Scripted presses (`frame-frame:button` holds it) |
| `CB2_POKE=frame:addr=value,...` | Write to PS1 memory (hex) |
| `CB2_PROBE=x,y,frame` | Log what draws that pixel |
| `CB2_VRAM=file` | Dump VRAM at the end |
| `CB2_WAV=file` | Record the sound (with `CB2_HEADLESS`) |
| `CB2_COUNT=addr,...` | Count calls |
| `CB2_CARD=file` | Another memory card image |
| `CB2_STATE=file` | Another save state file |
| `CB2_ENDING=1` | Go straight to the ending of the competition |
| `CB2_VERBOSE=1..3`, `CB2_FASTCD=n` | More log; faster disc |

For example, a picture of the main menu in the modern look: the title screen is up by frame 400, and Start opens the
menu.

```
CB2_HEADLESS=1 CB2_MODERN=1 CB2_FAST=1 CB2_FRAMES=760 CB2_SHOT=750 CB2_INPUT="400:start" ./cb2.exe
```

### Controllers

The keys are in the [README](../README.md#keyboard).

- Keyboard and controllers work at the same time and can be plugged in while the game runs. The window title names the
  one pressed last.
- With two players each has their own (`share_controllers` in `port/platform.c`). With one controller, player 1 has the
  keyboard.
- Programs that show one controller as two (a PS4 pad also as an Xbox pad) confuse this: close them.
- If the buttons of another kind of pad are mixed up, make a file `controller.txt` where you start the game. `show 1`
  prints the number of each button pressed, and lines like `cross 2` set them.
- A crash writes `crash_log.txt` there.

## HD pictures

The game draws finer versions of its pictures when they are in `textures/` next to it (setting `high_quality`, on by
default). They are made from the player's own discs by an AI, [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), so
they are game data: **never commit them or put them on GitHub**. Only the tool that makes them is in the
repository.

```
pip install -r tools/hd/requirements.txt
python tools/hd/make_hd.py [menus] [riders] [rivals] [courses] [dump]
```

- Without a part it makes all of them.
- A picture that is there already is not made again, so it can be stopped and run again.
- A hand-made picture with the same name wins.
- The two AI models (85 MB) go into `build/hd/models` the first time. The disc's files are extracted into
  `build/hd/<version>/disc/`.

| File | What it does |
| --- | --- |
| `make_hd.py` | The command: finds the discs, skips what is there, runs the parts |
| `ai.py` | The AI: `anime` model for words, menus and riders, `photo` model for courses and photos |
| `psx.py` | Discs, VRAM, FBD sheets, TIM pictures, models, and the fingerprints the game uses |
| `menus.py` | The main menu (`MODE_SEL.FBD`, also the Japanese one) and the race panel (`EFCT_FR.FBD`) → `textures/ai` |
| `riders.py` | The riders in a race, in the menus, the guests and the podium → `ai riders`, `ai menu riders` |
| `rivals.py`, `rival_sheets.c` | The rivals' clothes, put together by the game's own code (`port/rivals.c`) → `ai rivals` |
| `courses.py` | Every course sheet, cut into the pieces the courses use → `ai courses` |
| `dump.py` | The pictures the game saved in `textures/dump` → `ai dump` |

### How the game finds them

(`port/hd_pictures.c`, `port/video.c`)

- **Names:** each PNG's name begins with a 16-digit fingerprint (`picture_key` in `video.c`: FNV-1a 64 of the size, the
  depth and the colours as drawn). The rest of the name is free, for your own words.
- **Course pieces** add `@page_clut_u0_v0_u1_v1` (hex), where the piece sits on its sheet, so the whole piece is drawn
  even when a polygon uses only part of it.
- **Pictures in pieces** that the game draws side by side can be one file: put the fingerprints of the pieces from
  left to right with `+` between, e.g. `78c80450645911c2+5582d3619b4b90ae splash american.png`. Each piece is cut from
  it, all the same width. The Killing Session and European title screens and the American screen with the photo are
  made like this, two halves each.
- **Skies:** each course's sky is one strip of 768 x 256 (on six pages from VRAM x 640, palette `0x7FF0`), laid round
  the dome in slices (`Sky_Draw.c`). Its HD picture is the whole strip, 3 times as wide as high, named by the
  fingerprint of the strip; `video.c` maps each slice into it. `python tools/hd/skies.py` cuts the 15 skies from the disc
  into `textures/dump/skies`, named `KEY sky SHEET.png`, ready to make finer.
- **Riders and clothes** have their own fingerprint, of the points and the palette in VRAM (`port/own_clothes.c`).
- **Folders:** every folder inside `textures` is looked into, except `textures/dump`. With two files for one
  fingerprint, the one directly in `textures` wins over one in a folder inside it.
- **When:** pictures are loaded when the game starts using them, so restart the game after changing one. A course's
  pieces are read while it loads, not when they first come into view, so the race does not stutter.
- **One file, several places:** the fingerprint is of the PS1 picture, so where the game shows the same picture twice,
  the HD file is used in both places. For example RANKING in the options and the title of the records
  screen are one file.

### textures/dump

- **What it is:** with `save_pictures` on (the workshop's **Save the game's pictures**), each new picture the game draws
  goes into `textures/dump` once, named by its fingerprint and size (`..._71x23.png`). These are the pictures at the
  PS1's size.
- **What it is for:** `make_hd.py dump` makes the AI versions of them, in `textures/ai dump`. A picture the game builds
  while running (not from a disc file) can only be found this way.
- **The game never reads it.** It is raw material: keep it to run `make_hd.py dump` again later. Delete it, if you like,
  once `ai dump` is finished. Leave it out of any copy you give someone.
- **To find a picture to edit:** look in `textures/dump` for it at the PS1's size, then take the file with the same
  fingerprint from the `ai ...` folders.

## Internal releases

Close both programs, then:

```
make release
```

It builds both programs and leaves only this in `release/` (VERSION is the number in the file `VERSION`):

| In `release/` | What it is |
| --- | --- |
| `CB2-Remaster-VERSION.zip` | `cb2.exe` and `cb2workshop.exe` (without what only a debugger reads), `README.txt` (from `tools/release_readme.txt`) and `original_rom/` with only a note in it. Disc images are never copied in |
| `hd_textures VERSION.zip` | The folder `textures/` without `textures/dump`, which the game never reads (about 500 MB) |
| `dkatis_test_files.zip` | Your own, never changed |

- **Everything else in `release/` goes to the Recycle Bin**, zips of older versions too. This happens last, only when both
  zips are made and tested. Keep nothing of yours there.
- **Change `VERSION` first.** With the old number, the zips of that version are replaced by new ones.
- **To try the script** without touching `release/`: `RELEASE_DIR=some/folder sh tools/release.sh`.
- **Not in the zips:** `saves/`, `boards/` and `clothes/`. The game and the workshop make them when they need them.
- **The version** in the read-me and on the main menu is the one in the file `VERSION`. It is written into
  `textures/version.txt` too, which is how the menu knows the version of the HD textures.
- **It builds what is in your folder now**, committed or not.

**To give it to someone:** send both zips. They unzip the game anywhere and the HD pictures into the same folder, put their own disc image (the `.cue` and all `.bin` files)
into `original_rom/` and start `cb2.exe`. If the game crashes, `crash_log.txt` next to it says where.

**Only for people you know, never on GitHub:** the HD pictures are made from the game's files, so they are not ours to
give away, and neither are disc images. Never send your disc images.

## Setup for the decompilation

Only for work on the PS1 files; the PC game does not need it.

**You need:** WSL Ubuntu (or Linux), `binutils-mips-linux-gnu`, `make`, Python 3.

1. Put your disc image in `original_rom/usa/` (the BIN/CUE set; Track 01 is the data track).
2. Extract the disc:
   ```
   python3 tools/extract_disc.py "original_rom/usa/Cool Boarders 2 (Track 01).bin" disc
   ```
   `disc/SCUS_943.58` must have SHA1 `0f49672190fead08b59abdcb0122a83864fefe32`.
3. Get the C toolchain (into `third_party/`, not in git):
   ```
   gh release download 0.17 -R decompals/old-gcc -p gcc-2.7.2-psx.tar.gz -D third_party
   mkdir -p third_party/gcc-2.7.2-psx && tar -xzf third_party/gcc-2.7.2-psx.tar.gz -C third_party/gcc-2.7.2-psx
   git clone --depth 1 https://github.com/mkst/maspsx.git third_party/maspsx
   sudo apt install cpp
   ```
4. Install splat (inside Linux/WSL) and split:
   ```
   python3 -m venv ~/.venvs/cb2
   ~/.venvs/cb2/bin/pip install -r requirements.txt
   make -f ps1.mk split
   ```
5. Build and verify. It prints `OK` for the main program and each overlay when they match (in Windows: `make ps1`):
   ```
   make -f ps1.mk
   ```
6. Only to make `symbols_psyq.txt` again, get the PsyQ signatures:
   ```
   git clone --depth 1 https://github.com/lab313ru/psx_psyq_signatures.git third_party/psx_psyq_signatures
   python3 tools/match_psyq_sigs.py match disc/SCUS_943.58 --version 370 --out symbols_psyq.txt
   ```

## Decompiling a function

Inside WSL, from the repository's folder. The tools need `third_party/m2c` and `third_party/asm-differ`.

1. **First draft:** `sh tools/m2c.sh func_XXXXXXXX` makes C from the function's assembly. For an overlay:
   `OVL=init sh tools/m2c.sh func_XXXXXXXX`.
2. **Put it in:** replace its `INCLUDE_ASM(...)` line in `src/game.c` (or `src/ovl/<name>.c`) with the cleaned-up C.
3. **Check:** `make -f ps1.mk`, then `python3 tools/check_funcs.py` (or `python3 tools/check_funcs.py ovl/init`) lists
   every function that does not match. `python3 tools/diff_func.py [--ovl init] NAME` compares one function even when
   later code has moved.
4. **Compare:** `~/.venvs/cb2/bin/python third_party/asm-differ/diff.py --format plain func_XXXXXXXX` shows the
   original and ours side by side.

A function that works but does not match yet goes inside `#ifdef NON_MATCHING`; the PC build uses it all the same.

## Giving things real names

Names like `func_80015E18` or `D_80057FBA` are addresses. To rename:

1. Write lines `OLD NEW` into a file and run `python3 tools/rename.py names.txt`. It changes the C code, the symbol
   lists and the assembly at once.
2. Run `make ps1` before `make`, because the PC build takes the addresses from the matching build.

Overlays are loaded over each other, so the same address is something else in each of them. A line
`OLD NEW OVERLAY` (for example `func_8005B6C8 RaceMenu_Input main_sel`) renames it in that overlay only.

**How to name:**

- Functions are `Topic_Action`, variables `g_Name`.
- If it is not clear what something does, it keeps its address name.
- A number or `2` at the end of a name means the same thing for another overlay.

## Name guide

Where to look for what, by name prefix.

**Main program**

| Where | What |
| --- | --- |
| `src/game/state.c` | What comes next: menus, race, ending |
| `src/game/sound.c` | Sound |
| `src/game/race_files.c` | Loading the files of a race |
| `src/game/files.c` | CD files, pictures and the heap |
| `src/game/saves.c` | The save file and what is where in it: `Card_` (memory card), `Save_` (settings and records), `AutoSave_`, `ChampSave_` (a championship; partly in `src/ovl/sbc2.c`), `GhostSave_`, `BoardSave_` |
| `src/game/pads.c`, `link.c` | Controllers; link cable |

**Overlays**

| Where | What |
| --- | --- |
| `src/ovl/init.c` | Runs once at the start: a new game's settings and records (`Setup_SetDefaults`), the memory card warning, the logos (`Logos_Show`) |
| `src/ovl/mode_sel.c` | Title, main menu, options, records |
| `src/ovl/main_sel.c` | Rider, course, board and music before a race |
| `src/ovl/ending.c` | End of the competition: awards (`End_`, `EndScene_`, `EndRider_`), the scrolling list of points (`EndList_`), what has been won (`End_ShowPrize`) |
| `src/ovl/shared/` | The race, one file per function |

**Race code** (`src/ovl/shared/`)

| Prefix | What |
| --- | --- |
| `Race_`, `Rider_`, `Camera_` | The race, the riders, the camera |
| `Ground_`, `Wall_`, `Rail_` | What the riders touch |
| `Figure_` | Moving models |
| `Computer_` | Computer riders |
| `RunRecord_` | Ghosts and replays |
| `Trick_`, `ShTrick` | Tricks and points; one jump with its points is a `ShTrick` |
| `Hud_`, `Text_`, `Font_` | What is drawn over the race |
| `Run_`, `AfterRun_`, `MatchPanel_` | The menus after a run |
| `Judges_`, `Contest_`, `Park_`, `Champ_` | Half pipe, big air, board park, championship |
| `TrickPanel_`, `Combo_` | Practice |
| `Course_` | A course: loading, pieces, mirroring, drawing |
| `Scenery_`, `Waterfall_`, `Flyer_`, `Sky_`, `Snowfall_` | Moving pictures, waterfalls, the object that flies past, sky, snowfall |
| `TrackCamera_` | The cameras beside the course |
| `NearModel_` | Models that reach past the edges of the view |

**Two layouts of a rider:** a rider's data is laid out a little differently in some overlays, so many of these
functions exist twice: `Rider_Grind2` is `Rider_Grind` for the other layouts. `src/ovl/rider.h` names the places in
that data (`RIDER_SPEED`, `RIDER_FALL`, ...) and in a `ShTrick` (`TRICK_SPIN`, ..., named after the game's own debug
display). They are right for every layout, so use them instead of numbers.

**Library variables:** `g_Gs...` belong to the graphics library (screen settings, the camera's matrix, a model's
options), `g_Mdec...` to its movie decoder. Nine variables in the race and menu code keep their address names: they
are only set and never used.
