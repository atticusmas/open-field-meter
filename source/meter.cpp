// meter: a time signature for each tape on the OP-1 Field (OS 1.7.3), a pack of level 7 with a table of changes.
//
// What the owner meets: shift and the help key open meter's page, in any mode. The blue knob steps through the 32
// meters of hooligan333's meter 4 (v13): 1/4 to 16/4, then 1/8 to 16/8; in an x/8 meter the tan knob sets the click:
// to the right on eighth notes (as it starts), to the left on quarter notes (v10); a press of the grey knob is 4/4
// again (v13, meter 4's third knob). Shift and the help key again, or the metronome key alone, close it. The meter
// and the click are kept with the tape, twice (v13): as meter 4 keeps it (the member `meter`) and as v12 did (the member
// `meter_sig`), so a tape of either reads here and each reads what this writes; a new tape is 4/4. The page is a picture of the
// pack's (meter-page.svg, made by scripts/meter_face.py): the time signature large, the click in the ochre box (where
// the BPM page shows what its tan knob sets), and the bar's beats as dots, which light on the metronome's own clicks
// while the tape plays. Its metronome is the BPM page's (v8): the orange knob sets the metronome's level and its press
// switches the metronome's sound, through the BPM page's own controller; the level line of the right edge, the two
// metronomes' arms and the click dot are drawn by the BPM page's own steps, on the BPM page's own state, so the two
// pages show the same at every moment. A mode key leaves the page for its mode's screen, as from the BPM page (v9).
// What the meter changes:
//   - the tape screen's grid: the bar lines fall on this meter's bars, and the ticks between them on its beats;
//   - the grid's step (previous and next bar, and the snap of a lift and a drop) is this meter's bar, divided by the
//     grid's level;
//   - the search for the next clip edge or bar line;
//   - the metronome accents the first click of this meter's bar while the tape runs. An x/8 meter clicks on eighth
//     notes (v10), so its accent falls on every bar, 7/8 too; on quarter notes an odd number of eighths, whose bar does
//     not end on a quarter note, is accented every other bar;
//   - the count-in is one bar of this meter (v10: in an odd x/8 meter too, as eighth notes), its accent on its last
//     click as the firmware has it, and the count-in's popup counts its clicks, 1 to the number in the bar (v10);
//   - the metronome's second sound accents too (v7): the firmware gives it the accent and never reads it, so its every
//     click sounded alike. Its beat one now sounds a fifth higher, at the same level; the other beats are stock. In
//     every meter, 4/4 too. The first sound keeps the firmware's accent, beat one louder.
// In 4/4 every other place answers exactly what the firmware does: a unit with the pack and every tape in 4/4 is the
// unit without it, but for that accent.
//
// How: ten places of the firmware (profile.json says what stands at each; the author's notes say why the
// registers our routines change are free). Five are calls of meter.s's small routines, three are loads of the address
// of a table or record of ours, two are hooks with a trampoline at a function's first instruction (meter_hooks.s, and
// op1f_meter_beat and op1f_meter_countin below, ported from hooligan333's meter 4, MIT). The routines and the tables
// read the words below, which only the frame function writes, one word at a time, from the rows meter_data.h holds for
// each meter (worked out by scripts/gen_meter.py, since the pack does no floating point). A word read between two
// writes of a change gives one odd tick or click at most.
#include "build_r6e_card.h"
#include "meter_data.h"

typedef unsigned int u32;
typedef unsigned char u8;

extern "C" const Op1fCard op1f_card_meter OP1F_NAMED("op1f_card_meter");

// Where the firmware keeps what our routines read or write (OS 1.7.3), each in a word of the pack's own so that the
// simulator's tests can point it at a word of their own (volatile: the compiler reads the word, it does not fold the
// address in): the metronome's accent flag (one byte, for op1f_meter_click_pitch), the metronome's phase
// (op1f_meter_accent puts it back after an eighth note), the beats left as the count-in's popup last saw them
// (op1f_meter_popup_number), and for the beat hook the tape's position (frames << 6), a beat's length (frames << 14)
// and the count of audio blocks (16 bits).
extern "C" {
volatile u32 op1f_meter_accent_at OP1F_NAMED("op1f_meter_accent_at") = 0x848c71fdu;
volatile u32 op1f_meter_phase_at OP1F_NAMED("op1f_meter_phase_at") = 0x84be197cu;
volatile u32 op1f_meter_popup_at OP1F_NAMED("op1f_meter_popup_at") = 0x848d712cu;
volatile u32 op1f_meter_fw_at[3] OP1F_NAMED("op1f_meter_fw_at") = { 0x11905a18u, 0x84be1978u, 0x84ad0708u };
}

// The words the routines and the firmware read. Initialised data, so they are 4/4 from the first instruction on, before
// any frame (but for the two tables, below). The two tables are reached through the loads the loader writes at G2 and S2, so they lie in the pack's
// body (not its zeroed data), where a load entry's target must be.
// The count-in's record as the metronome reads it (place C3 points its load here): +0 running, +0xc the beats left,
// whose lowest two bits 0 make the accent, +0x10 a click in this block. A copy of the firmware's record, or ours.
struct MeterCountIn { u8 running, done, pad0, pad1; u32 position; int frames; int beats; u8 changed, pad2, pad3, pad4; };
enum : u32 { POPUP_FIRMWARE = 0x7fffffffu };               // op1f_meter_popup: the firmware's own number
extern "C" {
// +16 eighth-note clicks, +20 the count-in in eighth notes, +24 and +28 the beat hook's eighth note for the accent
// routine (meter.s says each word's use).
volatile u32 op1f_meter_words[8] OP1F_NAMED("op1f_meter_words") = {0x43700000u, 4u, 4u, 0u, 0u, 0u, 0u, 0u};
volatile MeterCountIn op1f_meter_countin_record OP1F_NAMED("op1f_meter_countin_record") = { 0, 0, 0, 0, 0u, 0, -1, 0, 0, 0, 0 };
volatile u32 op1f_meter_popup OP1F_NAMED("op1f_meter_popup") = POPUP_FIRMWARE;
// The two tables start as "bars only" (1.0 at every level), not 4/4's 1, 2, 4, 8: four floats side by side that equal
// the firmware's own bytes would make tools/publish_check.py --strict refuse the file (rule `bytes`). They stand only
// until the first frame, whose apply() writes the meter's; never 0, since the firmware divides by them. On a unit
// whose base does not serve this pack's card (more cards than it serves) no frame comes and they stand for good:
// the grid is then bars only at every setting, in 4/4 too.
volatile u32 op1f_meter_grid[4] OP1F_NAMED("op1f_meter_grid") = {0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u};
volatile u32 op1f_meter_step[4] OP1F_NAMED("op1f_meter_step") = {0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u};
// Offered to any pack: the meter now, its numerator times 256 plus its denominator (4/4: 1028).
volatile u32 op1f_meter_signature OP1F_NAMED("op1f_meter_signature") = (4u << 8) | 4u;
}

