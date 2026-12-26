# PPSSPP Rumble Plugin

*[Leia em português](README.pt-BR.md)*

Controller vibration for PSP games played in RetroArch (PPSSPP core) or in the
standalone PPSSPP program on Linux.

> **Works in RetroArch with the PPSSPP core, and in standalone PPSSPP on
> Linux** from version 2.0.3 on. macOS uses the same code and should work too,
> but was not tested. See [Requirements](#requirements).

## What it does

The PSP has no vibration motor, so PSP games never ask for rumble. This
plugin runs inside the emulated PSP, watches values in the game's memory
(health, ammo, vehicle damage, money...) and makes the controller vibrate
when they change, the way the PS2 versions of many of these games did.

The project has three parts:

| Part | What it is | Where to get it |
| --- | --- | --- |
| **PPSSPP** (RetroArch core or standalone) | Passes the vibration on to the controller. | RetroArch's *Online Updater* or [ppsspp.org](https://www.ppsspp.org) |
| **Plugin** (`rumble.prx`) | Reads the game's memory and decides when to vibrate. The same file works for every game. | [Releases](../../releases) on this page |
| **Rules files** (`<GAMEID>.ini`) | One small text file per game: which values to watch and how strong each vibration is. All supported games come together in one zip. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Without a rules file for the game, the plugin does nothing.

## Supported games

The rules for all these games come in a single zip at
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Game | ID | Disc | Status |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europe) | ULES-00502 | — | **tested** |
| GTA: Vice City Stories (USA) | ULUS-10160 | 1.03 (1.01 is not supported) | not tested in the game |
| GTA: Liberty City Stories (Europe) | ULES-00151 | 3.00 (Platinum) | **tested** |
| GTA: Liberty City Stories (Europe) | ULES-00151 | 2.00 | not tested in the game |
| GTA: Liberty City Stories (USA) | ULUS-10041 | 3.00 and 4.00 | not tested in the game |
| GTA: Liberty City Stories (USA) | ULUS-10041 | older | not tested in the game |

"Tested" means the rules were played and checked in the real game. The other
versions were only checked in a simulation on a PC. The game ID and disc
version are in the first lines of the log (`PSP/PLUGINS/rumble/rumble.log`).

### What rumbles in each version

VCS = Vice City Stories, LCS = Liberty City Stories.

| Rumbles with | VCS Europe | VCS USA | LCS 3.00 / 4.00 | LCS other discs |
| --- | :---: | :---: | :---: | :---: |
| Damage to the player (health and armor) | ✅ | ✅ | ✅ | ✅ |
| Gunfire, per weapon | ✅ | ✅ | ✅ | ✅ |
| Money, health, armor and weapons picked up | ✅ | ✅ | ✅ | ✅ |
| Vehicle crashes | ✅ | ✅ | ✅ | ✅ ¹ |
| Curbs (car and bike) | ✅ | ✅ | ✅ | ✅ ¹ |
| Grass and other rough ground, by bike | ✅ | ✅ | ✅ | ✅ ¹ |
| Grass and other rough ground, by car | ✅ | ✅ | ✅ | — |
| Road bumps and jumps by car | — | — | ✅ | ✅ ¹ |
| Running people over | ✅ | ✅ | ✅ | — |
| Regular grenades | ✅ | ✅ | ✅ | ✅ ¹ |
| Remote grenades and rocket explosions | ✅ | ✅ | ✅ | — |
| Car explosions | ✅ | — | ✅ | — |
| Bribe stars | ✅ | ✅ | ✅ | ✅ ¹ ² |

¹ Except on the US disc 1.02.<br>
² The last wanted star only rumbles while the player is on foot.

## Requirements

- One of these emulators:
  - **RetroArch** (any OS) with the **PPSSPP core**, from December 2026 or
    later. Update the core with *Online Updater → Update Cores*. A core with
    rumble support has the option *Cheats Refresh Interval*.
  - **Standalone PPSSPP**, depending on the system (see the table below).
- **Plugin 1.6.3 or newer.** The current rules use a third condition per rule
  (`if3_*`), and the Liberty City Stories files have more rules than older
  versions accept. A rules file can have up to 160 rules and 96 KB.
- A controller with vibration. In RetroArch, vibration must be on.

### Standalone PPSSPP

