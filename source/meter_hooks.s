/* meter v10: the two hooks with a trampoline, at the first instruction of a function of the firmware. Ported from
 * hooligan333's meter 4 (github.com/hooligan333/open-field-meter, source/meter_hook.s and meter_countin.s, MIT; this
 * repository). Neither holds an instruction of the firmware.
 *
 * The pack's table (meter_table.s, made from profile.json) has the loader put a JUMP.a to each entry over the
 * function's first eight bytes, and copy those eight bytes (three whole instructions, none relative to its own place)
 * into the entry's room, with a JUMP.a back behind them. A call of the room is the firmware's function as it always
 * was, returning to the caller of the room.
 *
 * Each entry:
 *   1. keeps the caller's return address (RETS) in a word of the pack's own zeroed data, not on the stack, so that SP
 *      and every word at and above it are the caller's at the call into the room. One word is enough: each function
 *      has one caller, on one thread (the audio thread, once a block), and is never entered again before it has
 *      returned. Writing the word takes R3 and P1, which a function may change and which carry no argument (arguments
 *      come in R0 to R2 and on the stack): the function cannot depend on them at its first instruction;
 *   2. CALLs the room: the firmware's function, once, with every register it was given;
 *   3. pushes what the function left (but R0 for the beat function, whose answer goes on), calls the pack's own
 *      function with the twelve bytes of argument space every call must have, takes RETS back, pops, and returns to
 *      the caller with SP as at entry.
 *
 * The beat function (0x8f00ef54) answers the number of the quarter note the tape has just come into, or -1. Its one
 * caller, the metronome's work of a block, clicks for any answer but -1 and then takes the accent at our place M1.
 * op1f_meter_beat (meter.cpp) gets that answer in R0 and answers the caller's value in R0: the same number, but in an
 * x/8 meter on eighth notes a count of eighth notes, with one more click half a beat after each quarter.
 *
 * The count-in's step function (0x8f01fd00) takes the count-in's record in R0 and answers nothing the caller reads.
 * The record's address is kept beside RETS (R0 is the function's own at entry, so storing it changes nothing), and
 * op1f_meter_countin (meter.cpp) gets it in R0 behind the function's own run: it sets the count-in's length while
 * none runs and keeps the pack's own record, which the metronome reads in place of the firmware's (place C3). Every
 * register and the flags go back to the caller as the function left them, R0 too.
 *
 * The stack the hooks take at their deepest: 0 bytes at the call into the room (below which the function takes its
 * own), 40 or 44 at the call of ours (the pushed registers and the twelve bytes), all below the entry SP. */
.text
.align 2

.global op1f_meter_beat_entry
.type op1f_meter_beat_entry, STT_FUNC
op1f_meter_beat_entry:
    R3 = RETS;                          /* the caller's return address */
    P1.H = op1f_meter_beat_back;
    P1.L = op1f_meter_beat_back;
    [P1] = R3;                          /* kept in the pack's own word, not on the stack */
    CALL op1f_meter_beat_room;          /* the firmware's beat function, once, with SP and the caller's stack as they came */
    [--SP] = ASTAT;                     /* what the function left, besides R0, kept */
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = R3;
    [--SP] = P0;
    [--SP] = P1;
    [--SP] = P2;                        /* 28 bytes pushed */
    SP += -12;                          /* the argument space of the call */
    CALL op1f_meter_beat;               /* R0 = the function's answer in, the caller's value out */
    SP += 12;
    P1.H = op1f_meter_beat_back;
    P1.L = op1f_meter_beat_back;
    R1 = [P1];
    RETS = R1;                          /* the caller's return address again */
    P2 = [SP++];
    P1 = [SP++];
    P0 = [SP++];
    R3 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    ASTAT = [SP++];                     /* SP is the entry SP again */
    RTS;
.size op1f_meter_beat_entry, .-op1f_meter_beat_entry

.global op1f_meter_countin_entry
.type op1f_meter_countin_entry, STT_FUNC
op1f_meter_countin_entry:
    R3 = RETS;                          /* the caller's return address */
    P1.H = op1f_meter_countin_back;
    P1.L = op1f_meter_countin_back;
    [P1] = R3;                          /* kept in the pack's own word, not on the stack */
    [P1 + 4] = R0;                      /* and the record the function is given */
    CALL op1f_meter_countin_room;       /* the firmware's step function, once, with R0, SP and the caller's stack as they came */
    [--SP] = ASTAT;                     /* what the function left, kept */
    [--SP] = R0;
    [--SP] = R1;
    [--SP] = R2;
    [--SP] = R3;
    [--SP] = P0;
    [--SP] = P1;
    [--SP] = P2;                        /* 32 bytes pushed */
    SP += -12;                          /* the argument space of the call */
    P1.H = op1f_meter_countin_back;
    P1.L = op1f_meter_countin_back;
    R0 = [P1 + 4];                      /* the firmware's record */
    CALL op1f_meter_countin;
    SP += 12;
    P1.H = op1f_meter_countin_back;
    P1.L = op1f_meter_countin_back;
    R1 = [P1];
    RETS = R1;                          /* the caller's return address again */
    P2 = [SP++];
    P1 = [SP++];
    P0 = [SP++];
    R3 = [SP++];
    R2 = [SP++];
    R1 = [SP++];
    R0 = [SP++];
    ASTAT = [SP++];                     /* SP is the entry SP again */
    RTS;
.size op1f_meter_countin_entry, .-op1f_meter_countin_entry

/* Zeroed data, which the loader clears when it loads the pack. Each room: the eight bytes its trampoline copies and
 * the eight of the jump back, filled by the loader when it applies the table. Each back: the caller's return address
 * (and for the count-in, the record behind it). */
.section .bss
.balign 4
.global op1f_meter_beat_room
.type op1f_meter_beat_room, STT_OBJECT
op1f_meter_beat_room:
    .space 16
.size op1f_meter_beat_room, .-op1f_meter_beat_room
.global op1f_meter_countin_room
.type op1f_meter_countin_room, STT_OBJECT
op1f_meter_countin_room:
    .space 16
.size op1f_meter_countin_room, .-op1f_meter_countin_room
.type op1f_meter_beat_back, STT_OBJECT
op1f_meter_beat_back:
    .space 4
.size op1f_meter_beat_back, .-op1f_meter_beat_back
.type op1f_meter_countin_back, STT_OBJECT
op1f_meter_countin_back:
    .space 8
.size op1f_meter_countin_back, .-op1f_meter_countin_back
