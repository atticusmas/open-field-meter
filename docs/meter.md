# meter: the guide

meter is an [open-field](https://github.com/LaP0573/open-field) pack that gives the OP-1 Field a time signature for each tape: 1/4 to 16/4 and 1/8 to 16/8. You choose it on the pack's page, and it is kept with the tape.

This guide is for `meter.pack` version 6 (54,193 bytes, SHA-256 `460dd61483ebd332c4520dcc90c471c92bc7e4f22cd508807b9210bafd16318c`). It is for OS 1.7.3 only.

## The page

Hold **shift** and press the **help** key, in any mode, to open it; again, or the metronome key alone, to close it. A mode key (synth, drum, tape, mixer) leaves it for that mode's screen, and T1..T4 for their page, as from TE's BPM page. Tap tempo is unchanged: the pack never takes the plain metronome key.

- **Blue knob:** the meter, 1/4 to 16/4, then 1/8 to 16/8.
- **Press the grey knob:** back to 4/4.
- **Tan knob:** the click of an x/8 meter: right on eighth notes (as it starts), left on quarter notes. The ochre box says EIGHTH or QUARTER. In an x/4 meter it does nothing.
- **Orange knob:** the metronome's level; its press switches the metronome's sound. The pack hands each turn and press to the BPM page's own control, so the two pages agree.

The page is TE's BPM page, put together on the unit each time it is made, from the unit's own `tempo.svg` and `op_font_34.svg`. The pack carries only references to them (a file's name, length and CRC-32, and stretches by offset), the groups that name the parts, the dots and the colours.

- Left: METER where the BPM page has SONG BPM, the time signature as large as its figures, and BAR . BEAT with where the tape is.
- Middle: TAPE in the link where the BPM page has LINK; TE's big metronome; the click's note in the ochre box.
- Right: the bar's beats as dots (two rows from 10), beat one red, x/8 meters grouped in threes where they divide so; the beats and the note in the places of CMS and IPS.
- While the tape plays, each beat's dot lights as it sounds, BAR and BEAT count, and on beat one the left panel's edge flashes red. Both metronomes' arms swing as the BPM page's do.
- On a unit whose two pictures are not OS 1.7.3's own (by length and CRC-32), no page is made or shown, and the log says so once. The meter then cannot be changed on that unit, and shift + help is still taken there, so TE's user guide does not open. A tape's kept meter still applies, and the click, the count-in and the grid follow it.

![15/8 on eighth notes](../media/page-15-8-eighths.png)

## What follows the meter

| What | How |
| --- | --- |
| The tape screen's grid | Bar lines fall on this meter's bars. The ticks between follow the grid level: bar, groups, beats, half-beats (6/8: bar, dotted quarters, eighths, sixteenths) |
| The grid's step | Previous/next bar (MIDI CC 82/83, and the keys) and the snap of lift and drop step by one grid line of this meter: a bar at a setting that shows bars only |
| Next clip edge or bar line | The bar it falls back to is this meter's |
| The metronome's click | Quarter notes in x/4. Eighth notes in x/8: one more click half a beat after each quarter note, on the tape's own positions. On quarter notes with the tan knob to the left |
| Metronome accent while the tape runs | The first click of each bar, every bar, 7/8 too. On quarter notes the odd-eighth meters (5/8, 7/8, 9/8, 11/8, 13/8, 15/8) end mid-quarter, so the accent falls every **other** bar |
| The metronome's second sound | The firmware's second sound never played an accent: every click was alike, in 4/4 too. Now beat 1 sounds a fifth higher, at the same level; the other beats are exactly stock. In every meter, 4/4 included, and in the count-in. The first sound keeps the firmware's own accent: beat 1 louder, the others at half |
| Count-in | One bar of this meter: its quarter notes in x/4 and in an even x/8 on quarter notes, its eighth notes in an x/8 on eighth notes and in an odd x/8 on either. Its accent is on its **last** click, as the firmware has it |
| The count-in's popup | Counts 1 to the clicks of the bar |

**In 4/4 the unit is the stock firmware, but for the second sound's accent.** The simulator checks confirm each routine answers what the firmware's own instructions do, and that the second sound's other beats are exactly stock. The beat hook hands the firmware's answer back as it came; the count-in hook leaves the firmware's record alone and the metronome reads an exact copy of it; the popup reads the firmware's own number. One exception: the tape grid's two tables hold bars only until the pack's first frame after a start, and then 4/4's values. In an emulator the tape screen came up at its bars-only setting at every start, where the two agree, and every grid setting in 4/4 gave the stock picture. If the base does not serve the pack's card (see Risks), no frame comes and the grid stays bars only.

### The count-in

With TE's COUNT IN on and the tempo not in FREE: shift + record starts the count-in by itself, one bar of the meter, and the take starts after it.

![The count-in on the tape screen](../media/count-in-with-deck.png)

*The count-in in 2/4, shown on the tape screen of the pack `deck`.*

### The second sound's pitch

The second sound is a square wave through a soft low-pass filter. The metronome's level sets both its loudness and its pitch: the square's half-period is 101 − k samples, with k = level × 80 / 32768. That is about 218 Hz at the lowest level and 1002 Hz at the top, at 44.1 kHz. On beat 1 the half-period is the whole number nearest two thirds of that, a fifth up. The filter is opened by the same 3/2, so the click keeps its level (within 0.3 dB in a model of the sound).

| Level | The other beats | Beat 1 | Off a true fifth |
| --- | --- | --- | --- |
| lowest | 218.3 Hz | 329.1 Hz | +9 cents |
| a quarter | 272.2 Hz | 408.3 Hz | 0 |
| half | 361.5 Hz | 537.8 Hz | −14 cents |
| three quarters | 537.8 Hz | 816.7 Hz | +21 cents |
| top | 1002.3 Hz | 1470.0 Hz | −39 cents |

A fifth rather than an octave: with whole samples, the fifth is never more than a third of a sample off, at most 39 cents. The octave would be exact on every other step of the level but up to 74 cents flat on the steps between.

## Risks and the way out

- It changes **10 places** of the firmware. Five run on the audio thread: the accent, the second sound's pitch, the beat hook, the count-in hook and the load of the count-in's record. The count-in popup's number runs on the display thread.
- Two places are hooks with a trampoline, both from version 4 (which had seven such places): the first instructions of the metronome's beat function and of the count-in's step function run from a room of the pack's, and the pack's function runs behind them. Every register but R0 at the beat hook, which carries the pack's answer, goes back as the firmware's function left it.
- The routines call nothing of the firmware's. Each hook runs the firmware's own function once, from its room, and then the pack's. None divides or sets up a hardware loop.
- Off the page, the audio routines write two of the firmware's words: the metronome's phase, put back after an eighth note between two quarters, and the count-in's length, set to the meter's clicks while no count-in runs (left alone at four quarter-note clicks).
- The page calls 17 functions at their OS 1.7.3 addresses, from the frame function, on the display thread. 11 are the firmware's: the metronome's place in its beat; four for the tempo page's slewed arm angle (set, step, read, start); the two halves of a guard for a value made at its first use; a turn matrix; the tempo page's controller and its knob and key handlers. 6 are float steps of the processor's boot ROM: add, subtract, multiply, divide, sine, and to a whole number.
- It steps the tempo page's own arm and writes its state: the way it swings and the phase it was last drawn at, and it makes the arm's value if the tempo page has not. It reads three more firmware words: the tape's mode, the metronome's sound and its level.
- The orange knob hands its turns and presses to the tempo page's knob and key handlers from the display thread. The firmware calls them from the key thread. This is the least sure part.
- Nothing checks those addresses themselves. The ten places' checksums leave the whole pack out on another firmware, and the page is made only when the unit's `tempo.svg` and `op_font_34.svg` have OS 1.7.3's length and CRC-32; without the page none of the 17 is called. That the addresses hold what is said rests on the author's reading. An emulator running OS 1.7.3 went through them.
- The pack keeps the meter in each tape's file twice: version 4's member `meter` (`bottom`, `click`, `top`, `version`), read first, and `meter_sig` (`click`, `den`, `num`, `version`), the member of atticusmas's earlier pack. A tape of either opens here, and both read what this version writes. The stock firmware ignores them.
- The base serves a limited number of cards (128 with loader N2 and base 42 or later, 32 before; the first packs in file order get them). A unit with more leaves this pack's card unserved: its ten places are still applied, but its page cannot open, a tape's kept meter is not applied, and the tape's grid shows bars only at every setting. Remove the pack there.
- If the unit misbehaves, hold help while switching on (no pack loads), then delete `meter.pack` in disk mode.