| System | Vibration |
| --- | --- |
| Linux | **Tested** with a DualSense and an 8BitDo Ultimate 2C Wired. Needs PPSSPP 2.0.3 or newer, which includes [pull request 23637](https://github.com/hrydgard/ppsspp/pull/23637). Until 2.0.3 is released, use the [development builds](https://www.ppsspp.org/devbuilds/). |
| macOS | Should work from the same version on, but was not tested. |
| Windows | May work with Xbox-style (XInput) controllers, but was not tested. |
| Android | Not supported. |

## Installation

### RetroArch

1. Download the plugin zip from [Releases](../../releases) and the rules zip
   (all supported games) from
   [archive.org](https://archive.org/details/ppsspp_rumble_plugin).
2. Copy the `PSP` folder of each zip into RetroArch's **saves** folder (the
   PPSSPP core's memory stick), merging it with the existing one:
   - Linux: `~/.config/retroarch/saves/`
   - Windows: `RetroArch\saves\`
   - If *Sort saves by core* is on, use `saves/PPSSPP/`.

   The plugin ends up in `PSP/PLUGINS/rumble/` and the rules in
   `PSP/PLUGINS/rumble/rules/`.
3. In the PPSSPP core options, turn **Internal Cheats Support** on and set
   **Cheats Refresh Interval** to 16 ms.
4. Turn vibration on in RetroArch (*Settings → Input → Haptic feedback*). On
   Linux, use the `udev` or `sdl2` joypad driver.
5. Start the game **once and close it**, then start it again. On the first
   boot the plugin writes its vibration line into `PSP/Cheats/<GAMEID>.ini`,
   and PPSSPP reads that file only when a game starts.

### Standalone PPSSPP

1. Download the same two zips as above.
2. Copy the `PSP` folder of each zip into PPSSPP's memory stick folder, merging
   it with the existing one. On Linux it is usually `~/.config/ppsspp/`.
3. In *Settings → System*, turn **Enable cheats** on and check that **Enable
   plugins** is on.
4. Start the game, open the pause menu, go to **Cheats** and set **Refresh
   interval** to 16 ms. With the default, 77 ms, the vibration is choppy.
5. Close the game and start it again.

## Updating

- **Plugin:** copy the `PSP` folder of the new zip over the old one. Then start
  the game, close it and start it again: the vibration line changes with each
  version, and the plugin updates it by itself.
- **Rules:** copy the `PSP` folder of the new rules zip over the old one. The
  files are replaced, so keep a copy if you changed any of them.

## Adjusting the vibration

Open the game's rules file (`PSP/PLUGINS/rumble/rules/<GAMEID>.ini`) in a text
editor. It is re-read every second, so you can adjust it while the game runs.

- **Everything weaker:** lower `strength` under `[main]` (100 is the default
  and the maximum).
- **A single vibration:** find its `[rule]` by name and change `strength` or
  `frames` (how long it lasts; 60 = 1 second).
- **Turn one vibration off:** add `enabled = 0` to its `[rule]`.

The rule names and comments are in Portuguese.

## Troubleshooting

- **No vibration at all:** set `test = 1` under `[main]` in the game's rules
  file (`PSP/PLUGINS/rumble/rules/<GAMEID>.ini`; it is re-read every second),
  or use the test file in `PSP/PLUGINS/rumble/teste/`. The controller should
  rumble every 3 seconds. If it does not, the problem is in the cheat, emulator
  or controller setup, not in the rules.
- **Rumbles nonstop:** an old vibration line is active. Remove the `_L
  0xA1000000 ...` lines from `PSP/Cheats/<GAMEID>.ini` that are not under
  `Vibracao (plugin rumble)`, remove cheats applied through RetroArch's cheat
  menu, and restart the game. Do not add the vibration line through
  RetroArch's cheat menu: it keeps an old address.
- **Stopped working in Vice City Stories:** do not use CWCheat's "Current Car"
  codes at the same time. They change the same part of the game as the rules.
- **Something does not vibrate:** set `log = 3` in the rules file and look at
  `PSP/PLUGINS/rumble/rumble.log`. Its first lines show the game ID and disc
  version, then every pointer the rules follow and what they read.

## Contributing

- **Rules for a new game:** no programming needed, only a text file. The
  plugin zip includes the full guide and a template, and the same guide is in
  [CONTRIBUTING.md](CONTRIBUTING.md), including how to make the rules with an
  AI assistant. Send the finished file by e-mail; it is published on
  archive.org.
- **Code:** improvements to the plugin are welcome as pull requests. See
  [CONTRIBUTING.md](CONTRIBUTING.md).

## Building

The *Build* workflow compiles the plugin on every push, and publishes a
release for every `v*` tag. To build locally, install the
[pspdev toolchain](https://github.com/pspdev/pspdev) and run `make` in
`src/`.

## License

MIT, see [LICENSE](LICENSE).

The code was written with the help of an AI assistant (Claude).