enum { FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, KEY_HELP = 0, KEY_METRONOME = 1, KEY_SYNTH = 2, KEY_MIXER = 5, KEY_T1 = 6, KEY_T4 = 9, KNOBS = 4, PRESS0 = 61, CLICK0 = 54,
       TAN = 1, GREY = 2, ORANGE = 3 };

// ---------------------------------------------------------------- the BPM page's own steps (OS 1.7.3)

// What the BPM page (the firmware's tempo screen) does with its metronome, which meter's page does through the same
// functions, on the same data (the author's notes on "The BPM page's metronome" say how each was
// found). The page's parts are copies of the BPM page's own, unmoved, so the places the arms turn about are the ones
// the BPM page works out from them (in 1024ths of a pixel).
struct MtMatrix { int m[9]; };                             // a part's matrix, as op1f_move takes it
static struct {
    u32 (*phase)();                                        // where the metronome is in its beat, 0 to 1 (a float)
    u32 (*fadd)(u32, u32);                                 // the boot ROM's float steps, as the BPM page calls them
    u32 (*fsub)(u32, u32);
    u32 (*fmul)(u32, u32);
    u32 (*fdiv)(u32, u32);
    u32 (*fsin)(u32);
    int (*fint)(u32);                                      // to a whole number, towards 0
    void (*slew_set)(void*, int);                          // the arm's angle: its target
    void (*slew_step)(void*, int);                         // towards the target, at most rate x ms / 1024
    int (*slew_now)(void*);
    void (*slew_init)(void*, int);                         // no target yet, both rates
    int (*guard_take)(void*);                              // the guard of a static made at its first use
    void (*guard_done)(void*);
    MtMatrix (*turn)(int x, int y, int angle);             // the matrix that turns about (x, y) by angle (1024ths)
    void* (*controller)();                                 // the BPM page's controller
    void (*knob)(void* controller, int knob, int turn);    // its knobs: 3 the orange one, the metronome's level
    int (*key)(void* controller, const u32* record);       // its keys: 57 the orange knob's press, the sound
    volatile u8* flag;                                     // the BPM page's arm: which way it swings
    volatile u32* last;                                    // where in its beat it was drawn last (a float)
    void* slew;                                            // its angle, a slewed value of the firmware's
    volatile u8* guard;                                    // the guard of that value
    volatile u32* tape;                                    // the tape's mode word (1 recording, 2 playing)
    volatile u32* sound;                                   // the metronome's sound, 0 or 1
    volatile short* level;                                 // the metronome's level, 0 to 32768
} fw = {
    (u32 (*)())0x8f00f304u,
    (u32 (*)(u32, u32))0x040218e2u, (u32 (*)(u32, u32))0x040218e0u, (u32 (*)(u32, u32))0x04021ac0u,
    (u32 (*)(u32, u32))0x040219e4u, (u32 (*)(u32))0x0401cfb8u, (int (*)(u32))0x04020fd8u,
    (void (*)(void*, int))0x8fc29068u, (void (*)(void*, int))0x8fc290f6u, (int (*)(void*))0x8fc290bcu,
    (void (*)(void*, int))0x8fc29086u, (int (*)(void*))0x8fcc6cfeu, (void (*)(void*))0x8fcc6cf6u,
    (MtMatrix (*)(int, int, int))0x8fc2faccu,
    (void* (*)())0x8c0c52a8u, (void (*)(void*, int, int))0x8c0c5444u, (int (*)(void*, const u32*))0x8c0c4ef4u,
    (volatile u8*)0x84c977fcu, (volatile u32*)0x84c97800u, (void*)0x84c97804u, (volatile u8*)0x84c97750u,
    (volatile u32*)0x11905a04u, (volatile u32*)0x848c7200u, (volatile short*)0x84be196eu,
};

enum : u32 {                                               // the BPM page's float constants, as it loads them
    F_HALF = 0x3f000000u, F_ONE = 0x3f800000u, F_PI = 0x40490fd0u, F_TWO = 0x40000000u, F_HALF_PI = 0x3fc90fd0u,
    F_ONE_HALF = 0x3fc00000u, F_THREE_QUARTERS = 0x3f400000u, F_1024 = 0x44800000u, F_NAN = 0x7f800001u,
};
enum {
    ARM_RATE = 0x5000,                                     // the arm's slew, both ways (20 1024ths of a radian a ms)
    PEND_X = 0x75cff, PEND_Y = 0x4600,                     // the small metronome's arm turns about its foot
    PEND2_X = 0x39000, PEND2_Y = 0x1ea00,                  // the big one's
    LEVEL_Y = 0x36600,                                     // the level line's foot, which stays as it is scaled
    ORANGE_CLICK = 57,                                     // the firmware's key for the orange knob's press
    TURNS = 8,                                             // orange turns held between two frames
};
static const char LOG_FILE[] = "../src/main/meter.cpp";
static const char KEPT[] = "meter_sig";
static const char KEPT_V4[] = "meter";                     // v13: hooligan333's meter 4's member, read first
enum { KEPT_VERSION = 1, KEPT_ROOM = 64, LOG_LINES = 24 };

// ---------------------------------------------------------------- the words, from a row

static u32 applied = (u32)FOUR_FOUR, applied_quarters = 0;

// An x/8 meter clicks on eighth notes unless `quarters` (the tan knob to the left, or a tape that keeps it): then its
// clicks, accent and count-in are v9's, but for an odd number of eighths, whose count-in is a bar of eighth notes.
static u32 on_eighths(u32 index, u32 quarters) { return METER_ROWS[index].den == 8u && !quarters; }

static void apply(u32 index, u32 quarters) {
    if (index >= (u32)METERS) index = (u32)FOUR_FOUR;
    const MeterRow& row = METER_ROWS[index];
    const u32 eighths = on_eighths(index, quarters);
    for (u32 k = 0; k < 4u; ++k) {
        op1f_meter_grid[k] = row.gs[2u * k];                // the row holds grid and step interleaved (meter_data.h)
        op1f_meter_step[k] = row.gs[2u * k + 1u];
    }
    op1f_meter_words[0] = row.bar_bits;
    op1f_meter_words[4] = 0u;                              // quarter notes first, so the hook never answers eighths with
    op1f_meter_words[1] = eighths ? row.eighths : row.accent;   // a quarter's modulus for more than a click
    op1f_meter_words[2] = eighths ? row.eighths : row.countin;
    op1f_meter_words[5] = eighths ? 1u : row.countin_halves;
    op1f_meter_words[4] = eighths;
    op1f_meter_signature = (row.num << 8) | row.den;
    applied = index;
    applied_quarters = quarters;
}

