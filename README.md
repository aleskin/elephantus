# Elephantus

A collection of short, funny mini-games in the spirit of WarioWare for 1–4 players. The game is
designed by Polina (8 years old), the code is written by an AI agent, and her dad Sasha helps.

Mini-games so far:

- **Circus elephant** (`circus`) — walk on two legs up to the hoop and jump through it with a salto.
- **Elephant on the street** (`street`) — three lanes to step between, food to eat, mice to dodge and the
  clown to beat at the end.
- **Snake and parrot** (`snake`) — the parrot rides on the snake; fly over low obstacles, slip
  under the bar, duck under the curtain with two-button combos (Up/Down).

How to play and which buttons to press — see [GAMES.md](GAMES.md) (in Russian for
now).

Version: see `Makefile.version`, history — `CHANGELOG.md`.

## Build (Linux)

Requirements: a C++20 compiler (g++ 11+), CMake 3.20+, git, make, X11/OpenGL headers for raylib.
`make deps` (or `./scripts/install-deps.sh`) installs all of them with the system package manager;
it asks for sudo when not run as root. `./scripts/install-deps.sh --dry-run` only prints the commands.

| Family | Releases | Package manager |
|---|---|---|
| Ubuntu | 22.04, 24.04, 26.04 | apt |
| Debian | 12, 13 | apt |
| RHEL / Rocky / AlmaLinux | 8, 9, 10 | dnf |
| Fedora | current releases | dnf |
| openSUSE | Leap 15.6, Leap 16.0, Tumbleweed | zypper |
| Arch Linux | rolling | pacman |

Derivatives (Linux Mint, Pop!_OS, Manjaro, …) are detected by their parent and tried with a warning.
RHEL 8 and openSUSE Leap 15.6 ship g++ older than 11: the script installs g++ 13 next to it and
prints the command to build with it, e.g. `CC=gcc-13 CXX=g++-13 make build` (first build only;
after switching compilers run `make clean`).

raylib 6.2 is downloaded and built automatically on the first build (internet needed).
GoogleTest is taken from `/usr/src/googletest`; if it is missing, it is downloaded too.

```bash
make deps     # install the packages for the build (sudo)
make build    # build into build/
make run      # build and run the game (LEVEL=3 starts the elephant at level 3)
make run-dev  # debug build: in a mini-game keys 1..9 jump to that level, R restarts it
make test     # core tests
make shots    # play the scripts and save shots to build/shots/<minigame>/ and menu screens to build/shots/screens/
make perf     # smoothness check: frame time of the optimized build; fails if 95 % of frames take over 10 ms
make package  # optimized build packed into dist/: .tar.gz, .deb (where dpkg is) and .rpm (where rpmbuild is)
```

Smoothness (`make perf`): scripts play the busiest levels of both mini-games in a hidden
window of the optimized build, every frame is really drawn, and the mean, 95 % and worst frame
times are printed. The budget is `PERF_BUDGET=10` (ms); a 60 Hz screen gives 16.7 ms per frame. The debug build shows FPS and the
worst frame of the last second in its "DEV" strip.

Sound goes through the default sound system (PulseAudio/PipeWire); without a sound device the game
runs silently. Scripts and shots (`--script`, `--screens`) do not turn the sound on.

The ringmaster voice ("Alley-oop!" before every trick, "Bravo! Bravo!" on the podium, a short
random cheer - "Super!", "Voila!", "Ole!"... - for a trick done for its own sake, a short sad
"Aww!", "Oh no!", "Oops!"... on a mistake) is in
`assets/sounds/voice/`, generated with Together AI text-to-speech from `art/voice/lines.txt`:
`make voice` makes the files again (key in `.env`), `make voice-try ID=alle_op VOICES=a,b` puts
candidates in `art/voice/candidates/`, `make voice-check` runs them back through speech
recognition, `make voice-list` lists the voices. The voice itself - a funny clown, its model,
speed and pitch - is described once in the `[voice]` section of `lines.txt`; a new
`praise_*` section is a new cheer, a new `sigh_*` section a new sad sound. Without the files the game is just silent there.

