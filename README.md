# meter

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field on OS 1.7.3: **a time signature for each tape, followed by the metronome's accent, the count-in and the tape's bar lines, grid, snap and jumps, with x/8 meters clicking on eighth notes.**

![meter's page at 5/8, on beat one](media/page-5-8-beat-one.png)

*The unit's screen in an emulator running OS 1.7.3: meter's page at 5/8 while the tape plays, beat one's red edge lit.*

meter gives the unit a meter from 1/4 to 16/4 or from 1/8 to 16/8, as version 4 did. You choose it on the pack's page, and it is kept with the tape. The metronome accents the first click of each bar, an x/8 meter clicks on eighth notes, the count-in is one bar of the meter, and the tape's bar lines, grid lines, snap and jump keys go by the meter. The metronome's second sound plays beat one a fifth higher. At 4/4 the unit behaves as the stock firmware but for that accent, and for the tape grid, which shows bars only until the pack's first frame after a start. It changes ten places of the firmware: `source/profile.json` lists them as addresses, lengths and checksums, and holds no byte of the firmware.

## Use

1. Hold **shift** and press the **help** key, in any mode: the page opens (as in version 4; see below). The same again, or the metronome key alone, closes it. A mode key or T1..T4 leave it as they leave TE's BPM page.
2. Set the meter with the knobs.
3. With the unit's metronome on, play the tape: the click and its accent follow the meter, and the page lights each beat as it sounds.
4. For a count-in (COUNT IN on in the unit's settings, the tempo not FREE): shift + record starts the count-in by itself, one bar of the meter, and the take starts after it.

| Control | What it does |
| --- | --- |
| Blue knob | The meter: 1/4 to 16/4, then 1/8 to 16/8 |
| Tan knob | The click of an x/8 meter. Right: on eighth notes (as the pack starts). Left: on quarter notes. The box says EIGHTH or QUARTER. It does nothing in an x/4 meter |
| Press the grey knob | Back to 4/4 |
| Orange knob | The metronome's level; its press switches the metronome's sound, as on TE's BPM page |

The page is TE's BPM page put together on the unit from its own `tempo.svg` and font: the pack carries only instructions (stretches of those files by offset, and its own groups, dots and colours), no picture. The full guide is [docs/meter.md](docs/meter.md).

| | |
| --- | --- |
| ![15/8 on eighth notes](media/page-15-8-eighths.png) | ![2/4 playing](media/page-2-4-playing.png) |

![All 32 meters](media/all-32-meters.png)

*Every meter's page, in the order the blue knob steps through them (an emulator running OS 1.7.3).*

### The key

Shift + help, as in version 4. Shift + metronome is wanted by several packs (`tuning`, `4loop`), and the base gives a chord to the first pack in file order that wants it: in an emulator on 2026-12-04, with 4loop on, a page on shift + metronome could not be opened at all, and with `tuning` on, tuning's page could not. Shift + help is TE's user guide, which this pack takes; by the earlier author's account, hasis's `markers` (on the tape screen) and TUNE want it too. By the same rule, beside `markers.pack` (before `meter.pack` in file order) meter's page cannot open where markers takes the chord (by that account, on the tape screen), and beside `tune.pack` (after it) TUNE's page cannot open, since meter takes the chord in every mode. Neither pair was tried.

## Status

This file is version 6. Version 5 was the number of two earlier files of this pull request; neither was merged or released. It is version 4 with atticusmas's page and accent: version 4's 32 meters and its value kept with the tape are kept, but the knobs and a few other things changed (see "Changed from version 4"). Its code before the changes of 2026-12-04 (below) is on atticusmas's unit as meter 13, under another version number (OS 1.7.3, open-field base 50): it loads at every start with all ten places applied. This file has not run on any unit. Its page, its count-in and its 32 meters have not been tried by hand on the unit yet; earlier versions of the page and the accent were tried there. Off the unit, the author's account of the code before those changes:

- **Blackfin simulator:** the routines, 4,669,763 checks over all 32 meters and both clicks, registers kept; the two hooks against a stand-in of the firmware's function at four tempi and three tape speeds, and every meter's count-in; the page's logic against a stand-in of the base, version 4's tape value read and written. 0 failed.
- **Emulator** (OS 1.7.3 with open-field and 24 packs): every control above, all 32 pages, count-ins, a tape saved by version 4 (11/8 on quarter notes) opening as 11/8 and keeping both values after a change, and a 32-minute soak with the unit's timing modelled: 12,783 key and knob events through the whole list, the page opened 209 times, count-ins, no fault, nothing left out.

Since then, in the second file numbered 5 (2026-12-04): the key, the grid tables' layout in the file and their values before the pack's first frame, and the guide's count-in step. That file ran in an emulator the same day (OS 1.7.3, open-field base 51): the page and its controls on shift + help, the clicks, accents and count-ins in the audio, the tape's grid, jumps and kept values (the pictures equal to those of the code before the changes), and the pack beside 22 others.

Changes for version 6 (2026-12-04): four guards on the page (no page, and so no orange knob, where the page's picture cannot be made, and no second show from the frame once the page is shown; a bound on the arms' loop; nothing handed on when the tempo page's controller is missing; the lit dot kept within its row), the version number, four of the profile's `does` texts, and this guide. This file ran in an emulator the same day (OS 1.7.3, open-field base 51): the page and its controls, the clicks, accents and count-ins, the tape's grid, jumps and loop, the pack beside 22 others, and a start with a changed `tempo.svg` (no page shows and the unit runs on). It has not run on a unit.

A test on a computer is not a try on a unit.

## Changed from version 4

- **The knobs.** The blue knob now steps one list of 32 meters (was: the top number). The second (tan) knob is now the click of an x/8 meter (was: the bottom number). The fourth (orange) knob is now the unit's own metronome level and, pressed, its sound: settings of the unit, the same as on TE's BPM page, not of the pack (was: the click of an x/8 meter). The third (grey) knob's press is still 4/4.
- **The tempo screen** no longer shows the meter.
- **The log lines** are now `meter: set to 3/4` and the like (was: `meter: now 3/4, an accent every 3 beat(s)`, and counts from time to time). Its lines about the meter and the tape, two error lines included, stop after 24 a session.
- **The tape grid** differs at some settings. In x/4 (1/4, 2/4 and 4/4 unchanged), setting 2 shows the meter's groups (8/4: two lines a bar), or bars only in 3/4, 5/4, 7/4, 11/4 and 13/4 (was: a line every beat, or every two beats). In x/8, setting 3 shows eighths (was: quarters in an even x/8) and setting 4 sixteenths (was: eighths); setting 2 shows bars only in 5/8, 7/8, 11/8 and 13/8 (was: eighths), and twice version 4's lines in 4/8, 8/8 and 16/8. 8/8 is no longer drawn as 4/4.
- **The count-in of an odd x/8 on quarter notes** is now a bar of eighth notes (was: quarter notes, 7 in 7/8).

## Install

Tick it on open-field's install page once it is listed there, or copy `meter.pack` into the unit's `packs` folder in disk mode and restart.

If the unit does not start with it, hold the **help** key while switching on: it then starts with no packs, and you can delete the file in disk mode.

It needs the open-field base and no other pack. The code before version 6 ran in an emulator on base 51, and by the author's account on a unit with base 50. To remove it, delete `meter.pack` and restart: the unit ignores the meter kept in a tape.

## Limits

- OS 1.7.3 only. Each of the ten places has a checksum; on any other firmware a checksum fails and open-field leaves the whole pack out.
- The tape grid's two tables hold bars only until the pack's first frame, then the meter's values. If the base does not serve the pack's card (more cards on the unit than the base serves: 128 with loader N2 and base 42 or later, 32 before), the page cannot open and the grid stays bars only at every setting, in 4/4 too: remove the pack.
- The meter is kept with the tape twice: in version 4's member `meter`, read first, and in `meter_sig`, the member of atticusmas's earlier pack. So a tape of version 4 opens here, and version 4 reads a tape this version saved.
- The unit's tempo stays in quarter notes: 6/8 at tempo 120 clicks 240 eighth notes a minute. Turn the tan knob left for quarter notes.
- An odd x/8 meter on quarter notes is accented every two bars.
- The count-in's accent is on its last click, as the unit has it in 4/4.
- The stock sequencers and the drum stay 16 steps of 4/4.

## Files

| File | What |
| --- | --- |
| `meter.pack` | The pack, version 6: 54,193 bytes, SHA-256 `460dd61483ebd332c4520dcc90c471c92bc7e4f22cd508807b9210bafd16318c` |
| `source/recipe.json` | Its name, version, sources and picture |
| `source/profile.json` | Its ten places in the firmware: addresses, lengths and checksums. No byte of the firmware |
| `source/meter_table.s` | Its table of changes, made from `profile.json` by open-field's `tools/table_build.py` |
| `source/meter.cpp` | The pack: the meter, the click, the count-in, the page |
| `source/meter.s` | The small routines the places call |
| `source/meter_hooks.s` | The two hooks with a trampoline (from version 4) |
| `source/meter_data.h` | The words each meter's routines read |
| `source/meter-page.svg.make`, `source/meter_face.h` | The page's picture instructions, and the places of its parts |
| `source/meter_card.s`, `source/meter_pictures.s` | Made from `recipe.json` by open-field's `tools/pack_build.py`: the card and the directory of pictures |
| `docs/meter.md` | The full guide |
| `media/` | Screens of the unit (version 4's photos, and screens from the emulator of an earlier file numbered 5; version 6 draws the page the same) |
| `LICENSE` | MIT |

## Build

Copy `source/` into an open-field tree as `examples/meter/`, then:

```bash
python -I tools/pack_build.py build3 --recipe examples/meter/recipe.json --profile examples/meter/profile.json --out out/meter.pack
```

Built this way against open-field's main at `45d6cb36e6db957d1e26852d5fd0cead998a23da` (base 51), `ef2ab725ac3301270ccfa771cf33c3596ea8668b` (base 50) or at `afed89716566089e00dffc61f24755373676d364`, it comes out byte for byte as the file here.

Unofficial; not made, endorsed or supported by Teenage Engineering. MIT licence.