static u32 find(u32 num, u32 den) {
    for (u32 i = 0; i < (u32)METERS; ++i) if (METER_ROWS[i].num == num && METER_ROWS[i].den == den) return i;
    return (u32)METERS;
}

// ---------------------------------------------------------------- the two hooks (v10), on the audio thread
//
// Ported from hooligan333's meter 4 (meter_map and meter_countin of its meter.cpp, MIT; this repository). Each
// is called by its entry in meter_hooks.s behind the firmware's own function, once a block while it runs; each reads
// the words above (written by the frame function) and the firmware's words named at the top, calls nothing, divides
// nothing, and writes only the pack's own words, but the count-in's length while no count-in runs.

// The eighth notes' own words (the audio thread's alone): the last block seen, the quarter's eighth note due (frames
// from the tape's start), whether it was clicked (or is past), and its number (eighth notes from the tape's start).
static struct { u32 block, seen, due, done, num; } eighth;

// The beat hook: b is the beat function's answer, the number of the quarter note the tape has just come into (1 the
// first, from the tape's start), or -1 when none. Its answer goes to the caller, which clicks for any but -1 and takes
// the accent at M1 (op1f_meter_accent: the number modulo the bar's clicks). On quarter notes: b itself. On eighth notes:
// the quarter's eighth note (2b - 1), and half a beat later the eighth note between it and the next (2b). That one is
// due at (b - 1) beats and a half from the tape's start, worked out from the firmware's beat length (frames << 14) in
// two 16-bit halves, with no number over 32 bits; it is clicked in the first block whose tape position has reached it,
// so both clicks stand on the tape's own positions, as the firmware's quarter notes do. When the calls did not follow
// one another block by block (the tape stood, or a count-in ran), nothing is clicked until the firmware's next
// quarter note. For the eighth note between two quarters the firmware's phase is kept in +28 and marked in +24: the
// caller sets the phase to 0 at every click, and M1 puts it back, so the BPM page's arms swing once a quarter note.
extern "C" int op1f_meter_beat(int b) OP1F_NAMED("op1f_meter_beat");
extern "C" int op1f_meter_beat(int b) {
    if (!op1f_meter_words[4]) return b;                    // quarter notes: the firmware's answer, as it came
    const u32 block = *(const volatile unsigned short*)op1f_meter_fw_at[2];
    const u32 gap = ((block - eighth.block) & 0xffffu) != 1u || !eighth.seen;
    eighth.block = block;
    eighth.seen = 1;
    const u32 pos = *(const volatile u32*)op1f_meter_fw_at[0] >> 6;          // frames
    if (b >= 1) {                                          // a quarter note begins: its eighth note
        const u32 beat = *(const volatile u32*)op1f_meter_fw_at[1];          // frames << 14
        const u32 n = (u32)b - 1u;                         // quarters before it (far under 2^16 on any tape)
        const u32 began = ((n * (beat >> 16)) << 2) + ((n * (beat & 0xffffu)) >> 14);
        eighth.due = began + (beat >> 15);
        eighth.done = pos >= eighth.due;                   // come in past its middle: that eighth note is gone
        eighth.num = (u32)b << 1;
        return (int)(eighth.num - 1u);
    }
    if (b != -1 || gap) { eighth.done = 1; return b; }     // (0 or below: the firmware's own, with nothing after it)
    if (eighth.done || pos < eighth.due) return -1;
    eighth.done = 1;                                       // the eighth note between two quarters
    op1f_meter_words[7] = *(const volatile u32*)op1f_meter_phase_at;
    op1f_meter_words[6] = 1u;
    return (int)eighth.num;
}

// The count-in hook, behind the firmware's step function with its record (MeterCountIn's form). What the firmware does
// (the author's notes on "The count-in"): while no count-in runs it sets the length (+8, frames) to four
// beats, the beats left (+0xc) to -1 and the click mark (+0x10) to 0; while one runs it takes the block's frames off,
// sets the beats left to the frames left / a beat (3, 2, 1, 0) and the mark when that changed; at 0 the take starts.
// The metronome clicks on the mark, accented when the beats left are a multiple of four: the last click. The popup
// prints 4 less the beats left: 1, 2, 3, 4.
// Ours, for a count-in of `clicks` clicks each `unit` frames long (a beat, or half a beat for eighth notes):
//   - while none runs, the length is set to clicks x unit, so that the firmware counts that long;
//   - while one runs, our own clicks left are the frames left / unit, and the record the metronome reads gets: running,
//     the mark for OUR clicks, and "beats left" 0 at the last click and 1 before it, so the accent stays where the
//     firmware has it, on the last; the popup's number gets the clicks left + 4 - the clicks.
// At four quarter-note clicks (4/4) the record the metronome reads is a copy of the firmware's and nothing is
// written. A count-in that runs when the meter changes goes on as it began.
static struct { int left; u32 clicks, halves, ours; } countin = { -1, 4u, 0u, 0u };

