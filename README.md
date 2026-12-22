# PPSSPP Rumble Plugin

*[Leia em português](README.pt-BR.md)*

Controller vibration for PSP games in [PPSSPP](https://www.ppsspp.org/).

The PSP has no vibration motor, so PSP games never ask for rumble. This
plugin watches values in the game's memory (health, ammo, vehicle damage...)
and makes the controller vibrate when they change, the way the PS2 versions
of many of these games did.

Each game needs a small rules file that says which values to watch. Games
without one are left alone.

## Rules for each game

The plugin comes without game rules. Download the rules for your game from
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Game | ID | Vibrates on | Status |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europe) | ULES-00502 | damage, gunfire, explosions, car crashes | tested |
| GTA: Vice City Stories (USA) | ULUS-10160 | damage, gunfire, explosions, car crashes | untested |

Your game is missing? You can make its rules and send them by e-mail. Code
improvements to the plugin are welcome as pull requests. See
[CONTRIBUTING.md](CONTRIBUTING.md) for both.

## Requirements

PPSSPP has to pass the emulated vibration on to your controller:

- **RetroArch** (any OS): a PPSSPP libretro core built after the rumble
  support was added in December 2026. Update the core with *Online Updater →
  Update Cores*. The core has the option *Cheats Refresh Interval* when it
  supports rumble.
- **PPSSPP for Windows** (standalone): vibration reaches XInput (Xbox-style)
  controllers. Not tested with this plugin yet.

## Installation

1. Download the latest zip from [Releases](../../releases), and the rules for
   your game from
   [archive.org](https://archive.org/details/ppsspp_rumble_plugin).
2. Copy the `PSP` folder of each zip into PPSSPP's memory stick folder,
   merging it with the existing one (the rules go into
   `PSP/PLUGINS/rumble/rules/`):
   - RetroArch: the **saves** folder (e.g. `~/.config/retroarch/saves/` on
     Linux, `RetroArch\saves\` on Windows). If *Sort saves by core* is on, use
     `saves/PPSSPP/`.
   - PPSSPP standalone: the `memstick` folder (*Settings → System → Memory
     stick folder*).
3. Turn cheats on:
   - RetroArch core options: **Internal Cheats Support** on, **Cheats Refresh
     Interval** 16 ms.
   - PPSSPP standalone: enable cheats in the settings and set the cheat
     refresh interval to 16 ms.
4. Turn vibration on in your frontend (RetroArch: *Settings → Input → Haptic
   feedback*; use the `udev` or `sdl2` joypad driver on Linux).
5. Start the game **once and close it**, then start it again. On the first
   boot the plugin writes the vibration line into `PSP/Cheats/<GAMEID>.ini`;
   PPSSPP reads that file only at boot.

Do this restart again after every plugin update: the line changes with each
build, and the plugin fixes it by itself.

## Troubleshooting

- **No vibration at all:** set `test = 1` under `[main]` in the game's rules
  file (`PSP/PLUGINS/rumble/rules/<GAMEID>.ini`; the file is re-read every
  second), or use the test file in `PSP/PLUGINS/rumble/teste/`. The controller
  should rumble every 3 seconds. If it does not, the problem is in the cheat,
  core or controller setup, not in the rules.
- **Rumbles nonstop:** an old vibration line is active. Remove the `_L
  0xA1000000 ...` lines from `PSP/Cheats/<GAMEID>.ini` that are not under
  `Vibracao (plugin rumble)`, remove cheats applied through RetroArch's cheat
  menu, and restart the game. Do not add the vibration line through
  RetroArch's cheat menu: it keeps an old address.
- **Something does not vibrate:** set `log = 3` and look at
  `PSP/PLUGINS/rumble/rumble.log`. It shows every pointer the rules follow and
  what they read.

## Building

The *Build* workflow compiles the plugin on every push. To build locally,
install the [pspdev toolchain](https://github.com/pspdev/pspdev) and run
`make` in `src/`.

## License

MIT, see [LICENSE](LICENSE).

The code was written with the help of an AI assistant (Claude). Each game's
status in the table says whether its rules were tested in the real game.
