# Contributing

*[Leia em português](CONTRIBUTING.pt-BR.md)*

There are two ways to help:

- **Rumble rules for a game** (a text file, no programming): sent by
  **e-mail** and published on archive.org. See below.
- **Improvements to the plugin's code**: sent as **pull requests** here on
  GitHub. See [Contributing code](#contributing-code).

# Adding rumble to a game

Every game is one text file: `PSP/PLUGINS/rumble/rules/<GAMEID>.ini`, with
the ID written without the dash (`ULUS-10041` → `ULUS10041.ini`). The plugin
picks it by the disc's ID. Start from `rules/TEMPLATE.ini`, which comes with
the plugin.

You do not need to compile anything: install the plugin from a release, put
your rules file into `PSP/PLUGINS/rumble/rules/`, and edit it while the game
runs (it is re-read every second). The same guide comes in the release zip as
`HOW-TO-CONTRIBUTE.txt`.

## 1. Find the values

You need the address of each value that should cause rumble: health, ammo in
the clip, vehicle damage...

**From CWCheat codes** (the easiest way). Cheat sites list codes per game ID.
CWCheat addresses are counted from `0x08800000`:

- `_L 0x2AAAAAAA 0xVVVVVVVV` (32-bit write) → address `0x08800000 + AAAAAAA`.
- `_L 0x1AAAAAAA ...` (16-bit) and `_L 0x0AAAAAAA ...` (8-bit) work the same.
- Pointer codes: `_L 0x6AAAAAAA 0xVVVVVVVV` + `_L 0x000T0001 0xOOOOOOOO`
  mean "read the pointer at `0x08800000 + AAAAAAA`, then write at pointer +
  `OOOOOOOO`". In a rule that is `address = 0x08800000 + AAAAAAA` and
  `offsets = 0xOOOOOOOO`.

Example from GTA VCS (EU): *Infinite Health* is `_L 0x603C8530 0x42C80000` /
`_L 0x00020001 0x000004E4`, so health is `address = 0x08BC8530`,
`offsets = 0x4E4`, `type = float`.

Prefer pointers to fixed addresses: in many games the player lives in memory
allocated at run time and moves between sessions.

**By searching memory.** PPSSPP's debugger (standalone) can search for a value
and watch it change. Search for your ammo count, fire, search for the new
count, and repeat.

## 2. Write the rules

```ini
[rule]
name = pistol
address = 0x08BC8530       ; fixed address, or the start of a pointer chain
offsets = 0x5D4            ; optional; several = several pointer steps
type = s32                 ; u8 s8 u16 s16 u32 s32 float
trigger = decrease         ; decrease increase change nonzero above below
motor = weak               ; strong weak both
strength = 80              ; % (or scale = % per unit of change)
max_delta = 1              ; ignore bigger jumps (reloads, loading)
frames = 3                 ; how long a trigger rumbles
settle_frames = 0          ; this rule's wait after the address appears
```

Every key:

| Key | Meaning |
| --- | --- |
| `address`, `offsets` | Where the value is. With `offsets`, `address` holds a pointer; each offset but the last is another pointer step. |
| `type` | Size and kind of the value. |
| `trigger` | `decrease`/`increase`/`change` fire when the value moves by at least `min_delta` (and at most `max_delta`, if set). `nonzero`, `above`, `below` (with `threshold`) rumble for as long as they hold. |
| `motor` | `strong` = left/large motor, `weak` = right/small, `both`. |
| `strength` | Fixed strength in %. |
| `scale` | Instead of `strength`: % per unit of change (10 damage × `scale = 3` = 30%). |
| `min_strength` | With `scale`: the weakest a trigger may rumble, in %, so small changes are still felt. |
| `max_strength` | The strongest this rule may rumble, in %. In `[main]` it caps every rule. |
| `ignore_below` | Edge triggers: ignore changes that start below this value (e.g. a burning car losing health by itself). |
| `min_delta`, `max_delta` | Smallest and largest change that counts. |
| `frames` | Duration of an edge trigger, in frames (60 = 1 s). |
| `settle_frames` | After the address appears or changes (boot, loading a save, a new vehicle), watch for this long before reacting. Values going the "wrong" way (up, for a `decrease` rule) restart the wait. Default: `[main]`'s. |
| `if_address`, `if_offsets`, `if_type`, `if_mask` | Optional condition: the rule only runs while this value is nonzero (or `value & if_mask` is nonzero). GTA VCS uses it for "the player is in a vehicle". |
| `enabled` | `0` turns the rule off. |
| `version` | Plugin 1.5.0+. Only for these disc versions (`DISC_VERSION` in `PARAM.SFO`, shown in the log): `3.00`, `1.05, 2.00`, or `!3.00` for every version but 3.00. Also works in `[patch]`. |

`[main]` keys are explained in `TEMPLATE.ini`.

All strengths are relative to the plugin's maximum: 100% in a rules file is
60% of the controller's motor, a level calibrated on the PS2 GTA games.

### Patches: when the game keeps no pointer you can use

Some values cannot be reached from a fixed address: GTA VCS, for instance,
keeps no fixed pointer to the player's current vehicle. CWCheat authors solve
this with a small hook in the game's code that saves the pointer somewhere
fixed, and a rules file can do the same with a `[patch]` block:

```ini
[patch]
name = current_car
check = 0x08953AE8 0x8C900000   ; the original instruction must be this
write = 0x08802014 0x8C900000   ; code for the hook...
write = 0x08953AE8 0x0A200805   ; ...and the jump into it
```

The writes happen once, after the plugin starts, and only if every `check`
matches; otherwise the log says the patch was not applied (usually a
different version of the game). When two disc versions share an ID but not
their addresses, keep a copy of each rule per version, marked with `version`. Words that are also checked are written last,
so a hook goes live only once its code is complete. Patches need MIPS
assembly; copy them from tested CWCheat codes whenever you can, and say so in
the file.

## 3. Test

- `test = 1` first: if the controller does not rumble every 3 s, fix the setup
  before the rules.
- `log = 2` writes every value change to `PSP/PLUGINS/rumble/rumble.log`, with
  the frame number; `log = 3` also shows each pointer step once a second.
- `dump = N` in `[main]` (plugin 1.5.0+): change N while the game runs (the
  file is reread every second) and the game RAM is saved to
  `PSP/PLUGINS/rumble/ram_N.bin`, from 0x08800000. Make two dumps (say, before
  and after firing) and compare them in a hex editor or memory search tool to
  find addresses. The value N has at boot never dumps.
- Check loading a save, dying, cutscenes and menus: they often change values
  without the player doing anything. `max_delta`, `settle_frames` and `if_*`
  are there to filter those out.

## 4. Send it

E-mail your `<GAMEID>.ini` to **misaelvieira93@vivaldi.net**, with the subject
`Rumble rules - <game name> (<GAMEID>)`. Tell:

- what rumbles (damage, gunfire, crashes...).

Rules files are published at
[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin),
not in this repository: please do not open pull requests with game rules.
Please only send rules you tested in the game, or say they are untested.

# Contributing code

Bug fixes and new features for the plugin (new trigger types, better
diagnostics, support for more PPSSPP setups...) are welcome as pull requests.

**Layout:**

- `src/main.c`: the whole plugin (C, PSP SDK).
- `src/Makefile`, `src/exports.exp`: the build.
- `release/`: what goes into the release zip besides `rumble.prx` (the
  `plugin.ini`, the rules template, the test file and the contributor
  guides).

**Build:** install the [pspdev toolchain](https://github.com/pspdev/pspdev)
and run `make` in `src/`. You can also just push to your fork: the *Build*
workflow compiles the plugin and offers the result as a download in the
*Actions* tab.

**Test:** copy `rumble.prx` and the `release/PSP` folder into RetroArch's
`saves` folder (the PPSSPP core's memory stick), and check with:

- the test file (`teste/default.ini` copied into `rules/`): the controller
  must rumble every 3 seconds;
- the rules of a game you own (from archive.org), with `log = 2` or `log = 3`;
- a game without rules: the plugin must do nothing.

**Pull request:**

1. Fork this repository and create a branch for your change.
2. Keep the rules file format compatible: existing rules files must keep
   working. If you add a key, document it in `CONTRIBUTING.md`,
   `CONTRIBUTING.pt-BR.md`, `release/HOW-TO-CONTRIBUTE.txt`,
   `release/COMO-CONTRIBUIR.txt` and `TEMPLATE.ini`.
3. Open the pull request describing what changed, why, and how you tested it
   (RetroArch version, OS, controller, games). The *Build* check must pass.
