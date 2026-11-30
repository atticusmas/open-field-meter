// Made by scripts/meter_face.py: do not edit.
#pragma once
#define MT_SETS 1                                   // v13: dots by set (MT_LAYOUT)
enum { MT_DOTS_MOST = 16, MT_CLICKS = 2, MT_LAYOUTS = 20 };
// How far the signature (the group mt_sig) moves for each meter to stand in the panel's middle, in 1024ths of
// a pixel, in the order of METER_ROWS.
static const int MT_SIG_DX[32] = { -21120, -457, -640, 0, -640, -640, -640, -640, -640, 5760, -14720, 5943, 5760, 6400, 5760, 5760, -20480, 183, 0, 640, 0, 0, 0, 0, 0, 6400, -14080, 6583, 6400, 7040, 6400, 6400 };
// v13: each meter's set of dots (the groups mt_b<set> and mt_l<set>_<beat>), and each set's dots.
static const unsigned char MT_LAYOUT[32] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 16, 6, 7, 17, 9, 10, 18, 12, 13, 19, 15 };
static const unsigned char MT_LAYOUT_DOTS[20] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 6, 9, 12, 15 };
