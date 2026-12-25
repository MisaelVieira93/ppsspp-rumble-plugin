# PPSSPP Rumble Plugin

*[Leia em português](README.pt-BR.md)*

Controller vibration for PSP games played in RetroArch with the PPSSPP core.

> **Requires RetroArch with the PPSSPP core.** The standalone PPSSPP program
> is not supported (see [Requirements](#requirements)).

## What it does

The PSP has no vibration motor, so PSP games never ask for rumble. This
plugin runs inside the emulated PSP, watches values in the game's memory
(health, ammo, vehicle damage, money...) and makes the controller vibrate
when they change, the way the PS2 versions of many of these games did.

The project has three parts:

| Part | What it is | Where to get it |
| --- | --- | --- |
| **PPSSPP core** | Passes the vibration on to the controller. Rumble support was added to the official core in December 2026. | RetroArch's *Online Updater* |
| **Plugin** (`rumble.prx`) | Reads the game's memory and decides when to vibrate. The same file works for every game. | [Releases](../../releases) on this page |
| **Rules files** (`<GAMEID>.ini`) | One small text file per game: which values to watch and how strong each vibration is. All supported games come together in one zip. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Without a rules file for the game, the plugin does nothing.

## Supported games

The rules for all these games come in a single zip at
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Game | ID | Vibrates on | Status |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europe) | ULES-00502 | damage, gunfire, car crashes, curbs and grass (car and bike), grenades, rocket and car explosions, bribe stars, money, health, armor and weapons picked up | tested |
| GTA: Vice City Stories (USA) | ULUS-10160 | damage, gunfire, money, health, armor and weapons picked up | untested |
| GTA: Liberty City Stories (Europe) | ULES-00151 | damage, gunfire, money gained, car crashes (disc 3.00) | tested (disc 3.00) |
| GTA: Liberty City Stories (USA) | ULUS-10041 | damage, gunfire, money gained | untested |

"Tested" means the rules were played and checked in the real game.

## Requirements

- **RetroArch** (any OS) with the **PPSSPP core**, from December 2026 or
  later. Update the core with *Online Updater → Update Cores*. A core with
  rumble support has the option *Cheats Refresh Interval*.
- **Plugin 1.6.0 or newer.** The current rules use features added in 1.5.0
  (disc version, for Liberty City Stories) and 1.6.0 (telling the heavy
  weapons apart, for Vice City Stories).
- A controller with vibration, with vibration on in RetroArch.

The standalone PPSSPP program is not supported: on Linux, macOS and Android it
never passes vibration on to the controller. On Windows it may work with
Xbox-style (XInput) controllers, but this was never tested.

## Installation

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

After every plugin update, do this restart again: the line changes with each
build, and the plugin updates it by itself.

## Troubleshooting

- **No vibration at all:** set `test = 1` under `[main]` in the game's rules
  file (`PSP/PLUGINS/rumble/rules/<GAMEID>.ini`; it is re-read every second),
  or use the test file in `PSP/PLUGINS/rumble/teste/`. The controller should
  rumble every 3 seconds. If it does not, the problem is in the cheat, core or
  controller setup, not in the rules.
- **Rumbles nonstop:** an old vibration line is active. Remove the `_L
  0xA1000000 ...` lines from `PSP/Cheats/<GAMEID>.ini` that are not under
  `Vibracao (plugin rumble)`, remove cheats applied through RetroArch's cheat
  menu, and restart the game. Do not add the vibration line through
  RetroArch's cheat menu: it keeps an old address.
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
