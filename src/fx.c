/* fx.c - rain, dust, birds, fireflies, meteors: all on hardware sprites 2-3.
 *
 * One sprite channel is reused fourteen times down the screen: its DMA list
 * simply contains fourteen small pictures below each other. Moving them all
 * costs 28 word writes per sprite and not a single blit.
 */
#include "video.h"
#include "game.h"

#define SEGS 14
#define SEG_H 12
#define PITCH 14
#define FLOCK 6

typedef struct { u16 pos, ctl, line[SEG_H][2]; } Seg;
static struct { Seg s[SEGS]; u16 end[2]; } spr[2];
static u16 filled = 0xffff;

static void place(Seg *s, s16 x, s16 y)
{
    u16 vs = FIELD_TOP + y, hs = 128 + x;
    s->pos = vs << 8 | (hs >> 1 & 0xff);
    s->ctl = (vs + SEG_H) << 8 | (hs & 1);
}

static const u16 bird[2][5] = { { 0x4004, 0x3018, 0x0c60, 0x0380, 0x0100 },
                                { 0x0000, 0x0380, 0x1c70, 0x700c, 0x0000 } };

static void fill(u16 kind)
{
    u16 n, i, y;
    for (n = 0; n < 2; n++)
        for (i = 0; i < SEGS; i++) {
            Seg *s = &spr[n].s[i];
            for (y = 0; y < SEG_H; y++) {
                u16 a = 0, b = 0;
                if (kind == WX_RAIN) {          /* three slanted streaks */
                    u16 r = (i * 5 + n * 3) & 7;
                    if (y < 9) b |= 0x0200 >> (((11 - y) >> 1) + 0) << (r & 3);
                    if (y > 4) b |= 0x4000 >> ((11 - y) >> 1);
                    if (y > 2 && y < 8) { b |= 0x0040 >> ((11 - y) >> 1); }
                    if (y > 6 && y < 9) { a = b; b = 0; }
                } else if (kind == WX_DUST) {
                    if (y == ((i * 3) & 7)) b = a = 0x1ffe;
                    if (y == ((i * 5 + 3) & 7) + 3) b = a = 0x7f00;
                    if (y == ((i * 7 + 1) % 11)) b = a = 0x00f8;
                } else if (kind == WX_BIRDS) {
                    if (i < FLOCK && y < 5) a = bird[i & 1][y];
                } else if (kind == WX_FLIES) {
                    if (y == (i & 7)) a = b = 0x0080;
                    if (y == ((i * 5) & 7) + 2) a = b |= 0x4000;
                }
                s->line[y][0] = a;
                s->line[y][1] = b;
            }
        }
}

static void flap(u16 wing)
{
    u16 n, i, y;
    for (n = 0; n < 2; n++)
        for (i = 0; i < FLOCK; i++)
            for (y = 0; y < 5; y++) spr[n].s[i].line[y][0] = bird[(wing + i) & 1][y];
}

void weather_frame(u16 kind, u16 both)
{
    static u16 phase, turns;
    u16 n, i, count = SEGS;

    if (kind == WX_NONE) {
        filled = 0xffff;
        sprite_fx(1, 0);
        if (both) sprite_fx(0, 0);
        return;
    }
    if (filled != kind) {
        fill(kind);
        filled = kind;
        for (n = 0; n < 2; n++) for (i = 0; i < SEGS; i++) place(&spr[n].s[i], 330, 2 + i * PITCH);
    }
    sprite_fx(1, (u16 *)&spr[1]);
    if (both) sprite_fx(0, (u16 *)&spr[0]);

    phase = 0;
    if (kind == WX_RAIN) {
        static u16 fall;
        fall += 7;
        if (fall >= PITCH) { fall -= PITCH; turns++; }
        phase = fall;
    } else if (kind == WX_BIRDS) {
        if (!(frames & 15)) flap(frames >> 4 & 1);
        count = FLOCK;
    } else if (kind == WX_FLIES && (frames & 3)) return;        /* they are slow */

    n = kind == WX_RAIN || kind == WX_DUST || !(frames & 1);    /* birds: one flock per frame */
    if (kind == WX_FLIES) n = frames >> 2 & 1;
    for (i = 0; i < 2; i++) {
        Seg *s = spr[i].s;
        u16 k, seed = i ? 0x4d31 : 0;
        if ((kind == WX_BIRDS || kind == WX_FLIES) && i != n) continue;
        for (k = 0; k < count; k++, s++) {
            s16 x, y = 2 + k * PITCH + phase;
            u16 h = MUL16(k - turns, 0x9e35) + seed;
            if (kind == WX_RAIN) x = (s16)(MUL16(h, 360) >> 16) - (y >> 1) + 20;
            else if (kind == WX_DUST) x = 330 - (s16)MOD16((u32)(u16)(frames * (u16)(9 + (h & 7)) + h), 350);
            else if (kind == WX_BIRDS) {
                x = (s16)MOD16((u32)frames + (i ? 260 : 0), 620) - 60 - (k > 2 ? k - 2 : 2 - k) * 17;
                y += i * 6;
            } else {
                u16 t = frames + h;
                x = (s16)(MUL16(h, 310) >> 16) + ((t >> 4 & 15) < 8 ? (t >> 4 & 7) : 8 - (t >> 4 & 7));
                if (k < 6 || (t & 127) < 50) x = 330;
            }
            place(s, x < -16 ? 330 : x, y);
        }
    }
}

