# Changelog

All notable changes to Circus Elephant are documented here.
Format: `## [version] — YYYY-MM-DD` followed by grouped changes. Written by `make bump-version`.

---

## [1.0.0] — 2026-12-30

### Added
- **[CEL-00185]** build: make a package for Microsoft Store
- **[CEL-00184]** build: make .deb and .rpm packages with the elephant in the menu
- **[CEL-00183]** build: make a Windows installer with the elephant on the desktop
- **[CEL-00182]** ui: turn the heroes to the player on the title and in the menus

---

## [0.1.3] — 2026-12-30

### Fixed
- **[CEL-00176]** level: let street mice catch an elephant on four legs
- **[CEL-00161]** level: call the jump onto the clown at his shoes

### Added
- **[CEL-00180]** sound: play the boss tune softly on the levels with mice
- **[CEL-00179]** sound: give the snake levels eastern tunes to choose from
- **[CEL-00178]** level: shout from the street for exact jumps and mice
- **[CEL-00177]** level: give the street lives and points for jumping over
- **[CEL-00175]** sound: give every level its own music
- **[CEL-00171]** level: add the fight with the clown to the street
- **[CEL-00174]** party: make the street a mini-game of its own with levels 1 to 4
- **[CEL-00170]** level: let mice run along the lanes of the street
- **[CEL-00027]** level: add the street with three lanes, food and houses with our faces
- **[CEL-00059]** party: add the maze chase of the snake and the parrot for two
- **[CEL-00169]** ui: give gold, silver and bronze cups for the top records
- **[CEL-00168]** art: make 1 to 3 spectators jump up for an exact jump
- **[CEL-00055]** player: give 1 to 3 points for how exact a jump is
- **[CEL-00167]** sound: write Polina's tunes in eight moods for the videos
- **[CEL-00166]** party: name the roles in the credits
- **[CEL-00165]** sound: play the main theme as a march and a calm title

---

## [0.1.2] — 2026-12-26

### Fixed
- **[CEL-00162]** level: leave nothing to jump when the clown falls
- **[CEL-00158]** level: fix the clown fight after its review
- **[CEL-00159]** sound: fix the music after its review
- **[CEL-00156]** art: put a shadow under the podium so it stands on the floor
- **[CEL-00155]** level: wait at the lying clown until the jump
- **[CEL-00153]** level: land on the lying clown's belly from any salto
- **[CEL-00148]** party: start at --level only the mini-game it is for
- **[CEL-00141]** party: keep a broken records file as records.txt.broken
- **[CEL-00140]** level: no speed bonus for the snake on a level of even speed

### Added
- **[CEL-00164]** party: show the attempts of the snake and the parrot as faces
- **[CEL-00163]** level: put all seven throws of the last stage before the mice
- **[CEL-00157]** sound: make the parrot's cry 30% quieter
- **[CEL-00154]** sound: let the parrot cry and the snake hiss in their moves
- **[CEL-00044]** sound: play Polina's tunes behind the snake and the clown fight
- **[CEL-00152]** art: give the mice a clean cut and a real run
- **[CEL-00151]** art: make the hoop, the drum, the podium and the gates of felt
- **[CEL-00150]** level: go on from the same place after a lost heart
- **[CEL-00149-02]** art: draw the snake and the parrot with felt pose pictures
- **[CEL-00149-01]** art: draw the elephant with felt pose pictures
- **[CEL-00146]** art: cut the clown without holes and his shadow, clearer top bar
- **[CEL-00145]** build: split main.cpp into options, player files and GameApp
- **[CEL-00144-05]** art: one drawing loop for Together AI and fal.ai
- **[CEL-00144-04]** ui: one palette and one way to save a picture
- **[CEL-00144-03]** level: read the level header, the podium and the calls in one place
- **[CEL-00144-02]** party: one class for mini-games with levels, rules and drawing
- **[CEL-00144-01]** party: one config reader and one way to name the file in an error
- **[CEL-00143]** build: scripts for the mice, the clown and the fast snake; perf in Release
- **[CEL-00142]** build: untrack Python caches, drop an unused draw function
- **[CEL-00138-02]** circus: the elephant lands on the fallen clown's belly
- **[CEL-00138-03]** voice: clown voice
- **[CEL-00138-02]** circus: clown fight view
- **[CEL-00138-01]** circus: clown fight core
- **[CEL-00057-03]** circus: mice packs and level 4
- **[CEL-00139]** art: fal.ai provider, mice and clown sprites
- **[CEL-00138]** level: plan the clown boss fight, the mice level and fal.ai
- **[CEL-00037]** party: result screen after a mini-game
- **[CEL-00109]** party: one list of characters, heroes of other mini-games sit in the hall
- **[CEL-00042]** party: save points, open mini-games and purchases between runs
- **[CEL-00075]** ui: game texts in language files, language in settings