extern "C" void op1f_meter_countin(volatile MeterCountIn* rec) OP1F_NAMED("op1f_meter_countin");
extern "C" void op1f_meter_countin(volatile MeterCountIn* rec) {
    volatile MeterCountIn* mine = &op1f_meter_countin_record;
    const u32 running = rec->running;
    u32 clicks = op1f_meter_words[2], halves = op1f_meter_words[5];
    if (clicks < 1u || clicks > 16u) { clicks = 4u; halves = 0u; }
    if (running) { clicks = countin.clicks; halves = countin.halves; }
    const u32 beat = *(const volatile u32*)op1f_meter_fw_at[1] >> 14;         // a beat in frames, as the firmware takes it
    const u32 unit = halves ? beat >> 1 : beat;
    if ((clicks == 4u && !halves) || unit < 64u || unit > 0x40000u || (running && !countin.ours)) {
        if (!running) { countin.ours = 0; countin.clicks = 4u; countin.halves = 0u; }   // the firmware's own: a copy
        mine->beats = rec->beats;
        mine->changed = rec->changed;
        mine->running = (u8)running;
        countin.left = rec->beats;
        op1f_meter_popup = POPUP_FIRMWARE;
        return;
    }
    if (!running) {                                        // the next count-in, ours
        rec->frames = (int)(clicks * unit);
        countin.clicks = clicks;
        countin.halves = halves;
        countin.ours = 1;
        countin.left = -1;
        mine->changed = 0;
        mine->beats = -1;
        mine->running = 0;
        op1f_meter_popup = POPUP_FIRMWARE;
        return;
    }
    const int frames = rec->frames;
    // rest / unit, at most 31, without a division and without a loop: five compare-and-subtract steps, written out (a
    // function the firmware calls on its audio thread sets up no hardware loop of its own). The empty asm keeps the
    // compiler from working all five comparands out at once.
    u32 rest = frames > 0 ? (u32)frames : 0u, left = 0, d = unit << 4;
#define MT_STEP(bit) if (rest >= d) { rest -= d; left |= (bit); } d >>= 1; __asm__("" : "+r"(d))
    MT_STEP(16u); MT_STEP(8u); MT_STEP(4u); MT_STEP(2u); MT_STEP(1u);
#undef MT_STEP
    const u32 changed = (int)left != countin.left && frames > 0;    // as the firmware: no click in the block it ends in
    countin.left = (int)left;
    mine->beats = left == 0u ? 0 : 1;
    mine->changed = (u8)changed;
    mine->running = 1;
    op1f_meter_popup = left + 4u - countin.clicks;
}

// ---------------------------------------------------------------- text, without a library

static u32 put_text(char* out, u32 at, const char* text) {
    while (*text) out[at++] = *text++;
    return at;
}

static u32 put_number(char* out, u32 at, u32 n) {         // 0 to 99999, by subtraction (no division)
    static const u32 TEN[] = { 10000u, 1000u, 100u, 10u, 1u };
    if (n > 99999u) n = 99999u;
    int started = 0;
    for (u32 i = 0; i < 5u; ++i) {
        char c = '0';
        while (n >= TEN[i]) { n -= TEN[i]; ++c; }
        if (c != '0' || started || i == 4u) { out[at++] = c; started = 1; }
    }
    return at;
}

static void meter_text(char* out, u32 index, u32 quarters) {   // "7/8 on eighth notes", "3/4"
    const MeterRow& row = METER_ROWS[index < (u32)METERS ? index : (u32)FOUR_FOUR];
    u32 at = put_number(out, 0, row.num);
    out[at++] = '/';
    at = put_number(out, at, row.den);
    if (row.den == 8u) at = put_text(out, at, quarters ? " on quarter notes" : " on eighth notes");
    out[at] = 0;
}

// ---------------------------------------------------------------- the value kept with the tape

static volatile u32 told;                                  // written by meter_changed (display thread), taken by the frame
static volatile u32 last_load;

static struct {
    u32 tape;                                              // a tape was told, and the base keeps the value with it
    u32 held, held_index, held_quarters;                   // what the base holds for the tape, as last read or set
    u32 load_waits;                                        // a load told and not taken yet (the base said not now)
    u32 lines;
    char text[KEPT_ROOM];
} keeps;

static u32 chosen = (u32)FOUR_FOUR;                       // the meter as the owner set it, or the tape held it
static u32 quarters;                                       // 1: an x/8 meter clicks on quarter notes (the tan knob's left)

extern "C" void meter_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("meter_changed");
extern "C" void meter_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0 || how > 31u) return;
    told |= 1u << how;
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_MADE) last_load = how;
}

static const char* skip(const char* p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    return p;
}

// The meter out of the member's text, {"click":8,"den":8,"num":7,"version":1} in any order, or meter 4's
// {"bottom":8,"click":8,"top":7,"version":1} (v13; the same members by other names, the same click): its row, or METERS when the
// text is not a meter this pack offers (another version, a meter it does not know, a click other than 4 or 8: the tape
// then plays in 4/4, and the value is written again only when the owner picks a meter). `click` (v10) is kept for an
// x/8 meter: 4 for quarter notes, 8 for eighth notes; without it (a tape of v9's, or an x/4 meter) eighth notes. Older
// versions of the pack read past the member.
static u32 read_kept(const char* t, u32* on_quarters) {
    int got[4] = {-1, -1, KEPT_VERSION, 8};                // num, den, version, click
    const char* p = skip(t);
    if (*p != '{') return (u32)METERS;
    p = skip(p + 1);
    for (;;) {
        if (*p != '"') return (u32)METERS;
        const char* name = ++p;
        while (*p && *p != '"') ++p;
        if (*p != '"') return (u32)METERS;
        u32 n = (u32)(p - name);
        p = skip(p + 1);
        if (*p != ':') return (u32)METERS;
        p = skip(p + 1);
        if (*p < '0' || *p > '9') return (u32)METERS;
        int v = 0;
        while (*p >= '0' && *p <= '9') {
            if (v > 1000) return (u32)METERS;
            v = v * 10 + (*p - '0');
            ++p;
        }
        int k = n == 3 && name[0] == 'n' && name[1] == 'u' && name[2] == 'm' ? 0
              : n == 3 && name[0] == 't' && name[1] == 'o' && name[2] == 'p' ? 0                     // v13: meter 4's
              : n == 3 && name[0] == 'd' && name[1] == 'e' && name[2] == 'n' ? 1
              : n == 6 && name[0] == 'b' && name[1] == 'o' && name[2] == 't' && name[3] == 't' && name[4] == 'o' && name[5] == 'm' ? 1
              : n == 7 && name[0] == 'v' && name[1] == 'e' && name[2] == 'r' && name[3] == 's' && name[4] == 'i' && name[5] == 'o' && name[6] == 'n' ? 2
              : n == 5 && name[0] == 'c' && name[1] == 'l' && name[2] == 'i' && name[3] == 'c' && name[4] == 'k' ? 3
              : -1;
        if (k >= 0) got[k] = v;
        p = skip(p);
        if (*p == ',') { p = skip(p + 1); continue; }
        if (*p != '}') return (u32)METERS;
        break;
    }
    if (got[2] != KEPT_VERSION || got[0] < 0 || got[1] < 0 || (got[3] != 4 && got[3] != 8)) return (u32)METERS;
    const u32 index = find((u32)got[0], (u32)got[1]);
    *on_quarters = index < (u32)METERS && METER_ROWS[index].den == 8u && got[3] == 4 ? 1u : 0u;
    return index;
}

// The click as kept: whether an x/8 meter is on quarter notes (always 0 for x/4, which has no choice).
static u32 kept_quarters(u32 index, u32 q) { return METER_ROWS[index].den == 8u ? q : 0u; }