Every level names its music, one or several files of `assets/sounds/music/` (each run plays one of them
by chance), in the `music` line of its level file.
The tunes `title`, `march`, `snake`, `clown` and `street` are written as text notes in `art/music/`:
`make music` plays them with FluidSynth and the FluidR3 sound font (Ubuntu packages `fluidsynth`,
`fluid-soundfont-gm`) and needs `ffmpeg`. The build and the game do not need any of them. The other tunes are finished
files made outside this repository.

Text is drawn with `assets/fonts/Nunito-ExtraBold.ttf` (SIL OFL 1.1 license, text in
`assets/fonts/OFL.txt`); the game does not start without it.

The game looks for the `assets/` folder next to itself (release archive, installed game), then next to
its own folder (`build/../assets`), then in the current folder; or pass `--assets DIR`.

## Build (Windows 11)

The toolchain is MSYS2 with MinGW-w64 (UCRT64): g++, CMake and Ninja. Both helper scripts use
`winget`, which comes with Windows 11.

1. Install Git (in PowerShell or cmd): `winget install --id Git.Git -e`, then open a new window.
2. Get the code: `git clone https://github.com/aleskin/elephantus.git` and `cd elephantus`.
   For a private repository Git asks you to sign in to GitHub in the browser.
   Updates later: `git pull`.
3. Install the build tools (once): `scripts\windows\install-deps.cmd`. It installs Git (if
   missing) and MSYS2 into `C:\msys64`, updates MSYS2 and installs g++, CMake and Ninja.
   Another MSYS2 folder: `install-deps.cmd -Msys2 D:\msys64`.
4. Build and play:

```bat
scripts\windows\build.cmd            :: build into build\
scripts\windows\build.cmd -Run       :: build and play (-Level 3 starts the elephant at level 3)
scripts\windows\build.cmd -Dev       :: dev build: keys 1..9 jump to that level, R restarts it
scripts\windows\build.cmd -Test      :: build and run the core tests
scripts\windows\build.cmd -Clean     :: delete build\ first
```

Both `.cmd` files can also be started with a double click in Explorer; the window stays open at the
end. After the build `build\circus_elephant.exe` starts with a double click too. It has no console
window: what it cannot start without is shown in a message box, and its other messages (for example the
gamepads) are printed by the dev build, `circus_elephant_dev.exe`. The `.exe` is linked statically and
needs no extra DLLs.

On Windows the build does not stop on compiler warnings (`-DCE_WERROR=OFF`): MSYS2 brings a newer
g++ than the Linux one, and it may warn about new things. Settings and records are kept in
`%APPDATA%\elephantus`.

## Releases

Ready-to-play files are on the GitHub **Releases** page, no compiler is needed:

- **Windows installer**, `elephantus-<version>-windows-x86_64.msi` — installs for the current user without
  administrator rights into `%LOCALAPPDATA%\Programs\Elephantus` and puts the elephant on the desktop and in
  the Start menu. A newer version replaces the old one: records and settings stay, but
  numbers changed in the installed `assets/config.txt` go back to the usual ones. Remove it in Settings → Apps.
- **Linux packages**, `.deb` (Ubuntu 22.04, Debian 12 and newer) and `.rpm` (Fedora, openSUSE) — for example
  `sudo apt install ./elephantus-<version>-linux-x86_64.deb`. The elephant appears in the application menu, the
  command is `elephantus`. The game is in `/usr/lib/elephantus`; an update writes its `assets/config.txt` anew
  as well. The packages are not signed, zypper asks about it. Made by CPack from `cmake/packages.cmake`.
- **Archives** for Windows and Linux — unpack and start `circus_elephant.exe` (Windows) or
  `./circus_elephant` (Linux), keeping `assets/` next to it.

The game is not signed, so Windows may show "Windows protected your PC" for a downloaded file: **More
info** → **Run anyway**.

