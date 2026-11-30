/* meter: the small routines the firmware reaches at the pack's `call` places (profile.json). Each stands in for a few
 * instructions in the middle of a function of the firmware: it does what they did, with this pack's meter in place of
 * four beats to a bar, and keeps every register the code behind it still reads. None calls anything, so RETS needs no
 * keeping: the host function made its frame with LINK and gives RETS back at its UNLINK. Each reads op1f_meter_words,
 * which the frame function (meter.cpp) writes one word at a time; in 4/4 every routine answers exactly what the
 * firmware does. The two hooks with trampolines (the beat function and the count-in's step) are in meter_hooks.s.
 *
 * op1f_meter_words, as meter.cpp lays them out:
 *   +0  the bar's seconds at one beat a second, float bits (240.0 in 4/4)
 *   +4  the accent's modulus: click n is accented when n mod it is 1 (4 in 4/4)
 *   +8  the count-in's clicks (4 in 4/4)
 *   +12 written by the accent routine: the number of the click that has just begun, for the page
 *   +16 1 when an x/8 meter clicks on eighth notes (read by the beat hook)
 *   +20 1 when the count-in's clicks are eighth notes (read by the count-in hook)
 *   +24 written by the beat hook, cleared here: 1 when the click is an eighth note between two quarters (v10)
 *   +28 written by the beat hook: the metronome's phase as that eighth note found it (v10)
 *
 * The registers each may change were read from the code behind each place (the author's notes): R0, R2, R3, P0
 * and CC where a call of the firmware's follows at once, and the ones named below. One routine reads no word of the
 * meter: op1f_meter_click_pitch gives the metronome's second sound an accent, beat one a fifth higher, in every meter. */
.text
.align 2

/* G1 (the tape screen's grid) and B1 (the search for the next clip edge or bar line). In place of the load of 240.0
 * into R0, before a division by R1: R0 = the bar's seconds at one beat a second. Keeps R1. Changes P0. */
.global op1f_meter_bar_seconds
.type op1f_meter_bar_seconds, STT_FUNC
op1f_meter_bar_seconds:
    P0.H = op1f_meter_words;
    P0.L = op1f_meter_words;
    R0 = [P0];
    RTS;
.size op1f_meter_bar_seconds, .-op1f_meter_bar_seconds

/* M1 (the metronome's accent while the tape runs, on the audio thread). In place of the four steps that take the click's
 * number modulo four. R0 = the number of the click that has just begun, 1 at the tape's start: the beat function's
 * answer, which the beat hook (meter_hooks.s) makes a count of eighth notes when an x/8 meter clicks on them. Answers
 * R0 = 1 for an accent (n mod the modulus is 1), else 0, with CC set so the code behind keeps R0 as it is. Keeps R1
 * (the click's play flag). Changes R2, R3 and P0; R4 is kept on the stack. A negative n is never accented, as in the
 * firmware. n mod m by restoring subtraction of m shifted left 20 down to 0 places: right for any n below m x 2^21,
 * which no tape reaches; no division, no loop, the same 88 instructions every time. v13: a modulus of 1 accents
 * every click but 0, in a few.
 * v10: the firmware sets the metronome's phase to 0 at every click, just before this place. For the eighth note
 * between two quarters (the beat hook's mark at +24) the phase is put back as that click found it, so the BPM page's
 * arms keep swinging once a quarter note, as stock: op1f_meter_phase_at holds the phase word's address. */
.global op1f_meter_accent
.type op1f_meter_accent, STT_FUNC
op1f_meter_accent:
    P0.H = op1f_meter_words;
    P0.L = op1f_meter_words;
    [P0 + 12] = R0;                     /* the click's number, for the page: one word the frame reads */
    R2 = [P0 + 24];
    CC = R2 == 0;
    IF CC JUMP 1f;                      /* a quarter note (always, but in an x/8 meter on eighth notes) */
    R2 = 0;
    [P0 + 24] = R2;
    R3 = [P0 + 28];                     /* the phase as the eighth note found it */
    P0.H = op1f_meter_phase_at;
    P0.L = op1f_meter_phase_at;
    P0 = [P0];
    [P0] = R3;                          /* back where the firmware's own 0 stood */
    P0.H = op1f_meter_words;
    P0.L = op1f_meter_words;