static void text_kept(u32 index, u32 q, u32 v4 = 0) {      // its members in the order of their names, as the base hands them back
    const MeterRow& row = METER_ROWS[index];               // v4: meter 4's form, {"bottom":..,"click":..,"top":..,"version":1}
    char* t = keeps.text;
    u32 at = put_text(t, 0, "{");
    if (v4) { at = put_text(t, at, "\"bottom\":"); at = put_number(t, at, row.den); at = put_text(t, at, ","); }
    if (row.den == 8u) at = put_text(t, at, kept_quarters(index, q) ? "\"click\":4," : "\"click\":8,");
    if (!v4) { at = put_text(t, at, "\"den\":"); at = put_number(t, at, row.den); at = put_text(t, at, ","); }
    at = put_text(t, at, v4 ? "\"top\":" : "\"num\":");
    at = put_number(t, at, row.num);
    at = put_text(t, at, ",\"version\":");
    at = put_number(t, at, KEPT_VERSION);
    t[at++] = '}';
    t[at] = 0;
}

static void say(const char* what, u32 index, u32 q) {
    if (keeps.lines >= (u32)LOG_LINES) return;
    ++keeps.lines;
    char text[32];
    meter_text(text, index, q);
    op1f_log(3, LOG_FILE, 1, "meter: %s %s", what, text);
}

static void tape_loaded(int made) {
    // v13: meter 4's member first (a tape of meter 4's, or one this version wrote, which holds both alike), else v12's
    u32 q = 0, index = (u32)METERS;
    int got = op1f_value_get(&op1f_card_meter, OP1F_KEEP_TAPE, 0, KEPT_V4, keeps.text, sizeof keeps.text);
    if (got == OP1F_NOT_NOW) return;                       // asked again at the next frame, nothing said
    if (got >= 0) index = read_kept(keeps.text, &q);
    if (index >= (u32)METERS) {
        got = op1f_value_get(&op1f_card_meter, OP1F_KEEP_TAPE, 0, KEPT, keeps.text, sizeof keeps.text);
        if (got == OP1F_NOT_NOW) return;
        if (got >= 0) index = read_kept(keeps.text, &q);
    }
    keeps.load_waits = 0;
    if (got < 0 && got != OP1F_NO_FILE && got != OP1F_TOO_LARGE) {
        keeps.tape = 0;
        keeps.held = 0;
        if (keeps.lines < (u32)LOG_LINES) {
            ++keeps.lines;
            op1f_log(2, LOG_FILE, 2, "meter: the base does not keep the meter with the tape (answer %d): it stays as set until the next start", got);
        }
        return;
    }
    keeps.tape = 1;
    if (index < (u32)METERS) {
        chosen = index;
        quarters = q;
        keeps.held = 1;
        keeps.held_index = index;
        keeps.held_quarters = q;
        say("the tape's meter is", index, q);
    } else {
        chosen = (u32)FOUR_FOUR;                           // a new tape, or one from before: 4/4, written only once the owner picks
        quarters = 0;
        keeps.held = 1;
        keeps.held_index = (u32)FOUR_FOUR;
        keeps.held_quarters = 0;
        say(made ? "a new tape: its meter is" : "the tape holds no meter of this pack's: its meter is", (u32)FOUR_FOUR, 0);
    }
}

static void tape_keep() {
    if (!keeps.tape || keeps.load_waits) return;
    const u32 q = kept_quarters(chosen, quarters);
    if (keeps.held && keeps.held_index == chosen && keeps.held_quarters == q) return;
    text_kept(chosen, q, 1);                               // v13: meter 4's member first, then v12's
    int answer = op1f_value_set(&op1f_card_meter, OP1F_KEEP_TAPE, 0, KEPT_V4, keeps.text);
    if (answer == OP1F_NOT_NOW) return;                    // set at the next frame, nothing said
    if (answer == 0) {
        text_kept(chosen, q);
        answer = op1f_value_set(&op1f_card_meter, OP1F_KEEP_TAPE, 0, KEPT, keeps.text);
        if (answer == OP1F_NOT_NOW) return;                // both set again at the next frame
    }
    if (answer != 0) {
        keeps.tape = 0;
        keeps.held = 0;
        if (keeps.lines < (u32)LOG_LINES) {
            ++keeps.lines;
            op1f_log(2, LOG_FILE, 3, "meter: the meter could not be kept with the tape (answer %d)", answer);
        }
        return;
    }
    keeps.held = 1;
    keeps.held_index = chosen;
    keeps.held_quarters = q;
    say("kept with the tape:", chosen, q);
}

// ---------------------------------------------------------------- the keys and the knob, on the thread that handles keys

static volatile int turned;                                // the blue knob's steps, 1024 a step, summed
static volatile int tan_turned;                            // the tan knob's, the same way (v10: the click of x/8)
static volatile int orange[TURNS];                         // the orange knob's turns, each as the firmware handed it
static volatile u32 orange_in, orange_out;                 // written by the input function and the frame function
static volatile u32 orange_clicks;                         // the orange knob's presses
static volatile u32 grey_clicks;                           // v13: the grey knob's presses: 4/4 again (meter 4's third knob)
static u32 st_clicks;                                      // those handed on (the frame function's)
static void* page_doc;                                     // the page's picture, made once at its first opening (v12)
static volatile u32 page_made, page_wanted;                // v12: made; asked for by a key, to show once made
static volatile u32 keys;

