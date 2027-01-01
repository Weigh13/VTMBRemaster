# OpenBL on the Nintendo Switch (public beta)

An unofficial port of [OpenBL](https://github.com/eray-onur/VTMBRemaster) that plays your own copy of *Vampire: The Masquerade – Bloodlines* on a Switch that runs homebrew. No part of the game is included, and it is not affiliated with Paradox Interactive, Activision, Valve or Nintendo.

## What you need

- A Switch that runs homebrew (Atmosphère), with a recent version of it.
- Your own copy of the game: Steam, GOG or disc.
- Room on the SD card for the game's `Vampire` folder.

## Installing

1. Unpack the release onto the SD card. You get `switch/openbl/openbl.nro`.
2. Copy the `Vampire` folder of your game into `switch/openbl/game/`. This file has to be there afterwards: `switch/openbl/game/Vampire/pack000.vpk`.
3. Open the Homebrew Menu **with the full memory**: hold R while starting any installed game, and keep holding it. Started from the Album there is too little memory; OpenBL says so and closes.
4. Start OpenBL. The first start and the first visit to each place take longer.

Saves and settings are in `switch/openbl/user/`; keep that folder when you update.

## In the game

- Left stick: walk. Right stick: look. A: use, pick. R: attack. +: the menu. Hold + and - together to quit.
- Blood powers: - opens the character's pages, L and R turn them; the Powers page says what each does and costs. A makes one ready, Y and then a button puts it on a hotkey. In play, ZL uses the one that is ready; hold L and press a hotkey's button to make another ready (a weapon on it is taken in hand).
- Computers: the D-pad goes through the words on the screen, A enters the one lit up, X brings the keyboard and puts it away. Passwords are typed on the keyboard; X tries to hack one.
- It runs at 30 frames a second, up to 720p in the hands and 1080p docked. Where a place is too much for that, the picture gets a little softer for a while and the frame rate stays.
- Maps, notes and newspapers: the right stick brings one nearer or turns it, the left one moves it, Y puts it back, A closes it.
- More effects are in the game's options. Each costs time: ambient occlusion, lamp shadows, smooth lighting and tone mapping are too much for most places on this console.
- The game's rules are the original's ([what this port puts back](SWITCH_ORIGINAL_RULES.md)).

## What is known

- This is a beta. Keep several saves: the original can lose a quest to a bug too, and not every quest has been played through here.
- Tested with the Steam version, in English, without mods. The Unofficial Patch has not been tested.

## Reporting a problem

Open an issue with:

1. what happened, where, and what you did just before;
2. the newest file of `switch/openbl/logs/` (each run writes one; it holds no personal data beyond your character's name);
3. a save from just before, if you have one, from `switch/openbl/user/save/`;
4. a screenshot or clip, if it is something you see.

## For testers

**Cheats and Areas** in the main menu helps with testing: no harm, unseen, through walls, full health and blood, experience, weapons, and a new character in one part of the city (its saves are kept in `switch/openbl/user/test/save`, apart from your own; "Back to my own game" is in the same menu). Its graphics test takes a minute and a half where you stand and writes what each extra effect costs there into the log. Options for one's own settings go into `switch/openbl/args.txt`, separated by spaces: `OPENBL_SCENE_LARGE=0.667-0.834` for a view of at most 900 lines docked, for example (`src/app/switch_main.cpp` has them all).

## Source and licence

OpenBL is GPL-3.0, and so is this port: the source of every release is this repository at the release's tag. The graphics driver is Mesa's NVK and the window and input library is SDL3, both in the versions the Chronicle project made for the Switch; the build fetches them (`.github/workflows/port.yml`).