/* ------------------------------------------------------------------ */

static u16 rock[2 + 32 + 2];
static const u16 rock_gfx[16][2] = {
    { 0x0000, 0xc000 }, { 0x0000, 0x7000 }, { 0x0000, 0xb800 }, { 0x2000, 0x7e00 },
    { 0x1000, 0x5f00 }, { 0x1800, 0x3fc0 }, { 0x0e00, 0x2fe0 }, { 0x0f80, 0x1ff8 },
    { 0x07c0, 0x1ffc }, { 0x07f0, 0x0ffe }, { 0x03f8, 0x0fff }, { 0x03fc, 0x07ff },
    { 0x01fc, 0x07ff }, { 0x00fc, 0x03fe }, { 0x0078, 0x01fc }, { 0x0000, 0x00f8 }
};
s32 meteor_x;
static s16 meteor_y, meteor_ground;
static u8 meteor_on;

void meteor_start(s32 x, s16 ground)
{
    u16 i;
    meteor_ground = ground;
    meteor_y = -12;
    meteor_x = x - ((ground + 12) >> 1);
    meteor_on = 1;
    for (i = 0; i < 16; i++) {
        rock[2 + i * 2] = rock_gfx[i][0] | (rock_gfx[i][1] & 0x8888);
        rock[3 + i * 2] = rock_gfx[i][1];
    }
}

u16 meteor_frame(void)
{
    s16 x, y;
    if (!meteor_on) return 0;
    meteor_y += 4;
    meteor_x += 2;
    if (meteor_y >= meteor_ground) {
        meteor_on = 0;
        sprite_fx(0, 0);
        return 2;
    }
    x = meteor_x - cam - 14;
    y = meteor_y - 14;
    if (x > -16 && x < 320 && y >= 0 && y + 16 < (s16)split) {
        u16 vs = FIELD_TOP + y, hs = 128 + x;
        rock[0] = vs << 8 | hs >> 1;
        rock[1] = (vs + 16) << 8 | (hs & 1);
        sprite_fx(0, rock);
    } else sprite_fx(0, 0);
    return 1;
}

static u16 beam[2 + 9 * 2 + 2];
void beam_show(s16 x, s16 y, u16 left)
{
    u16 i, vs = FIELD_TOP + y, hs = 128 + x, r = rnd();
    if (x <= -16 || x >= 320) { sprite_fx(0, 0); return; }
    beam[0] = vs << 8 | hs >> 1;
    beam[1] = (vs + 9) << 8 | (hs & 1);
    for (i = 0; i < 9; i++) {
        u16 m = 0xe000 >> i, spark;         /* a slanting ray ... */
        m |= m >> 2;
        spark = i > 4 ? (r * (i + 3)) & 0x01ff : 0;     /* ... and sparks */
        if (left) {
            m = 0x0007 << i;
            m |= m << 2;
            spark <<= 7;
        }
        beam[2 + i * 2] = (frames & 1 ? m : 0) | spark;
        beam[3 + i * 2] = m | (r >> 3 & spark);
    }
    sprite_fx(0, beam);
}