extern "C" int meter_input(const Op1fInput* e) OP1F_NAMED("meter_input");
extern "C" int meter_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    if (e->what == (u32)OP1F_DOWN_SHIFT && e->key == (u32)KEY_HELP) {          // shift + help: the way in and out, in any mode
        keys = keys + 1u;
        if (e->mine) op1f_page_close(&op1f_card_meter);
        else if (page_made) op1f_page_show(&op1f_card_meter, page_doc, 0);    // its own picture
        else page_wanted = 1;                                                  // v12: the frame makes it, then shows it
        return 1;
    }
    if (e->what == (u32)OP1F_UP) return 1;                                     // the up of a key whose down this pack took
    if (!e->mine) return 0;
    if (e->what == (u32)OP1F_DOWN && e->key >= (u32)KEY_SYNTH && e->key <= (u32)KEY_MIXER) {   // a mode key: its mode's
        op1f_page_close(&op1f_card_meter);                                     // screen, as from the BPM page (v9). The key of
        return e->key - (u32)KEY_SYNTH == e->mode ? 1 : 0;                     // the mode the unit is in is taken: its screen
    }                                                                          // comes back; another goes on to change the mode
    if (e->what == (u32)OP1F_DOWN && e->key >= (u32)KEY_T1 && e->key <= (u32)KEY_T4) {   // v11: a key under the screen,
        op1f_page_close(&op1f_card_meter);                                     // as from the BPM page: the page closes and
        return 0;                                                              // the key goes on (its page of the mode shows)
    }
    if (e->what == (u32)OP1F_DOWN && e->key == (u32)KEY_METRONOME) {           // the metronome key alone: the tempo screen
        op1f_page_close(&op1f_card_meter);
        return 0;
    }
    if (e->what == (u32)OP1F_TURN) {
        if (e->key >= (u32)KNOBS) return 0;
        if (e->key == 0u) turned = turned + e->turn;
        if (e->key == (u32)TAN) tan_turned = tan_turned + e->turn;
        if (e->key == (u32)ORANGE) {                                           // the metronome's level, as on the BPM page:
            u32 at = orange_in;                                                // each turn handed on as it came, at the frame
            if (at - orange_out < (u32)TURNS) { orange[at & (u32)(TURNS - 1)] = e->turn; orange_in = at + 1u; }
        }
        return 1;                                                              // the other knobs too: nothing moves unseen
    }
    if (e->key == (u32)(CLICK0 + GREY) && e->what == (u32)OP1F_DOWN) {         // v13: the grey knob's press, 4/4
        grey_clicks = grey_clicks + 1u;
        return 1;
    }
    if (e->key == (u32)(CLICK0 + ORANGE) && e->what == (u32)OP1F_DOWN) {       // the orange knob's press: the sound, as on
        orange_clicks = orange_clicks + 1u;                                    // the BPM page, at the frame
        return 1;
    }
    if (e->key >= (u32)PRESS0 && e->key < (u32)(PRESS0 + KNOBS)) return 1;
    if (e->key >= (u32)CLICK0 && e->key < (u32)(CLICK0 + KNOBS)) return 1;
    return 0;
}

// ---------------------------------------------------------------- the page: a picture of its own (meter-page.svg)

// The page is a picture of this pack's (scripts/meter_face.py), put together on the unit from its own BPM page
// (tempo.svg: the panels, the link, both metronomes, the ochre box, the level line, the placeholders of its values)
// and its own font (op_font_34.svg: the big figures, the words), with our groups and dots between. Its parts are shown,
// hidden and moved here; its values are set in the firmware's own letters, in the BPM page's own placeholders.
#include "meter_face.h"
static struct {
    void* num[17];                                         // the numerators' figures, by numerator (1 .. 16)
    void* den4; void* den8;
    void* beats[MT_LAYOUTS];                               // each set of dots (v13: meters that draw alike share one)
    void* lit[MT_LAYOUTS][MT_DOTS_MOST];                   // each set's lit dot for each of its beats
    void* unit[MT_CLICKS];                                 // the click, in the ochre box: quarter notes, eighth notes
    void* flash;
    void* sig;                                             // the figures together, moved to stand in the panel's middle
    void* level;                                           // the BPM page's level line, scaled by the metronome's level
    void* pend; void* pend2;                               // the two metronomes' arms
    void* click;                                           // the click dot: the metronome's first sound
    u32 meter_was;                                         // the meter of the table's values, or none
    u32 unit_was;                                          // the click word shown, or none
    u32 made, shown_meter, lit_was, flash_until;
    int flash_on;
    u32 step_was;                                          // the step of the bar last lit (eighths for x/8), or none
    int level_was;                                         // the level line's scale last set, or -1
    u32 ms_was;                                            // the last frame's time, for the arm's step
} pg;

static struct {                                            // the tape's beats, followed at every frame, shown or not
    u32 seen, ms;                                          // the last beat's number and when it came (ms)
    u32 gap;                                               // ms between the last two beats in a row (kept across stops; 0 until seen)
} beat;

static void show(void* part, int on) { if (part) op1f_show(part, on); }

static void* node_n(const char* pre, u32 a, const char* sep = 0, u32 b = 0) {   // "pre<a>" or "pre<a><sep><b>"
    char n[24];
    u32 at = put_text(n, 0, pre);
    at = put_number(n, at, a);
    if (sep) { at = put_text(n, at, sep); at = put_number(n, at, b); }
    n[at] = 0;
    return op1f_node(page_doc, n);
}

// A value centred on its placeholder, a copy of the BPM page's own for its value there: the firmware makes its label
// at that placeholder's middle and top, at its height (level 4).
static void centred(const char* part, const char* text, int width) { op1f_text_set(page_doc, part, text, width, OP1F_CENTRE); }

static void make_page() {                                 // tried once; page_made only once the page is whole
    pg.made = 1;
    page_doc = op1f_picture(&op1f_card_meter, "meter-page.svg");
    if (page_doc == 0) {
        op1f_log(2, LOG_FILE, 6, "meter: its page's picture could not be made: no page is shown");
        return;
    }
    for (u32 i = 0; i < (u32)METERS; ++i) {               // a figure for each numerator the list has
        u32 n = METER_ROWS[i].num;
        if (n <= 16u && pg.num[n] == 0) { pg.num[n] = node_n("mt_n", n); show(pg.num[n], 0); }
    }
    pg.den4 = op1f_node(page_doc, "mt_d4"); pg.den8 = op1f_node(page_doc, "mt_d8");
    for (u32 i = 0; i < (u32)MT_LAYOUTS; ++i) {
        pg.beats[i] = node_n("mt_b", i);
        show(pg.beats[i], 0);
        for (u32 k = 0; k < (u32)MT_DOTS_MOST; ++k) {
            pg.lit[i][k] = k < MT_LAYOUT_DOTS[i] ? node_n("mt_l", i, "_", k) : 0;
            show(pg.lit[i][k], 0);
        }
    }
    for (u32 k = 0; k < (u32)MT_CLICKS; ++k) { pg.unit[k] = node_n("mt_c", k); show(pg.unit[k], 0); }
    pg.flash = op1f_node(page_doc, "mt_flash");
    show(pg.flash, 0);
    pg.sig = op1f_node(page_doc, "mt_sig");
    pg.level = op1f_node(page_doc, "mt_level");
    pg.pend = op1f_node(page_doc, "mt_pend");
    pg.pend2 = op1f_node(page_doc, "mt_pend2");
    pg.click = op1f_node(page_doc, "mt_click");
    centred("mt_bar", "-.-", 150);                         // the values' labels made now, before the page first shows
    centred("mt_tn1", "4", 76);
    centred("mt_tn2", "4", 76);
    pg.meter_was = 0xffffffffu;
    pg.unit_was = 0xffffffffu;
    pg.shown_meter = 0xffffffffu;
    pg.lit_was = 0xffffffffu;
    pg.step_was = 0xffffffffu;
    pg.level_was = -1;
    __asm__ __volatile__("" ::: "memory");                 // page_doc and the parts stored before page_made says so
    page_made = 1;
}

