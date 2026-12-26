# PPSSPP Rumble Plugin

*[Leia em português](README.pt-BR.md)*

Controller vibration for PSP games played in RetroArch (PPSSPP core) or in the
standalone PPSSPP program on Linux and Windows.

> **Works in RetroArch with the PPSSPP core, and in standalone PPSSPP on
> Linux** (from version 2.0.3 on) **and Windows** (with Xbox-style
> controllers). macOS uses the same code as Linux and should work too, but was
> not tested. See [Requirements](#requirements).

## What it does

The PSP has no vibration motor, so its games never rumble. This plugin runs
inside the emulated PSP and makes the controller vibrate, following the rules
file of each game. In the games supported today, the vibration comes from the
game itself:

- **GTA:** the PSP versions still make their own rumble calls, but the PSP does
  nothing with them. The rules use those calls, with the strength and duration
  the game asks for.
- **God of War:** the game makes no rumble calls. The vibration is worked out
  from the game's own camera shake and hits.

A rules file can also watch values in the game's memory (health, ammo, vehicle
damage...) and vibrate when they change.

The project has three parts:

| Part | What it is | Where to get it |
| --- | --- | --- |
| **PPSSPP** (RetroArch core or standalone) | Passes the vibration on to the controller. | RetroArch's *Online Updater* or [ppsspp.org](https://www.ppsspp.org) |
| **Plugin** (`rumble.prx`) | Reads the game's memory and decides when to vibrate. The same file works for every game. | [Releases](../../releases) on this page |
| **Rules files** (`<GAMEID>.ini`) | One text file per game: where its vibration comes from and how strong it is. All supported games come together in one zip. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Without a rules file for the game, the plugin does nothing.

## Supported games

The rules for all these games come in a single zip at
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Game | ID | Disc | Status |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europe) | ULES-00502 | — | **tested** |
| GTA: Vice City Stories (Germany) | ULES-00503 | 1.02 | not tested in the game |
| GTA: Vice City Stories (USA) | ULUS-10160 | 1.03 and 1.02 ¹ (1.01 is not supported) | not tested in the game |
| GTA: Liberty City Stories (Europe) | ULES-00151 | 3.00 (Platinum) | **tested** |
| GTA: Liberty City Stories (Europe) | ULES-00151 | 1.05, 2.00 and 4.00 | not tested in the game |
| GTA: Liberty City Stories (USA) | ULUS-10041 | 1.05, 2.00, 3.00 and 4.00 | not tested in the game |
| GTA: Liberty City Stories (USA) | ULUS-10041 | 1.02 and 1.04 ¹ | not tested in the game |
| God of War: Chains of Olympus (Europe) | UCES-00842 | — | **tested** |
| God of War: Chains of Olympus (USA) | UCUS-98653 | — | not tested in the game |
| God of War: Ghost of Sparta (Europe) | UCES-01401 | — | **tested** |
| God of War: Ghost of Sparta (USA) | UCUS-98737 | — | not tested in the game |

¹ These discs use simpler rules, one per event, instead of the game's own
rumble calls.

"Tested" means the rules were played and checked in the real game. The other
versions were only checked in a simulation on a PC. To see the game ID and disc
version, set `log = 1` in the game's rules file, start the game and look at the
first lines of `PSP/PLUGINS/rumble/rumble.log`.

## Requirements

- One of these emulators:
  - **RetroArch** (any OS) with the **PPSSPP core**, from December 2026 or
    later. Update the core with *Online Updater → Update Cores*. A core with
    rumble support has the option *Cheats Refresh Interval*.
  - **Standalone PPSSPP**, depending on the system (see the table below).
- **Plugin 1.6.4 or newer.** The current rules do not work with older versions.
- A controller with vibration. In RetroArch, vibration must be on.

### Standalone PPSSPP

| System | Vibration |
| --- | --- |
| Linux | Needs PPSSPP 2.0.3 or newer. **Tested** |
| macOS | Should work from the same version on, but was not tested. |
| Windows | Works with Xbox-style (XInput) controllers. **Tested** on Windows 10. The DualSense does not rumble yet: a change that adds it, tested over USB and Bluetooth, was sent to PPSSPP and is waiting for approval. |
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
   it with the existing one:
   - Linux: usually `~/.config/ppsspp/`
   - Windows: the `memstick` folder next to `PPSSPPWindows64.exe`, or
     `Documents\PPSSPP\` if PPSSPP was installed with the installer.
3. In *Settings → System*, turn **Enable cheats** on and check that **Enable
   plugins** is on.
4. Start the game, open the pause menu, go to **Cheats** and set **Refresh
   interval** to 16 ms. With the default, 77 ms, the vibration is choppy.
5. Close the game and start it again.

## Updating

Update the plugin first, then the rules.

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
- **GTA:** the `[rule]` named `jogo` plays every rumble call of the game. Its
  `scale` changes them all together (100 = the strength the game asks for).
- **God of War:** the `[rule]` named `forte` is the strong motor and `fraco` is
  the weak one. Change the `scale` of each (100 = normal).
- **GTA discs marked with ¹ above:** each vibration has its own `[rule]`.
  Change its `strength` or `frames` (how long it lasts; 60 = 1 second), or add
  `enabled = 0` to turn it off.

The rules named `pedido_...` and `log_...` do not vibrate: they only write to
the log. The rule names and comments are in Portuguese.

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
- **DualSense on Windows:** see [Standalone PPSSPP](#standalone-ppsspp). If it
  vibrates in a strange way over USB, Windows is playing the sound through the
  DualSense, which vibrates with the audio. Choose another sound output.
- **Stopped working in Vice City Stories (USA, disc 1.02):** do not use
  CWCheat's "Current Car" codes at the same time. They change the same part of
  the game as the rules.
- **Something does not vibrate:** the log is off by default. Set `log = 1` in
  the rules file, start the game and look at `PSP/PLUGINS/rumble/rumble.log`.
  Its first lines show the game ID and disc version, then each vibration. A
  line with `not applied` means the rules do not know this version of the game.
  `log = 3` also shows every value and pointer the rules follow. Set it back to
  0 when you are done.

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
