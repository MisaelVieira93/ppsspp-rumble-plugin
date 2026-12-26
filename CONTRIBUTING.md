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
trigger = decrease         ; decrease increase change nonzero above below level
motor = weak               ; strong weak both
strength = 80              ; % (or scale = % per unit of change)
max_delta = 1              ; ignore bigger jumps (reloads, loading)
frames = 3                 ; how long a trigger rumbles
settle_frames = 0          ; this rule's wait after the address appears
```

Every key, by subject:

**Where the value is**

| Key | Meaning |
| --- | --- |
| `address`, `offsets` | Where the value is. With `offsets`, `address` holds a pointer; each offset but the last is another pointer step. |
| `type` | Size and kind of the value. |

**When it fires**

| Key | Meaning |
| --- | --- |
| `trigger` | `decrease`/`increase`/`change` fire when the value moves by at least `min_delta` (and at most `max_delta`, if set). `nonzero`, `above`, `below` (with `threshold`) rumble for as long as they hold. `level` (plugin 1.6.4+) uses the value itself as the strength, see [below](#when-the-value-is-the-strength-trigger--level). |
| `min_delta`, `max_delta` | Smallest and largest change that counts. |
| `ignore_below` | Edge triggers: ignore changes that start below this value (e.g. a burning car losing health by itself). |
| `ignore_above` | Plugin 1.6.0+. Edge triggers: ignore changes that start above this value (e.g. a wheel landing from the air, at 1.0). |
| `ignore_new_below` | Plugin 1.6.0+. No rumble when the new value is below this, e.g. `1` so a weapon slot that empties does not rumble. |
| `repeat_frames` | Plugin 1.6.0+. The rule only fires when its previous trigger was at most this many frames ago, so the first shot of a burst does not fire. Useful to add the weak motor from a shotgun's second shot in a row. |
| `group` | Plugin 1.6.0+. A name shared by several rules: when two or more of them fire on the same frame, none rumbles. Useful so a weapons cheat, which fills every slot at once, does not rumble. |

**Strength**

| Key | Meaning |
| --- | --- |
| `motor` | `strong` = left/large motor, `weak` = right/small, `both`. |
| `strength` | Fixed strength in %. |
| `scale` | Instead of `strength`: % per unit of change (10 damage × `scale = 3` = 30%). With `trigger = level`: % per unit of the value. |
| `min_strength` | With `scale`: the weakest a trigger may rumble, in %, so small changes are still felt. |
| `max_strength` | The strongest this rule may rumble, in %. In `[main]` it caps every rule. |

**Duration and waiting**

| Key | Meaning |
| --- | --- |
| `frames` | Duration of an edge trigger, in frames (60 = 1 s). With `trigger = level`: how long the rumble goes on when the value stops changing. |
| `delay_frames` | Plugin 1.6.0+. Edge triggers: the pulse starts this many frames (1/60 s) after the trigger, e.g. a grenade that explodes 2 s after it is thrown. |
| `cancel_address`, `cancel_offsets`, `cancel_type` | Plugin 1.6.0+. With `delay_frames`: the pulse is cancelled if this value changes between the trigger and the pulse, e.g. health going up when entering an ambulance. |
| `settle_frames` | After the address appears or changes (boot, loading a save, a new vehicle), watch for this long before reacting. Values going the "wrong" way (up, for a `decrease` rule) restart the wait. Default: `[main]`'s. |

**Conditions (the rule only runs while...)**

| Key | Meaning |
| --- | --- |
| `if_address`, `if_offsets`, `if_type`, `if_mask` | Optional condition: the rule only runs while this value is nonzero (or `value & if_mask` is nonzero). Example: "the player is in a vehicle". |
| `if_value` | Plugin 1.6.0+. With the condition above: the rule only runs while the value (after `if_mask`, if set) is one of these, e.g. `33, 32`, or is none of them with `!`, e.g. `!30, 31`. Useful to tell weapons apart. |
| `if_abs_above` | Plugin 1.6.0+. With the condition above: the rule only runs while the absolute value (read as `if_type`) is above this, e.g. a wheel turning in either direction. |
| `if_abs_below` | Plugin 1.6.0+. Like `if_abs_above`, but holds when the value (or vector length) is below. |
| `if_vector` | Plugin 1.6.0+. `2` or `3`: with `if_abs_above`, compares the length of 2 or 3 floats in a row at the condition address, e.g. a speed vector. |
| `if_minus_address`, `if_minus_offsets` | Plugin 1.6.0+. With `if_vector`: use the difference to this second vector, i.e. the distance between two points (e.g. explosion and player). |
| `if_track` | Plugin 1.6.0+. `1` = keep following the value while the `if_` condition is off, so a change in the same frame the condition turns on still counts. |
| `if2_address`, `if2_offsets`, `if2_type`, `if2_mask`, `if2_value`, `if2_abs_above`, `if2_vector` | Plugin 1.6.0+. A second condition, same keys as `if_*`. The rule runs only while both hold (e.g. car moving and not a bike). |
| `if3_address`, `if3_offsets`, ... | Plugin 1.6.3+. A third condition, same keys as `if2_*`. The rule runs only while all of them hold. |

**Other**

| Key | Meaning |
| --- | --- |
| `enabled` | `0` turns the rule off. |
| `version` | Plugin 1.5.0+. Only for these disc versions (`DISC_VERSION` in `PARAM.SFO`, shown in the log): `3.00`, `1.05, 2.00`, or `!3.00` for every version but 3.00. Also works in `[patch]`. |

`[main]` keys are explained in `TEMPLATE.ini`.

**Limits** (plugin 1.6.4): 160 rules and 96 KB per file, 3 conditions per
rule, 8 values in an `if_value` list, 8 patches, each with up to 16 `check` and
400 `write` lines (16 before 1.6.4). Rules past the limit are ignored, and the
log says so; a file over 96 KB is cut. Extra `check` and `write` lines are
ignored **without** a warning, so split a bigger patch into several blocks.
Plugin 1.6.0 stops at 64 rules and 64 KB. A rule for another disc version
(`version`) also counts.

Strengths go from 0 to 100%: 100% in a rules file is 50% of the controller
motor's full strength.

### When the value is the strength: `trigger = level`

Plugin 1.6.4 or newer. The other triggers react to a change; `level` follows a
value that already is a strength, such as one the game or a `[patch]` calculates
on every frame:

```ini
[rule]
name = game
address = 0x08803000       ; where the strength is
type = float
trigger = level
scale = 100                ; 1.0 in memory = 100%
motor = strong
frames = 6                 ; stops 6 frames after the last change
settle_frames = 0
```

- The strength is the absolute value × `scale`, limited by `max_strength`. The
  sign is ignored.
- The rumble only goes on while the value keeps changing: after `frames` frames
  without a change (the game is paused or loading, for example) it stops. If
  the strength can stay the same for longer, have the patch flip the sign on
  every frame to show that the value is still current.
- With `log = 1`, the log shows when it turns on and off, for how long, and the
  highest strength.

### Different discs with the same ID

When two disc versions share an ID but not their addresses, keep a copy of each
rule per version, marked with `version`.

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
different version of the game). Words that are also checked are written last, so a hook goes live
only once its code is complete.

Patches need MIPS assembly; copy them from tested CWCheat codes whenever you
can.

### Games that still ask for rumble

Some PSP games that also came out on consoles still make their rumble calls, but
the functions that would answer them are empty. When that is the case, a
`[patch]` can fill in those functions and write the requested strength to a
fixed address, and a single `trigger = level` rule plays it. This gives the
strength and duration the game itself asks for, without one rule per event. The
GTA rules work this way: see the GTA VCS (Europe) file, `ULES00502.ini`.

When the game makes no such calls, a patch can still work the rumble out from
something else the game calculates. The God of War rules use the camera shake
and the hits.

## 3. Test

- `test = 1` first: if the controller does not rumble every 3 s, fix the setup
  before the rules.
- The log is off (`log = 0`) in the published rules. `log = 1` shows the game ID,
  the disc version and each vibration; set it before starting the game.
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
- When you are done, set `log` back to 0.

## Using an AI assistant

You can make rules with the help of an AI chat assistant (Claude, ChatGPT,
Gemini...). Most of the rules for GTA Vice City Stories were made this way.
The AI does not run the game: it reads what you give it, writes the rules and
reads the logs, and you test in the game and say what feels right or wrong.

**What to give the AI at the start:**

- this file (`CONTRIBUTING.md`) and `TEMPLATE.ini`, so it knows every key;
- a working rules file as an example, from the
  [archive.org](https://archive.org/details/ppsspp_rumble_plugin) zip
  (`ULUS10160.ini` has both kinds of rules: one per event, and the game's own
  calls);
- the game ID and, if you have them, CWCheat codes for the game (they show
  where health, ammo, money and the player pointer are);
- what you want to rumble, and how it feels on the console version if you
  can compare (for example the PS2 version).

**A first message you can copy:**

> I want to add controller rumble to the PSP game `<game name>` (`<GAMEID>`)
> with the PPSSPP Rumble Plugin. Attached are the plugin's CONTRIBUTING.md,
> TEMPLATE.ini, an example rules file and the game's CWCheat codes. Write a
> `<GAMEID>.ini` with `log = 2`, starting with: damage to the player and
> gunfire. Do not guess addresses: if one is not in the codes, tell me how to
> find it with `log` and `dump`.

**Then work in rounds:**

1. Put the file the AI wrote in `PSP/PLUGINS/rumble/rules/`, play, and do the
   thing that should rumble (get hit, shoot, crash...).
2. Send the AI `PSP/PLUGINS/rumble/rumble.log` and say what happened: "it
   rumbled when I got shot, but also when I loaded the save", "nothing
   rumbled when I crashed".
3. When an address is missing, use `dump = N` before and after the event
   and give the AI the `ram_N.bin` files (compressed). It can compare them
   and find the value that changed. Dumps hold only the emulated game's
   memory.
4. One change at a time: ask for exactly what you want ("make the gunfire
   last longer", "do not rumble on sand") and test again.

**Tips:**

- Logs are better than descriptions: with `log = 2` the AI sees every value
  and the exact frame where it changed.
- Ask the AI to test with what it can (for example, checking your log
  against the new rule) before you play again.
- An AI can be confidently wrong. Never keep a rule that you did not see
  working in the game and in `rumble.log`.
- If the AI asks for a new plugin feature, try first with the keys that
  already exist: almost everything can be done with `if_*`, `min_delta`,
  `ignore_below`, `frames` and `delay_frames`.

## 4. Send it

E-mail your `<GAMEID>.ini` to **misaelvieira93@vivaldi.net**, with the subject
`Rumble rules - <game name> (<GAMEID>)`. Tell:

- the game name, region and disc version (`rumble.log` shows it with `log = 1`);
- what rumbles (damage, gunfire, crashes...);
- what you tested in the game and what you did not.

Rules files are published at
[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin),
not in this repository: please do not open pull requests with game rules.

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
`saves` folder (the PPSSPP core's memory stick) or standalone PPSSPP's memory
stick folder, and check with:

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
   (RetroArch or PPSSPP version, OS, controller, games). The *Build* check must pass.