The installer is described in `packaging/windows/elephantus.wxs` and packed by `scripts/package-msi.sh` with
`wixl` (Ubuntu package `wixl`), so it can be made on Linux too. The workflow installs, upgrades and removes
it on a real Windows (`scripts/windows/check-msi.ps1`) before the release is published. The icon is the waving
elephant `elephant_poses/10_wave`: `assets/icon/*.png` for the window and the Linux menu,
`packaging/windows/elephantus.ico` for Windows.

### Microsoft Store

The Store signs the game itself, so Windows does not warn about it, and updates it. The workflow makes the
package `elephantus-<version>-store.msix` (`packaging/windows/store/`, `scripts/windows/package-msix.ps1`); it is
in the artifacts of the run (`windows-store`, 90 days), not in the release: unsigned, it installs nowhere.

1. Once: register as an individual developer at <https://storedeveloper.microsoft.com> (free, Microsoft checks an
   identity document), create an app of the type MSIX in Partner Center and reserve the name.
2. Once: copy **Product identity** from Partner Center into `packaging/windows/store/identity.json` —
   `Package/Identity/Name`, `Package/Identity/Publisher` and `PublisherDisplayName`, letter by letter.
3. Every release: upload the `.msix` in a new submission. To the question about `runFullTrust` answer that it is an
   ordinary desktop game (Win32, raylib).

### How a release is made

By GitHub Actions (`.github/workflows/release.yml`):

1. `make bump-version` raises the version, writes `CHANGELOG.md`, commits and tags `vX.Y.Z`.
2. `git push --follow-tags` sends the commit and the tag.
3. The tag starts the workflow: Linux (Ubuntu 22.04) and Windows (MSYS2) builds, the tests, then a
   release named after the tag with the archives, the packages, the installer and the `CHANGELOG.md` section as its text.
   The tag must match `Makefile.version`.

Without a tag nothing is published. "Run workflow" on the Actions page builds the same archives
on demand; they stay under that run's artifacts for 14 days.

## Command line

```bash
./build/circus_elephant [--assets DIR] [--lang CODE] [--level N] [--minigame ID --script FILE [--shots DIR]] [--screens DIR]
```

- No options — title screen, menu (mini-games, records, settings, credits), mini-game choice. After
  a run the result screen shows the points (A plays again, B goes to the list); a result that gets
  into a mini-game's top ten asks for the player's name (3 to 6 letters, arcade style).
- **`--level N`** — the mini-game starts at level N (1 is the first); both in the game and in a
  script.
- **`--script FILE`** — play a script of button presses in a hidden window and save shots to
  `--shots DIR`; **`--minigame ID`** — which mini-game: `circus` (default), `street`,
  `snake` or `chase` (for two; `player = 2` in a script presses for the second one).
- **`--screens DIR`** — save a shot of every menu screen to `DIR` and exit.
- **`--lang CODE`** — the language of the game texts for this run, for example `en` or `ru`
  (a file `assets/lang/CODE.txt`).

## Two builds

`make build` builds two binaries from the same code:

- **`circus_elephant`** — the game for Polina.
- **`circus_elephant_dev`** — the debug build (`CE_DEV_TOOLS`) for testing: a red "DEV" strip in
  the top right corner; in a mini-game **1..9** jumps straight to that level, **R** restarts the
  current level (points are kept). Records from the debug build are not saved and it never asks for a name,
  so Polina's records stay hers.

## Game config

`assets/config.txt` holds the game numbers (elephant speed, jump height, "very fast" between
buttons) and the gamepad layout. Edit and save — the game picks it up by itself in about a second.
An error in the file is shown as a red line at the bottom of the screen, and the game keeps the old
numbers. The comments in the file are in Russian, for Polina and her dad.

## Saved files

