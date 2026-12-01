# meter

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field on OS 1.7.3: **a time signature for each tape, followed by the metronome's accent, the count-in and the tape's bar lines, grid, snap and jumps, with x/8 meters clicking on eighth notes.**

![meter's page at 5/8, on beat one](media/page-5-8-beat-one.png)

*The unit's screen in an emulator running OS 1.7.3: meter's page at 5/8 while the tape plays, beat one's red edge lit.*

meter gives the unit a meter from 1/4 to 16/4 or from 1/8 to 16/8, as version 4 did. You choose it on the pack's page, and it is kept with the tape. The metronome accents the first click of each bar, an x/8 meter clicks on eighth notes, the count-in is one bar of the meter, and the tape's bar lines, grid lines, snap and jump keys go by the meter. The metronome's second sound plays beat one a fifth higher. At 4/4 the pack hands every decision back to the firmware but that accent. It changes ten places of the firmware: `source/profile.json` lists them as addresses, lengths and checksums, and holds no byte of the firmware.

## Use

1. Hold **shift** and press the **metronome** key, in any mode: the page opens (version 4: shift + help; see below). The same again, or the metronome key alone, closes it. A mode key or T1..T4 leave it as they leave TE's BPM page.
2. Set the meter with the knobs.
3. With the unit's metronome on, play the tape: the click and its accent follow the meter, and the page lights each beat as it sounds.
4. For a count-in (COUNT IN on in the unit's settings, the tempo not FREE): shift + record arms the tape, play starts the count-in, one bar of the meter, and the take starts after it.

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

### Why shift + metronome

The page is the tempo screen's companion, so it opens from the tempo screen's key. Shift + help is TE's user guide, hasis's `markers` takes help and shift + help on the tape screen (where a meter is set), and hasis's TUNE page opens on shift + help elsewhere. Shift + metronome is wanted by `tuning` and slow magic's `4loop` too; the base offers a key to the packs in file order, so the first of them on a unit takes it.

## Status

Version 5 is version 4 with atticusmas's page and accent: every meter, control and tape value of version 4 is kept. Its code is on atticusmas's unit as meter 13, the same code under another version number (OS 1.7.3, open-field base 50): it loads at every start with all ten places applied. Its page, its count-in and its 32 meters have not been tried by hand on the unit yet; earlier versions of the page and the accent were tried there. Off the unit:

- **Blackfin simulator:** the routines, 4,669,763 checks over all 32 meters and both clicks, registers kept; the two hooks against a stand-in of the firmware's function at four tempi and three tape speeds, and every meter's count-in; the page's logic against a stand-in of the base, version 4's tape value read and written. 0 failed.
- **Emulator** (OS 1.7.3 with open-field and 24 packs): every control above, all 32 pages, count-ins, a tape saved by version 4 (11/8 on quarter notes) opening as 11/8 and keeping both values after a change, and a 32-minute soak with the unit's timing modelled: 12,783 key and knob events through the whole list, the page opened 209 times, count-ins, no fault, nothing left out.

A test on a computer is not a try on a unit.

## Install

Tick it on open-field's install page once it is listed there, or copy `meter.pack` into the unit's `user/pk` folder in disk mode and restart.

If the unit does not start with it, hold the **help** key while switching on: it then starts with no packs, and you can delete the file in disk mode.

It needs the open-field base and no other pack. To remove it, delete `meter.pack` and restart: the unit ignores the meter kept in a tape.

## Limits

- OS 1.7.3 only. Each of the ten places has a checksum; on any other firmware a checksum fails and open-field leaves the whole pack out.
- The meter is kept with the tape twice: in version 4's member `meter`, read first, and in `meter_sig`, the member of atticusmas's earlier pack. So a tape of version 4 opens here, and version 4 reads a tape this version saved.
- The unit's tempo stays in quarter notes: 6/8 at tempo 120 clicks 240 eighth notes a minute. Turn the tan knob left for quarter notes.
- An odd x/8 meter on quarter notes is accented every two bars.
- The count-in's accent is on its last click, as the unit has it in 4/4.
- The stock sequencers and the drum stay 16 steps of 4/4.

## Files

| File | What |
| --- | --- |
| `meter.pack` | The pack, version 5: 54,129 bytes, SHA-256 `4e0294b919b84fa92634436a9c151ed8f2f6a9b9bd7ae4ce34d8358aeef2e82f` |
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
| `media/` | Screens of the unit (version 4's photos, and version 5's screens from the emulator) |
| `LICENSE` | MIT |

## Build

Copy `source/` into an open-field tree as `examples/meter/`, then:

```bash
python -I tools/pack_build.py build3 --recipe examples/meter/recipe.json --profile examples/meter/profile.json --out out/meter.pack
```

Built this way against open-field's main at `ef2ab725ac3301270ccfa771cf33c3596ea8668b` (base 50) or at `afed89716566089e00dffc61f24755373676d364`, it comes out byte for byte as the file here.

Unofficial; not made, endorsed or supported by Teenage Engineering. MIT licence.