---

## [0.1.1] — 2026-12-22

### Fixed
- **[CEL-00101]** docs: write Polina Leskina in the license

### Added
- **[CEL-00137]** docs: TODO entries of CEL-00136 and CEL-00137 in the board format
- **[CEL-00137]** game: level points count only on the podium, +N pops up over the hero
- **[CEL-00136]** render: distance marks across the stage line, hero walks along their middle
- **[CEL-00135]** render: red and white circus barriers for the snake and parrot
- **[CEL-00134]** render: the snake keeps its head when it bumps
- **[CEL-00133]** render: obstacles on the ring line, soft floor shadows
- **[CEL-00132]** gameplay: later Alley-oop, cheer only when it ends before the next call
- **[CEL-00131]** sound: livelier English ringmaster, sad sighs on mistakes, no piled-up voices
- **[CEL-00130]** sound: ringmaster voice is Cartesia sportsman
- **[CEL-00129]** sound: clown ringmaster voice in English, voice prompt, random praise for free tricks
- **[CEL-00128]** sound: ringmaster voice "alle-op" hint and "bravo" on the podium
- **[CEL-00127]** render: one side camera for all mini-games
- **[CEL-00126]** render: one stage line for heroes and obstacles
- **[CEL-00125]** player: the parrot's perch near the audience, seen at the start
- **[CEL-00124]** level: a ring on a pole for the snake, not on the training level
- **[CEL-00123]** player: down, up at the bar is the same move as up, down
- **[CEL-00122]** hoop: obstacles on the hero line, circus drum and floating feather for the pair
- **[CEL-00121]** player: the snake's head no longer hides in the podium
- **[CEL-00120]** hoop: feather and drum stand behind the path, no clipping in a jump
- **[CEL-00119]** level: only the stand has a ring, on every level
- **[CEL-00118]** ui: honest heading when a result gets into the records
- **[CEL-00117]** level: big feather and drum without rings on level 1
- **[CEL-00116]** art: felt light, elephant steps, heroes closer to the screen
- **[CEL-00115]** art: props and screens from the approved AI pictures
- **[CEL-00114]** art: round felt-toy heroes after the trial AI pictures
- **[CEL-00113]** render: circus hall with audience sprites cut from the AI picture
- **[CEL-00111]** art: briefs for every hero and prop, make art-all, Seedream-5.0-lite by default
- **[CEL-00105]** art: Polina's style and palette in style.md, rules for the AI artist
- **[CEL-00110]** level: magic witch feather - jump over it under a ring, crawl under it in snake
- **[CEL-00067-03]** art: make art tool - drawing + brief through Together models, contact sheet
- **[CEL-00104]** art: split drawings into published original and local private
- **[CEL-00103]** input: detect gamepads, name them and offer them instead of the keyboard
- **[CEL-00101]** docs: add MIT license and third-party notices

---

## [0.1.0] — 2026-12-05

### Added
- **[CEL-00100]** build: publish Linux and Windows builds on GitHub Releases from a tag

---

## [0.0.2] — 2026-12-05

### Fixed
- **[CEL-00097]** build: build with CMake 3.22 and g++ 11, rerun failed configure
- **[CEL-00089]** ui: keep the cursor on the letter after three typed letters
- **[CEL-00069-03]** camera: draw the elephant between logic steps, enable VSync
- **[CEL-00069-02]** hoop: draw hoops cheaply and skip objects out of sight
- **[CEL-00068]** player: start walking only on a fresh A press