The game keeps the players' files outside the repository: `records.txt` (the best results) and
`save.txt` (the points of all runs added up, open mini-games, bought things) in
`~/.local/share/elephantus/` (Windows: `%APPDATA%\elephantus\`), `controls.txt`,
`settings.txt` and `gamepads.txt` in `~/.config/elephantus/`. A broken `save.txt` is moved to
`save.txt.broken` and the game starts over. The debug build does not add points.

## Languages

All texts of the game live in language files: `assets/lang/en.txt` (English) and
`assets/lang/ru.txt` (Russian). A file has sections and keys (`[menu]`, `play = Play`), places
like `{n}` are filled by the game. The language is chosen in **Settings → Language** and saved to
`settings.txt` in the user config folder (`~/.config/elephantus/`, Windows:
`%APPDATA%\elephantus\`). The first start takes the system language if there is a file for it,
otherwise English. A text missing in a file is taken from English.

To add a language, copy `assets/lang/en.txt` to `assets/lang/<code>.txt` (for example `de.txt`),
set `[language] name` and translate the texts; keep the keys and the `{...}` places as they are.
The test `Language.EveryFileHasTheKeysOfEnglish` checks that no key is missing.

## Gamepad

The game finds a gamepad by itself, also when it is plugged in while the game runs: a note at the
bottom of the screen gives its name, and the hints switch to its buttons. The console shows
`circus_elephant: gamepads: ...` (on Windows — only of the dev build).

- **Nothing in the list:** the system does not show the gamepad as a gamepad. Check
  `cat /proc/bus/input/devices` — the gamepad should have a `js0` handler. Many gamepads have
  modes (X-Input, D-Input, Android, iOS), chosen by a button combination when they are switched on;
  an iOS or Android mode often shows up as a mouse or touch screen, not a gamepad. Use the PC
  mode (X-Input), over USB if Bluetooth does not give one.
- **"no button map, GUID ...":** the game sees the gamepad but does not know its buttons. Add a
  line for it in the SDL format (`gamecontrollerdb.txt`, for example made with an SDL gamepad
  tool) to `~/.config/elephantus/gamepads.txt` (Windows: `%APPDATA%\elephantus\gamepads.txt`).

## Models (3D)

A model is a list of simple parts — boxes, spheres, cylinders, cones — in a text file,
`assets/models/<name>.parts.txt` (the elephant: `assets/models/elephant.parts.txt`). Each `[part]`
has a size, a place, a turn and a colour, and may hang on another part, so it moves with it; the
comments at the top of the file explain the keys. Edit and save — the game redraws the model in
about a second; a broken file is reported in the console and the last good model stays.

A model file `assets/models/<name>.glb` (or `.gltf`, `.obj`) wins over the parts file. Without
either, grey blocks are drawn. The model faces +x with its feet at y = 0. To fit any model without
code, use the file next to it, `assets/models/<name>.txt`:

```
scale = 1.2   # how many times bigger
turn = 90     # degrees around the vertical axis, to make it face right
x = 0         # shift in metres; y and z the same way
```

Where models come from — `art/README.md`.

## Project files

- **[GAMES.md](GAMES.md)** — mini-games, rules and controls.
- **`SPEC.md`** — what Polina came up with: agreed rules and open questions (in Russian).
- **`TODO.md`**, **`TODO-next-sprint.md`** — tasks (in Russian).
- **`AGENTS.md`** — how the AI agent works on the game: rules, architecture, build (in Russian).
- **[art/README.md](art/README.md)** — how the art is made from a child's drawings: which folder
  gets which drawings, what is published, how to remake the game from your own child's drawings
  (in Russian).

## License

Elephantus is free and open: the code and the game data are under the [MIT license](LICENSE) — use,
change and share it, keeping the copyright notice. Polina's drawings in `art/original/` and the
pictures made from them are under [CC BY 4.0](art/LICENSE.md) — use them for anything, crediting
the author. The font is under the SIL Open Font License 1.1 (`assets/fonts/OFL.txt`). raylib and
the libraries inside it are listed with their licenses in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); both files go into every release archive.