// n / d and n mod d for n below d x 2^21, by restoring subtraction (no division).
static u32 divmod(u32 n, u32 d, u32* rest) {
    u32 q = 0;
    for (int k = 20; k >= 0; --k) {
        u32 t = d << k;
        if (t <= n) { n -= t; q |= 1u << k; }
    }
    *rest = n;
    return q;
}

// A float's bits as a whole number that orders as the float does (the BPM page's own comparisons).
static int ordered(u32 f) { int v = (int)(f & 0x7fffffffu); return f >> 31 ? -v : v; }

// The level line, as the BPM page scales its own: by the level (a 32768th) in 1024ths, about its foot. The BPM page
// multiplies a move to the foot, the scale and a move back in 1024ths, each product rounded down: the foot's place
// less the foot's place times the scale, rounded down.
static void level_line() {
    int w = *fw.level;
    int l = w >= 0 ? w >> 5 : -((-w) >> 5);                // (w / 32768.0) x 1024.0, towards 0, as the BPM page has it
    if (l == pg.level_was || pg.level == 0) return;
    pg.level_was = l;
    const int m[9] = { 1024, 0, 0, 0, l, 0, 0, LEVEL_Y + ((-LEVEL_Y * l) >> 10), 1024 };
    op1f_move(pg.level, m);
}

// The arms, as the BPM page swings its own, on its own state: from where the metronome is in its beat, x = that and a
// half, less whole ones down to 1 at most; while the tape records or plays, x falling back means a new swing, which
// turns the way. The angle is (1 - cos(x pi / 2)) x 1.5 - 0.75 radians one way, cos(x pi / 2) x 1.5 - 0.75 the other,
// slewed at 20 1024ths of a radian a ms at most, and both arms turn by it about their feet. The steps are the BPM page's
// own float steps, in its order, so the angles are its own to the last bit.
static void swing(u32 dt) {
    if (pg.pend == 0 && pg.pend2 == 0) return;
    if (*fw.guard == 0 && fw.guard_take((void*)fw.guard)) {   // the arm's value is made at its first use, as the BPM page does
        fw.slew_init(fw.slew, ARM_RATE);
        fw.guard_done((void*)fw.guard);
    }
    u32 x = fw.fadd(fw.phase(), F_HALF);
    for (u32 k = 0; k < 2u && ordered(F_ONE) < ordered(x) && (int)((x & 0x7fffffffu) - F_NAN) < 0; ++k) x = fw.fsub(x, F_ONE);
    if (ordered(F_ONE) < ordered(x) || (int)((x & 0x7fffffffu) - F_NAN) >= 0) return;   // not a phase: nothing drawn
    u32 mode = *fw.tape;
    if (mode == 1u || mode == 2u) {
        u32 last = *fw.last, ax = x & 0x7fffffffu, al = last & 0x7fffffffu;
        u32 most = (int)ax > (int)al ? ax : al;
        if (ordered(x) < ordered(last) && (int)(most - F_NAN) < 0) *fw.flag = *fw.flag == 0 ? 1 : 0;
    }
    *fw.last = x;
    u32 c = fw.fsin(fw.fadd(fw.fdiv(fw.fmul(x, F_PI), F_TWO), F_HALF_PI));
    if (*fw.flag == 0) c = fw.fsub(F_ONE, c);
    int angle = fw.fint(fw.fmul(fw.fsub(fw.fmul(c, F_ONE_HALF), F_THREE_QUARTERS), F_1024));
    fw.slew_set(fw.slew, angle);
    fw.slew_step(fw.slew, (int)dt);
    if (pg.pend) { MtMatrix m = fw.turn(PEND_X, PEND_Y, fw.slew_now(fw.slew)); op1f_move(pg.pend, m.m); }
    if (pg.pend2) { MtMatrix m = fw.turn(PEND2_X, PEND2_Y, fw.slew_now(fw.slew)); op1f_move(pg.pend2, m.m); }
}

// The tape's own beats: the number the accent routine keeps. A new number is a beat that has just begun; with none for
// a second and a half the tape is taken as stopped. Followed at every frame, so a page opened after the tape stopped
// lights nothing.
// v11: a beat may be longer than a second and a half (40 BPM, or a slow tape: 80 BPM at -12 is 1.5 s), so the gap is
// measured up to 6 s and the tape is taken as stopped after a beat and a half with no beat (1.5 s at least).
enum { GAP_MOST = 6000, STILL_LEAST = 1500 };
static u32 still_after() { u32 w = beat.gap + (beat.gap >> 1); return w < (u32)STILL_LEAST ? (u32)STILL_LEAST : w; }
static void follow(u32 ms) {
    u32 n = op1f_meter_words[3];
    if (n != beat.seen) {
        if (beat.seen != 0u && n == beat.seen + 1u && ms - beat.ms < (u32)GAP_MOST) beat.gap = ms - beat.ms;
        beat.seen = n;
        beat.ms = ms;
    }
}