### Added
- **[CEL-00099]** build: build on Windows 11 with MSYS2 MinGW, helper scripts
- **[CEL-00098]** build: add make deps to install packages on popular distros
- **[CEL-00093-02]** art: draw models made of parts, reload on edit; blocky elephant
- **[CEL-00093-01]** art: read models made of simple parts from a text file
- **[CEL-00096]** player: elephant cries when it falls
- **[CEL-00095]** party: parrot falls off when A is let go while crawling
- **[CEL-00058-02]** party: add snake and parrot view, HUD and scripted shots
- **[CEL-00058-01]** party: add snake and parrot core with levels and tests
- **[CEL-00091]** party: share campaign, level run and HUD parts between mini-games
- **[CEL-00090]** input: add Up and Down game buttons
- **[CEL-00036]** ui: add credits screen and main menu item
- **[CEL-00088]** player: draw the fallen elephant lying flat
- **[CEL-00087]** player: lower the elephant smoothly when A is let go while rising
- **[CEL-00084]** party: allow only Latin letters and digits in record names
- **[CEL-00082]** player: slow down by one speed-up after a backward salto
- **[CEL-00079-03]** ui: show the records table and whose record it is
- **[CEL-00079-02]** ui: write the record holder's name like an arcade machine
- **[CEL-00079-01]** party: keep the ten best results with names
- **[CEL-00076]** level: give each hoop a look, random from the level seed
- **[CEL-00077]** hoop: draw a circus drum under every hoop
- **[CEL-00074]** docs: rewrite the README in English
- **[CEL-00073]** player: rise onto the hind legs before walking
- **[CEL-00072]** party: give more salto points after every speed-up
- **[CEL-00071]** player: make the backward salto a jump in place
- **[CEL-00070]** player: greet the audience on the podium - turn, bow and wave
- **[CEL-00069-01]** build: measure frame times with make perf
- **[CEL-00067-02]** art: draw elephant from assets/models when present
- **[CEL-00067-01]** art: add art folder with style guide and elephant brief
- **[CEL-00066]** build: add dev build with level warp and --level option
- **[CEL-00064]** party: score every salto and double it through a hoop
- **[CEL-00063]** player: add the backward salto on B then X
- **[CEL-00062]** party: keep the points on a fall
- **[CEL-00057-02]** level: add level 3 where every hoop speeds the elephant up
- **[CEL-00057-01]** level: add level 2 with ten hoops closer together
- **[CEL-00061]** sound: play a sad tune on a fall and applause on the podium
- **[CEL-00060]** party: restart the fallen level and carry points to the next
- **[CEL-00054]** party: score hoops, three attempts and keep the record
- **[CEL-00053]** level: finish the level by landing on a podium
- **[CEL-00052]** level: put three hoops on the first level
- **[CEL-00051]** ui: show the bound keys in the elephant hints
- **[CEL-00050]** ui: add settings screen to rebind keys and gamepad buttons
- **[CEL-00049]** input: add named actions and rebindable keyboard and gamepad controls
- **[CEL-00034]** ui: add a Cyrillic font and show all game text in Russian
- **[CEL-00048]** sound: add simple sounds made in code for menus and the circus
- **[CEL-00047]** ui: show button hints and level messages in the circus
- **[CEL-00032-01]** party: add title screen, main menu and mini-game list
- **[CEL-00033]** (8) party: make mini-games modules, move circus elephant into the first one
- **[CEL-00028]** input: gamepad support with nintendo or xbox layout from game config
- **[CEL-00021]** ui: game config file with live reload and on-screen errors
- **[CEL-00013]** player: walk on two legs with A, salto jump with X then B, hoop and fall rules

---

## [0.0.1] — 2026-11-14

### Added
- **[CEL-00017]** build: add version file, changelog and make bump-version
- **[CEL-00023]** build: add scripted runs with screenshots and make shots
- **[CEL-00026]** core: add world, fixed step, game buttons and level flow
- **[CEL-00025]** level: add level files, campaign, hoop and grey arena
- **[CEL-00024]** core: add kv text format for settings and levels
- **[CEL-00004]** build: add CMake skeleton with raylib 6.2 and GoogleTest
- **[CEL-00005]** docs: describe architecture for levels, locations and objects
- **[CEL-00002]** docs: switch engine to raylib with C++20
- **[CEL-00019]** docs: add rules for processing Polina's voice messages
- **[CEL-00002]** docs: choose Godot 4.7 with typed GDScript
- **[CEL-00001]** docs: add agent rules, task system and game spec

---