1:  CC = R0 < 0;
    IF CC JUMP 2f;
    R2 = [P0 + 4];
    CC = R2 == 1;
    IF CC JUMP 3f;                      /* v13: a modulus of 1 (1/4, 1/8, 2/8 on quarters): every click is a bar's first */
    [--SP] = R4;
    .irp k, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
    R3 = R2 << \k;
    CC = R3 <= R0 (IU);
    R4 = R0 - R3;
    IF CC R0 = R4;
    .endr
    R4 = [SP++];
    CC = R0 == 1;
    R0 = CC;
    CC = R0 <= 1 (IU);
    RTS;
3:  CC = R0 == 0;                       /* click 0 is no click of a bar, as n mod m == 1 has it */
    IF CC JUMP 2f;
    R0 = 1;
    CC = R0 <= 1 (IU);
    RTS;
2:  R0 = 0;
    CC = R0 <= 1 (IU);
    RTS;
.size op1f_meter_accent, .-op1f_meter_accent

/* C4 (v10: the count-in popup's number, on the display thread). In place of the load of the beats left as the popup
 * last saw them (R1 = [0x848d712c]); the code behind prints 4 less R1. While a count-in of this pack's runs, the
 * count-in hook keeps op1f_meter_popup at its clicks left + 4 - its clicks, so the popup counts 1 to the number of
 * clicks; otherwise that word holds 0x7fffffff and R1 is the firmware's own value, through op1f_meter_popup_at. The
 * word is read once, so a change on the audio thread gives one value or the other, never half of each. Changes R1 (the
 * answer), R2 and P0 and CC, which the code behind writes before it reads them. */
.global op1f_meter_popup_number
.type op1f_meter_popup_number, STT_FUNC
op1f_meter_popup_number:
    P0.H = op1f_meter_popup;
    P0.L = op1f_meter_popup;
    R1 = [P0];
    R2.H = 0x7fff;
    R2.L = 0xffff;
    CC = R1 == R2;
    IF !CC JUMP 1f;                     /* a count-in of ours: its number */
    P0.H = op1f_meter_popup_at;
    P0.L = op1f_meter_popup_at;
    P0 = [P0];
    R1 = [P0];                          /* the firmware's own load */
1:  RTS;
.size op1f_meter_popup_number, .-op1f_meter_popup_number

/* M4 (v7: the pitch of a click of the metronome's second sound, on the audio thread). That sound is a square wave
 * through a one-pole low-pass. When a click starts, the firmware works out two things from the metronome's level (R0.L):
 * the low-pass coefficient (R0.H, just before the place), and k = the level x 80 / 32768, rounded down. The code
 * behind stores R0.H as the coefficient and 100 - k as the square's half-period less one, in samples. The second
 * sound never reads the accent flag. In place of the two steps that put k in R1: R1 = k, exactly the firmware's value,
 * so the other beats are stock. On beat one (the flag's byte, which the metronome's work of a block wrote just
 * before, is not 0): the half-period becomes the whole number nearest two thirds of it, a fifth up, and the
 * coefficient half as large again, so the click keeps its level. op1f_meter_accent_at holds the byte's address. The flag
 * is beat one of this meter's bar (op1f_meter_accent) or the count-in's accented click, so 4/4 has it too.
 * Changes R1, R2, CC and, on beat one, R0.H, which the code behind stores; keeps R0.L and every other register, P0 on
 * the stack for the one load. h' = (2h + 1) / 3 by a multiply by 21846 and a shift: exact for any 2h + 1 below 2000. */
.global op1f_meter_click_pitch
.type op1f_meter_click_pitch, STT_FUNC
op1f_meter_click_pitch:
    R1 = R0.L (X);
    R2 = R1 << 2;
    R1 = R1 + R2;
    R1 >>>= 11;                         /* k = the level x 5 / 2048 (= x 80 / 32768), rounded down */
    [--SP] = P0;
    P0.H = op1f_meter_accent_at;
    P0.L = op1f_meter_accent_at;
    P0 = [P0];
    R2 = B[P0] (Z);
    P0 = [SP++];
    CC = R2 == 0;
    IF CC JUMP 1f;                      /* not beat one: the firmware's k, the stock pitch */
    R2 = 101 (X);
    R2 = R2 - R1;                       /* h = 101 - k, the half-period */
    R2 = R2 + R2;
    R2 += 1;
    R1 = 21846 (X);
    R2 *= R1;
    R2 >>= 16;                          /* h' = (2h + 1) / 3, rounded down: the whole number nearest 2h / 3 */
    R1 = 101 (X);
    R1 = R1 - R2;                       /* so that 100 - R1 = h' - 1 */
    R2 = R0 >>> 17;
    R0.H = R0.H + R2.L (S);             /* the coefficient times 3 / 2 */
1:  RTS;
.size op1f_meter_click_pitch, .-op1f_meter_click_pitch