static void dress(u32 ms, u32 dt) {
    const MeterRow& row = METER_ROWS[chosen];
    char text[16];
    const u32 eighths = on_eighths(chosen, quarters);
    if (pg.meter_was != chosen) {
        u32 at = put_number(text, 0, row.num); text[at] = 0;
        centred("mt_tn1", text, 76);
        at = put_number(text, 0, row.den); text[at] = 0;
        centred("mt_tn2", text, 76);
        pg.meter_was = chosen;
    }
    if (pg.unit_was != eighths) {                          // the click in the ochre box, where the BPM page shows what
        for (u32 i = 0; i < (u32)MT_CLICKS; ++i) show(pg.unit[i], i == eighths);   // its tan knob sets
        pg.unit_was = eighths;
    }
    if (pg.shown_meter != chosen) {                        // the figures and the dots of another meter
        if (pg.shown_meter < (u32)METERS) {
            show(pg.num[METER_ROWS[pg.shown_meter].num], 0);
            show(pg.beats[MT_LAYOUT[pg.shown_meter]], 0);
        }
        show(pg.num[row.num], 1);
        if (pg.sig) { const int m[9] = { 1024, 0, 0, 0, 1024, 0, MT_SIG_DX[chosen], 0, 1024 }; op1f_move(pg.sig, m); }
        show(pg.den4, row.den == 4u);
        show(pg.den8, row.den == 8u);
        show(pg.beats[MT_LAYOUT[chosen]], 1);
        if (pg.lit_was != 0xffffffffu) { show(pg.lit[pg.lit_was >> 8][pg.lit_was & 255u], 0); pg.lit_was = 0xffffffffu; }
        pg.shown_meter = chosen;
    }
    // the BPM page's metronome: its level line, its click dot while the first sound is chosen, its arms
    level_line();
    show(pg.click, *fw.sound == 0u);
    swing(dt);
    u32 n = beat.seen;
    u32 playing = (int)n > 0 && ms - beat.ms < still_after();
    u32 lit = 0xffffffffu;
    if (playing) {
        // Where the tape is in the bar, in the bar's own steps: quarters for x/4, eighths for x/8. On eighth notes (v10)
        // the click's number counts eighths. On quarter notes an x/8 meter's clicks are two eighths each, so the eighth
        // between two clicks lights half a beat after the first: every eighth lights in turn, 1 2 3 4 5, and not only
        // those a click falls on (1 3 5 2 4 in 5/8). Half a beat is half the gap between the last two clicks; before two
        // have come, only the eighths on the clicks light.
        u32 e = n - 1u;
        if (row.den == 8u && !eighths) {
            e <<= 1;
            if (beat.gap != 0u && ms - beat.ms >= (beat.gap >> 1)) e += 1u;
        }
        u32 pos = 0, bar = divmod(e, row.num, &pos);
        if (pos >= row.num) pos = row.num - 1u;            // e past divmod's range: still a dot of this row
        lit = ((u32)MT_LAYOUT[chosen] << 8) | pos;
        if (e != pg.step_was) {                            // a new step: beat one flashes the panel's edge, until the next
            pg.flash_until = pos == 0u ? ms + 120u : ms;  // step or for 120 ms
            pg.step_was = e;
        }
        u32 at = put_number(text, 0, bar + 1u);          // bar.beat, as PLAY BPM shows its value
        at = put_text(text, at, ".");
        at = put_number(text, at, pos + 1u);
        text[at] = 0;
        centred("mt_bar", text, 150);
    } else {
        centred("mt_bar", "-.-", 150);
        pg.step_was = 0xffffffffu;
    }
    if (lit != pg.lit_was) {
        if (pg.lit_was != 0xffffffffu) show(pg.lit[pg.lit_was >> 8][pg.lit_was & 255u], 0);
        if (lit != 0xffffffffu) show(pg.lit[lit >> 8][lit & 255u], 1);
        pg.lit_was = lit;
    }
    int on = (int)(pg.flash_until - ms) > 0;
    if (on != pg.flash_on) { show(pg.flash, on); pg.flash_on = on; }
}

// The orange knob's turns and presses, handed to the BPM page's controller as the firmware hands it its own: the
// metronome's level (its value 0 to 64, 511 a step) and its sound. On the display thread, at the frame after.
static void orange_knob() {
    if (orange_out == orange_in && orange_clicks == st_clicks) return;
    void* controller = fw.controller();
    if (controller == 0) { orange_out = orange_in; st_clicks = orange_clicks; return; }   // none: the turns dropped
    while (orange_out != orange_in) {
        u32 at = orange_out;
        fw.knob(controller, ORANGE, orange[at & (u32)(TURNS - 1)]);
        orange_out = at + 1u;
    }
    while (st_clicks != orange_clicks) {
        const u32 record[4] = { (u32)ORANGE_CLICK, 127u, 0u, 0u };
        fw.key(controller, record);
        ++st_clicks;
    }
}

// ---------------------------------------------------------------- the frame function, on the display thread

static struct { u32 started; int seen, tan_seen; u32 grey_seen; } st;

extern "C" void meter_frame(const Op1fFrame* now) OP1F_NAMED("meter_frame");
extern "C" void meter_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!st.started) {
        st.started = 1;
        apply(chosen, quarters);
        pg.ms_was = now->ms;
        op1f_log(3, LOG_FILE, 4, "meter: version 6 runs: 10 places of the firmware, %u meters, x/8 on eighth notes (the tan knob: quarter notes), a count-in of a bar, beat one of the second metronome sound a fifth higher", (u32)METERS);
    }
    // v12: the page made at its first opening, never at the start (its picture put together from the unit's own
    // pictures and parsed, its parts found, three texts made: about 110 ms of the unit's start, and its OS heap in a
    // session that never opens it). The key asks; this frame makes it and shows it: the first opening takes one slow
    // frame and shows no blank page before the meter's own.
    if (page_wanted) {
        page_wanted = 0;
        if (!pg.made) {
            make_page();
            if (page_doc != 0) op1f_log(3, LOG_FILE, 6, "meter: its page made at its first opening");
        }
        if (page_doc != 0 && now->page != &op1f_card_meter && !op1f_page_show(&op1f_card_meter, page_doc, 0))
            op1f_log(2, LOG_FILE, 6, "meter: the base did not show its page (shift + the help key again shows it)");
    }
    u32 bits = told;
    told = 0;
    if (bits & ((1u << OP1F_KEPT_LOADED) | (1u << OP1F_KEPT_MADE))) keeps.load_waits = last_load == (u32)OP1F_KEPT_MADE ? 2u : 1u;
    if (keeps.load_waits) tape_loaded(keeps.load_waits == 2u);
    // The blue knob: one meter a step of the knob, held at the list's ends.
    int total = turned, steps = (total - st.seen) / 1024;  // a division by a constant power of two: a shift
    if (steps != 0) {
        st.seen += steps * 1024;
        int to = (int)chosen + steps;
        if (to < 0) to = 0;
        if (to >= (int)METERS) to = (int)METERS - 1;
        chosen = (u32)to;
    }
    if (grey_clicks != st.grey_seen) { st.grey_seen = grey_clicks; chosen = (u32)FOUR_FOUR; quarters = 0; }   // v13
    // The tan knob (v10): in an x/8 meter, to the right eighth notes, to the left quarter notes; in x/4 nothing.
    total = tan_turned;
    steps = (total - st.tan_seen) / 1024;
    if (steps != 0) {
        st.tan_seen += steps * 1024;
        if (METER_ROWS[chosen].den == 8u) quarters = steps < 0 ? 1u : 0u;
    }
    if (chosen != applied || quarters != applied_quarters) {
        apply(chosen, quarters);
        say("set to", chosen, quarters);
    }
    tape_keep();
    orange_knob();
    follow(now->ms);
    u32 dt = now->ms - pg.ms_was;
    pg.ms_was = now->ms;
    if (page_doc != 0 && now->page == &op1f_card_meter) dress(now->ms, dt);
}
