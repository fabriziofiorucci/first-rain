/* video.c - the picture: Copper list, dual playfield scrolling, sky colours.
 *
 *   back playfield   clouds / mountains / desert or lake, 7 colours
 *   front playfield  terrain, machines, plants, 7 colours
 *   sprites 0-1      the astronaut (attached, 15 colours), in front
 *   sprites 2-3      weather, meteors, the cutter's beam, in front
 *   sprites 4-5      the ringed giant, behind both playfields. Sprites 6-7 lose
 *                    their DMA slots to the extra word fetched for scrolling
 *
 * The playfield part of the Copper list has one block for every two lines. It
 * is built once; after that only the values inside the MOVEs are rewritten.
 */
#include "hw.h"
#include "video.h"
#include "assets.h"

#define GROUPS      (FIELD_H / 2)
#define G_MOUNT     (BG_CLOUDS / 2)     /* first block of the mountains */
#define G_FLOOR     (BG_HORIZON / 2)    /* first block of desert or lake */
#define G_RIPPLES   (BG_ROWS / 2)
#define BG_PLANE    (BG_STRIDE * BG_ROWS)
#define LOAD_LINE   20                  /* sprites start fetching on line 25 */
#define PF_CON0     0x6600              /* 6 planes, dual playfield */
#define PF_CON2     0x0052              /* front field on top, sprites 4-7 behind */

extern volatile u16 frames;
u16 drawn;                      /* pictures shown; the tests compare it with frames */

Sky sky;
s32 cam;
u16 split = FIELD_H;
u16 lamp = 0xfa2;
s16 shake;

u8 panel_bits[PANEL_STRIDE * PANEL_H * 4];
u16 ring[RING_STRIDE / 2 * FIELD_H * 3];

static u16 cop[3500], cop2[PANEL_COPPER];
static u16 *pan_lines, *pan_wait[PANEL_H], pan_split;
static u16 *cp;
static u16 *v_con1, *v_con2, *v_mod1, *v_bg, *v_fg, *v_spr, *v_field;    /* top of list */
static u16 *v_con1b, *v_bgb, *v_modc, *v_con1c, *v_bgc;         /* the splits */
static u16 *v_pan;
static u16 *v_man, *v_manb;             /* sprite colours 1.., and 9 to 11 again */
static u16 *v_drop, *cop_end;
static s32 aside;                       /* added to colour pointers: 0, or into a copy */
static u16 *grp[GROUPS];                /* first MOVE value of each block */
static u16 *odd[G_FLOOR];                /* the same for a block's second line */
static u16 *grp_wait[GROUPS];
static u16 *ripple[G_RIPPLES * 2 - G_FLOOR * 2];
static u16 *patched, patch_a, patch_b;

/* the astronaut pictures are written to (sprite control words) */
static u16 no_sprite[4];

/* ------------------------------------------------------------------ */

static u16 *move(u16 reg, u16 val)
{
    *cp++ = reg;
    *cp++ = val;
    return cp - 1;
}

static u16 *waitline(u16 y)             /* end of the line above y */
{
    *cp++ = ((FIELD_TOP + y - 1) << 8) | 0xdf;
    *cp++ = 0xfffe;
    return cp - 2;
}

static void putptr(u16 *v, const void *p)       /* two MOVE values, 2 apart */
{
    u32 a = (u32)p;
    v[0] = a >> 16;
    v[2] = a;
}

static const u8 regs_sky[] = { 1, 2, 3, 0, 4, 7, 25, 26, 27 };
static const u8 regs_mount[] = { 1, 2, 3, 0, 4, 5 };
static const u16 man_pal[16] = {
    0x000, 0x112, 0x446, 0x88a, 0xbbc, 0xfff, 0x7cf, 0xf80,
    0x026, 0x26b, 0xa40, 0xfd4, 0x655, 0xc97, 0x6f8, 0xf33
};

static void build(void)
{
    u16 g, i;

    cp = cop;
    move(COLOR(0), 0);
    /* The CPU sets the scrolling at the top of the frame. Hold the list back
     * until it has, or half of the picture would move a frame late. */
    *cp++ = LOAD_LINE << 8 | 1;
    *cp++ = 0xfffe;
    move(BPLCON0, PF_CON0);
    v_con2 = move(BPLCON2, PF_CON2);
    move(DDFSTRT, 0x30);
    move(DDFSTOP, 0xd0);
    move(BPL2MOD, RING_STRIDE - 42);
    v_con1 = move(BPLCON1, 0);
    v_mod1 = move(BPL1MOD, BG_STRIDE - 42);
    v_bg = cp + 1;
    for (i = 0; i < 6; i++) move(BPLPT((i >> 1) * 2) + (i & 1) * 2, 0);
    v_fg = cp + 1;
    for (i = 0; i < 6; i++) move(BPLPT((i >> 1) * 2 + 1) + (i & 1) * 2, 0);
    v_spr = cp + 1;
    for (i = 0; i < 16; i++) move(SPRPT(0) + i * 2, 0);
    v_field = cp + 1;
    for (i = 9; i < 16; i++) move(COLOR(i), 0);
    v_man = cp + 1;
    for (i = 1; i < 16; i++) move(COLOR(16 + i), 0);
    v_drop = move(COLOR(5), 0);
    move(COLOR(6), 0);

    for (g = 0; g < GROUPS; g++) {
        u16 y = g * 2;
        grp_wait[g] = waitline(y);
        if (g < G_MOUNT) {
            grp[g] = cp + 1;
            for (i = 0; i < sizeof regs_sky; i++) move(COLOR(regs_sky[i]), 0);
            waitline(y + 1);
            odd[g] = cp + 1;
            for (i = 0; i < 6; i++) move(COLOR(regs_sky[i]), 0);
        } else if (g == G_MOUNT) {              /* second scroll speed */
            v_bgb = cp + 1;
            for (i = 0; i < 6; i++) move(BPLPT((i >> 1) * 2) + (i & 1) * 2, 0);
            v_con1b = move(BPLCON1, 0);
            move(BPL1MOD, BG_STRIDE - 42);
            grp[g] = move(COLOR(0), 0);
        } else if (g < G_FLOOR) {
            grp[g] = cp + 1;
            for (i = 0; i < sizeof regs_mount; i++) move(COLOR(regs_mount[i]), 0);
            if (g == G_MOUNT + 1) {             /* the giant is done: give the */
                v_manb = cp + 1;
                for (i = 9; i < 12; i++)        /* astronaut's colours back    */
                    move(COLOR(16 + i), 0);
            }
            waitline(y + 1);
            for (i = 0; i < 3; i++) move(0x1fe, 0);     /* same delay as above, or the */
            odd[g] = move(COLOR(0), 0);                 /* right border shows a step   */
        } else if (g == G_FLOOR) {
            v_bgc = cp + 1;
            for (i = 0; i < 6; i++) move(BPLPT((i >> 1) * 2) + (i & 1) * 2, 0);
            v_con1c = move(BPLCON1, 0);
            v_modc = move(BPL1MOD, 0);
            grp[g] = move(COLOR(0), 0);
        } else {
            if (g < G_RIPPLES) ripple[(g - G_FLOOR) * 2] = move(BPLCON1, 0);
            grp[g] = cp + 1;
            for (i = 0; i < sizeof regs_mount; i++) move(COLOR(regs_mount[i]), 0);
            move(COLOR(10), 0);
            move(COLOR(11), 0);
            if (g < G_RIPPLES) {
                waitline(y + 1);
                ripple[(g - G_FLOOR) * 2 + 1] = move(BPLCON1, 0);
            }
        }
    }
    ripple[0] = ripple[1] = v_con1c;
    waitline(FIELD_H);
    move(COPJMP2, 0);
    *cp++ = 0xffff;
    *cp++ = 0xfffe;

    cop_end = cp;

    /* The panel. Reached by a jump, so it works from any raster line. */
    cp = cop2;
    move(BPLCON0, 0x0200);
    move(COLOR(0), 0);
    v_pan = cp + 1;
    for (i = 0; i < 8; i++) move(BPLPT(0) + i * 2, 0);
    move(BPL1MOD, 0);
    move(BPL2MOD, 0);
    move(BPLCON1, 0);
    move(BPLCON2, 0);
    move(DDFSTRT, 0x38);
    for (i = 1; i < 16; i++) move(COLOR(i), panel_pal[i]);
    pan_lines = cp;
    panel_copper(copper_page);
}

/* The panel's lines each start with a WAIT, followed by the colours that change
 * there. The WAITs move with `split`; one for every line also gets the Copper
 * past raster line 255, where its line counter starts again from zero. */
static void panel_waits(void)
{
    u16 y, at = (u16)(FIELD_TOP + (split & ~1)) << 8 | 0xdf;
    for (y = 0; y < PANEL_H; y++, at += 0x100) *pan_wait[y] = at;
    pan_split = split;
}

void panel_copper(const u16 *s)
{
    u16 y, n;
    cp = pan_lines;
    for (y = 0; y < PANEL_H; y++) {
        pan_wait[y] = cp;
        *cp++ = 0xffdf;
        *cp++ = 0xfffe;
        if (!y) move(BPLCON0, 0x4200);
        for (n = *s++; n; n--, s += 2) move(COLOR(s[0]), s[1]);
    }
    *cp++ = 0xffff;
    *cp++ = 0xfffe;
    panel_waits();
}

void wait_vbl(void)
{
    u16 f = frames;
    while (frames == f) ;
}

void video_init(void)
{
    u16 i;
    for (i = 0; i < 8; i++) REGP(SPRPT(i)) = no_sprite;
    build();
    for (i = 0; i < 8; i++) putptr(v_spr + i * 4, no_sprite);
    for (i = 0; i < 4; i++) putptr(v_pan + i * 4, panel_bits + i * (u32)(PANEL_STRIDE * PANEL_H));
    {
        /* park the giant */
        u16 *s = (u16 *)giant;
        for (i = 0; i < 2; i++, s += (GIANT_H * 4 + 8) / 2) {
            u16 vs = FIELD_TOP + 3, hs = 128 + 226 + i * 16;
            s[0] = vs << 8 | hs >> 1;
            s[1] = (vs + GIANT_H) << 8 | (hs & 1);
        }
    }
    wait_vbl();
    REGP(COP1LC) = cop;
    REGP(COP2LC) = cop2;
    REG(DIWSTRT) = 0x2c81;
    REG(DIWSTOP) = 0x2cc1;
    REG(COPJMP1) = 0;
    REG(DMACON) = 0x87e0;               /* bitplanes, copper, blitter (nasty), sprites */
}

/* ------------------------------------------------------------------ */
/* sprites */

void sprite_man(s16 x, s16 y, u16 frame, u16 show)
{
    u16 *s = (u16 *)astronaut + frame * 136UL;
    u16 vs = FIELD_TOP + y, hs = 128 + x, i;
    if (!show || x <= -16 || x >= 320) {
        putptr(v_spr, no_sprite);
        putptr(v_spr + 4, no_sprite);
        return;
    }
    for (i = 0; i < 2; i++, s += 68) {
        s[0] = vs << 8 | (hs >> 1 & 0xff);
        s[1] = (vs + 32) << 8 | 0x80 | ((vs + 32) >> 8) << 1 | (hs & 1);
        putptr(v_spr + i * 4, s);
    }
}

void sprite_fx(u16 which, const u16 *data)
{
    putptr(v_spr + 8 + which * 4, data ? data : no_sprite);
}

/* ------------------------------------------------------------------ */
/* the front playfield ring */

extern void col_push(long slot);
static s32 slot_col[RING_COLS];         /* virtual column in each slot; -1 - column if
                                         * something in it changed */

static u16 wrap_col(s32 v)
{
    if (sky.scene == SCENE_CAVE) return WORLD_COLS + ((u16)v & (CAVE_COLS - 1));
    return (u16)v & (WORLD_COLS - 1);
}

static u16 slot_of(s32 v) { return MOD16((u32)v, RING_COLS); }

static s32 first_col(void) { return (cam - 1) >> 4; }

static s32 last_first;                  /* first column at the last field_step() */
static u16 leftwards;

void field_reset(void)
{
    s32 v = first_col();
    u16 i, s = slot_of(v);
    last_first = v;
    leftwards = 0;
    for (i = 0; i < RING_COLS; i++, v++) {
        compose(wrap_col(v), s);
        slot_col[s] = v;
        if (++s == RING_COLS) s = 0;
    }
}

/* Called before the frame that shows `cam`. Columns that scrolled in come first
 * (at most two per frame); otherwise one column whose contents changed is
 * redrawn. A column costs about 40 raster lines. */
void field_step(void)
{
    static u16 turn;
    s32 v = first_col();
    u16 i, s, n = 0;
    if (v != last_first) leftwards = v < last_first;
    last_first = v;
    if (leftwards && v) v--;            /* moving left: keep a column ready there */
    s = slot_of(v);
    for (i = 0; i < RING_COLS; i++, v++) {
        if (slot_col[s] != v && slot_col[s] != -1 - v) {
            compose(wrap_col(v), s);
            slot_col[s] = v;
            if (++n == 2) return;
        }
        if (++s == RING_COLS) s = 0;
    }
    if (n) return;
    for (i = 0; i < RING_COLS; i++) {
        if (++turn >= RING_COLS) turn = 0;
        if (slot_col[turn] < 0) {
            v = -1 - slot_col[turn];
            compose(wrap_col(v), turn);
            slot_col[turn] = v;
            return;
        }
    }
}

void field_dirty(s32 col, u16 n)        /* world column(s) changed */
{
    u16 i, d;
    for (i = 0; i < RING_COLS; i++) {
        if (slot_col[i] < 0) continue;
        d = wrap_col(slot_col[i]) - (u16)col;
        if (sky.scene != SCENE_CAVE) d &= WORLD_COLS - 1;
        if (d < n) slot_col[i] = -1 - slot_col[i];
    }
}

/* ------------------------------------------------------------------ */
/* colours: 0..240 per channel, 16 steps per hardware step */

typedef struct { s16 r, g, b; } Rgb;

static Rgb p_sky[3], p_mount[5], p_cloud[4], p_floor[4], p_water, p_field[8], p_giant[3];
static u16 p_stars, p_giantvis;

static void unpack(Rgb *o, u16 c)
{
    o->r = c >> 4 & 0xf0;
    o->g = c & 0xf0;
    o->b = c << 4 & 0xf0;
}

static void mix(Rgb *o, const Rgb *a, const Rgb *b, u16 t)      /* t 0..256 */
{
    o->r = a->r + (((s16)(b->r - a->r) * (s16)t) >> 8);
    o->g = a->g + (((s16)(b->g - a->g) * (s16)t) >> 8);
    o->b = a->b + (((s16)(b->b - a->b) * (s16)t) >> 8);
}

static void tint(Rgb *o, const Rgb *light)
{
    o->r = (o->r * light->r) >> 8;
    o->g = (o->g * light->g) >> 8;
    o->b = (o->b * light->b) >> 8;
}

static u16 pack(const Rgb *c, u16 d)
{
    return (((c->r + d) << 4) & 0xf00) | ((c->g + d) & 0xf0) | ((u16)(c->b + d) >> 4);
}

/* key colours: [barren, haze, blue, lush][day, dusk, night, dawn] */
static const u16 k_sky[4][4][3] = {
    { {0x835, 0xc64, 0xfb7}, {0x313, 0xa33, 0xf83}, {0x001, 0x112, 0x424}, {0x425, 0xb55, 0xfa7} },
    { {0x658, 0xa88, 0xec9}, {0x325, 0xb46, 0xfa5}, {0x002, 0x124, 0x436}, {0x436, 0xc77, 0xfc9} },
    { {0x24a, 0x58d, 0xbde}, {0x227, 0xa47, 0xfa6}, {0x003, 0x125, 0x348}, {0x348, 0xb79, 0xfda} },
    { {0x03b, 0x29f, 0xbff}, {0x127, 0xb47, 0xfc5}, {0x003, 0x027, 0x259}, {0x25a, 0xd8b, 0xfeb} },
};
static const u16 k_light[4] = { 0xfff, 0xea8, 0x458, 0xecb };
static const u16 k_mount[4][5] = {      /* far lit, far shade, near lit, mid, dark */
    { 0xc85, 0xa54, 0xa53, 0x842, 0x522 }, { 0xba9, 0x967, 0x965, 0x744, 0x423 },
    { 0xabc, 0x68a, 0x798, 0x565, 0x334 }, { 0x9cd, 0x59b, 0x7b6, 0x484, 0x255 },
};
static const u16 k_cloud[4][4] = {
    { 0xfff, 0xdef, 0xabd, 0x79c }, { 0xfda, 0xf97, 0xc57, 0x847 },
    { 0x668, 0x447, 0x335, 0x224 }, { 0xfec, 0xfba, 0xd99, 0xa7a },
};
static const u16 k_field[4][8] = {
    { 0, 0x112, 0x422, 0x743, 0xc85, 0x789, 0xeef, 0xfa2 },
    { 0, 0x112, 0x423, 0x754, 0xb96, 0x789, 0xeef, 0xfa2 },
    { 0, 0x112, 0x322, 0x653, 0xa95, 0x789, 0xeef, 0xfa2 },
    { 0, 0x112, 0x322, 0x653, 0x9a4, 0x789, 0xeef, 0xfa2 },
};
static const u16 k_cave_field[8] = { 0, 0x102, 0x314, 0x536, 0x2a9, 0x789, 0xeef, 0xfa2 };
static const u16 k_cave_mount[5] = { 0x325, 0x214, 0x436, 0x325, 0x102 };

static void key2(Rgb *o, u16 a, u16 b, u16 t)
{
    Rgb x, y;
    unpack(&x, a);
    unpack(&y, b);
    mix(o, &x, &y, t);
}

/* Blend the key colours for this moment. Every other colour derives from these. */
static void sky_keys(void)
{
    static const u8 when[7] = { 0, 96, 126, 152, 208, 230, 255 };
    static const u8 from[6] = { 0, 0, 1, 2, 2, 3 }, to[6] = { 0, 1, 2, 2, 3, 0 };
    u16 s = 0, t, l, lt, i;
    u8 a, b;
    Rgb light, x, y, dust;

    if (sky.scene == SCENE_CAVE) {
        static const u16 cs[3] = { 0x102, 0x214, 0x347 };
        for (i = 0; i < 3; i++) unpack(&p_sky[i], cs[i]);
        for (i = 0; i < 5; i++) unpack(&p_mount[i], k_cave_mount[i]);
        for (i = 0; i < 4; i++) p_cloud[i] = p_sky[0];
        for (i = 1; i < 8; i++) unpack(&p_field[i], k_cave_field[i]);
        unpack(&p_water, 0x089);
        for (i = 0; i < 4; i++) p_floor[i] = p_water;
        unpack(&p_giant[0], 0);
        p_stars = 150;
        p_giantvis = 0;
        return;
    }

    while (s < 5 && sky.tod >= when[s + 1]) s++;
    a = from[s];
    b = to[s];
    t = ((u16)(sky.tod - when[s]) << 8) / (u16)(when[s + 1] - when[s]);
    l = sky.life >> 8;
    lt = sky.life & 255;
    if (l >= 3) { l = 2; lt = 256; }

    for (i = 0; i < 3; i++) {
        key2(&x, k_sky[l][a][i], k_sky[l + 1][a][i], lt);
        key2(&y, k_sky[l][b][i], k_sky[l + 1][b][i], lt);
        mix(&p_sky[i], &x, &y, t);
    }
    key2(&light, k_light[a], k_light[b], t);
    light.r += 16;
    light.g += 16;
    light.b += 16;

    for (i = 0; i < 5; i++) {
        key2(&p_mount[i], k_mount[l][i], k_mount[l + 1][i], lt);
        tint(&p_mount[i], &light);
    }
    for (i = 0; i < 4; i++) key2(&p_cloud[i], k_cloud[a][i], k_cloud[b][i], t);
    {
        static const u16 fl[4] = { 0xa53, 0xb64, 0xd85, 0xea6 };
        for (i = 0; i < 4; i++) {
            unpack(&p_floor[i], fl[i]);
            tint(&p_floor[i], &light);
        }
    }
    unpack(&p_water, 0x17a);
    tint(&p_water, &light);

    /* the front playfield: lamps and polished metal hold out against the night */
    for (i = 1; i < 8; i++) {
        Rgb day;
        key2(&day, k_field[l][i], k_field[l + 1][i], lt);
        if (i == 4) {
            unpack(&x, 0x5b2);
            mix(&day, &day, &x, sky.green);
        }
        if (i == 7) { p_field[i] = day; continue; }
        x = day;
        tint(&x, &light);
        mix(&p_field[i], &x, &day, i >= 5 ? 90 : 40);
    }

    p_stars = 0;
    if (a == 2 || b == 2) p_stars = a == b ? 256 : (b == 2 ? t : 256 - t);
    p_giantvis = 160 + (p_stars >> 2);
    if (sky.scene == SCENE_TITLE) p_giantvis = 0;
    unpack(&p_giant[0], 0x635);
    unpack(&p_giant[1], 0xc86);
    unpack(&p_giant[2], 0xfeb);

    if (sky.storm) {
        u16 wetair = sky.wet >= 128;
        unpack(&dust, wetair ? 0x568 : 0xb63);
        tint(&dust, &light);
        for (i = 0; i < 3; i++) mix(&p_sky[i], &p_sky[i], &dust, (sky.storm * 3) >> 2);
        for (i = 0; i < 5; i++) mix(&p_mount[i], &p_mount[i], &dust, sky.storm >> 1);
        for (i = 0; i < 4; i++) mix(&p_cloud[i], &p_cloud[i], &dust, sky.storm >> 1);
        for (i = 0; i < 4; i++) mix(&p_floor[i], &p_floor[i], &dust, sky.storm >> 1);
        for (i = 2; i < 5; i++) mix(&p_field[i], &p_field[i], &dust, sky.storm >> 2);
        p_giantvis -= (p_giantvis * (sky.storm >> 2)) >> 6;
        p_stars -= (p_stars * (sky.storm >> 2)) >> 6;
    }
}

static const Rgb white = { 240, 240, 240 };
static const u16 logo_face[28] = {
    0xfff, 0xfff, 0xfff, 0xffd, 0xffb, 0xfe9, 0xfe7, 0xfd6, 0xfd5, 0xfc4, 0xfb4, 0xfa3, 0xf93, 0xf83,
    0xe73, 0xe63, 0xd53, 0xc43, 0xb34, 0xa34, 0x934, 0x834, 0x834, 0x834, 0x834, 0x834, 0x834, 0x834
};

#define D_EVEN 3
#define D_ODD 12

static void sky_group(u16 g)
{
    u16 *v = grp[g] + aside;
    u16 *w;
    u16 y = g * 2, d = 8, i;
    Rgb base, c;

    if (y < 62) mix(&base, &p_sky[0], &p_sky[1], y * 4 + (y >> 3));
    else if (y < BG_HORIZON) mix(&base, &p_sky[1], &p_sky[2], (y - 62) * 4 + ((y - 62) >> 3));
    else base = p_sky[2];

    if (g < G_MOUNT) {
        /* the two lines of a block round differently: that dithers the gradient */
        w = odd[g] + aside;
        v[6] = pack(&base, D_EVEN);
        w[6] = pack(&base, D_ODD);
        if (sky.scene == SCENE_TITLE) {
            v[0] = w[0] = 0x001;
            v[2] = w[2] = logo_face[g];
            v[4] = w[4] = 0xfff;
            v[8] = w[8] = 0x413;
            v[10] = w[10] = 0xfff;
        } else {
            static const u8 at[4] = { 0, 2, 4, 8 };
            for (i = 0; i < 4; i++) {
                mix(&c, &base, &p_cloud[i], sky.clouds);
                v[at[i]] = pack(&c, D_EVEN);
                w[at[i]] = pack(&c, D_ODD);
            }
            mix(&c, &base, &white, p_stars);
            v[10] = pack(&c, D_EVEN);
            w[10] = pack(&c, D_ODD);
        }
        if (y >= 2) {
            u16 band = (0x5a3c96a5UL >> (g & 31)) & 1 ? 200 : 256;
            for (i = 0; i < 3; i++) {
                mix(&c, &base, &p_giant[i], (u16)(p_giantvis * band) >> 8);
                v[12 + i * 2] = pack(&c, d);
            }
        }
        return;
    }
    if (g == G_MOUNT) { v[0] = pack(&base, d); return; }
    if (g < G_FLOOR) {
        /* aerial perspective: the lower, the more air in between */
        u16 h = y - BG_CLOUDS, far = 60 + h * 2, near = 10 + h;
        static const u8 at[5] = { 0, 2, 4, 8, 10 };
        v[6] = pack(&base, D_EVEN);
        odd[g][aside] = pack(&base, D_ODD);
        for (i = 0; i < 5; i++) {
            mix(&c, &p_mount[i], &p_sky[2], i < 2 ? far : near);
            v[at[i]] = pack(&c, d);
        }
        return;
    }
    {
        u16 h = y - BG_HORIZON;                 /* 0 at the far shore */
        static const u8 at[5] = { 0, 2, 4, 8, 10 };
        Rgb water, mirror;
        u16 half = sky.wet >= 128;

        /* what the sky directly above the reflection looks like */
        if (h < 62) mix(&mirror, &p_sky[2], &p_sky[1], h * 4);
        else mirror = p_sky[1];
        i = 70 + h * 2;
        mix(&water, &mirror, &p_water, i > 256 ? 256 : i);
        if (!half) {
            mix(&c, &p_sky[2], &p_floor[1], h > 32 ? 256 : h * 8);
            mix(&c, &c, &water, sky.wet * 2);
        } else c = water;
        if (g == G_FLOOR) {                     /* a glint along the shore */
            if (half) mix(&c, &c, &white, 60);
            v[0] = pack(&c, d);
            return;
        }
        v[6] = pack(&c, d);
        for (i = 0; i < 5; i++) {
            if (!half) {
                mix(&c, &p_sky[2], &p_floor[i > 3 ? 3 : i], h > 24 ? 256 : 40 + h * 9);
                mix(&c, &c, &water, sky.wet * 2);
            } else {
                u16 r = 190 - h;                /* strength of the reflection */
                r = (r * (sky.wet - 128)) >> 7;
                mix(&c, &water, &p_mount[i], r);
            }
            v[at[i]] = pack(&c, d);
        }
        /* rock sinks into darkness with depth */
        for (i = 2; i < 4; i++) {
            u16 deep = y > 150 ? (y - 150) * 3 : 0;
            mix(&c, &p_field[i], &p_field[1], deep);
            v[(i + 4) * 2] = pack(&c, d);
        }
    }
}

static void field_colours(void)
{
    u16 i;
    u16 *v = v_field + aside;
    for (i = 1; i < 7; i++) v[(i - 1) * 2] = pack(&p_field[i], 8);
    v[12] = lamp;
}

static u16 sky_g;

static void sky_some(u16 n)
{
    static u8 fresh;
    if (sky_g == 0 && (!fresh || n == GROUPS)) {
        sky_keys();                     /* a frame's work on its own */
        field_colours();
        fresh = 1;
        if (n < GROUPS) return;
    }
    fresh = 0;
    while (n--) {
        sky_group(sky_g);
        if (++sky_g == GROUPS) { sky_g = 0; return; }
    }
}

void sky_all(void)
{
    sky_g = 0;
    sky_some(GROUPS);
}

/* The colours that never change, except in a fade. */
static void fixed_colours(void)
{
    u16 i;
    for (i = 1; i < 16; i++) v_man[aside + (i - 1) * 2] = man_pal[i];
    for (i = 9; i < 12; i++) v_manb[aside + (i - 9) * 2] = man_pal[i];
    v_drop[aside] = 0x4bf;              /* the raindrop in the logo */
    v_drop[aside + 2] = 0x28d;
}

/* Fade the whole scene, sprites included, to black (1) or in from it (0). The
 * panel stays. A copy of the Copper list, in the memory that otherwise serves
 * the disk drive, holds the bright colours; every step dims all of them alike. */
void scene_fade(u16 dark)
{
    u16 *copy = (u16 *)track_buffer, *s, *d, *end = cop_end;
    u16 level, i;
    u8 dim[16], low[256];

    wait_vbl();
    video_frame();                      /* what is new shows up still black */
    for (s = cop, d = copy; s < end; ) *d++ = *s++;
    if (!dark) {
        aside = copy - cop;             /* now colour the copy, unseen */
        fixed_colours();
        sky_all();
        aside = 0;
    }
    for (level = 1; level <= 16; level++) {
        u16 k = dark ? 16 - level : level;
        for (i = 0; i < 16; i++) dim[i] = (i * k) >> 4;
        for (i = 0; i < 256; i++) low[i] = dim[i >> 4] << 4 | dim[i & 15];
        wait_vbl();
        for (s = copy, d = cop; d < end; s += 2, d += 2) {
            u16 c;
            if ((u16)(d[0] - COLOR(0)) >= 0x40) continue;
            c = s[1];
            d[1] = dim[c >> 8 & 15] << 8 | low[c & 255];
        }
    }
    sky.dark = dark;
}

/* Whatever is left of a frame goes into colours: about 25 lines per block, and
 * 100 for the start of a round. Colours may wait a little, scrolling may not. */
void sky_idle(void)
{
    static u8 hungry;
    u16 f = frames;
    if (++hungry > 100) { sky_some(1); hungry = 0; }
    while (frames == f && raster() < (sky_g ? 270 : 180)) { sky_some(1); hungry = 0; }
}

/* ------------------------------------------------------------------ */

static u16 flash_t;
void flash(u16 n) { flash_t = n; }

static const s8 swell[32] = { 0,0,1,1,2,2,2,2,2,2,1,1,0,0,-1,-1, -2,-2,-2,-2,-1,-1,0,0,1,1,1,1,0,0,-1,0 };

static void bgptr(u16 *v, u16 row, u16 x)
{
    const u8 *p = (const u8 *)backdrop + row * (u32)BG_STRIDE + ((x >> 4) << 1);
    putptr(v, p);
    putptr(v + 4, p + BG_PLANE);
    putptr(v + 8, p + 2UL * BG_PLANE);
}

void video_frame(void)
{
    s32 x = cam - 1 + shake;
    u16 fgd = (15 - ((u16)x & 15)) << 4;
    u16 bx, d, i, half = sky.wet >= 128 || sky.scene == SCENE_CAVE;
    static u32 drift;
    const u8 *p;

    drawn++;

    /* front playfield */
    p = (const u8 *)ring + slot_of(x >> 4) * 2;
    putptr(v_fg, p);
    putptr(v_fg + 4, p + (u32)RING_STRIDE * FIELD_H);
    putptr(v_fg + 8, p + 2UL * RING_STRIDE * FIELD_H);

    /* clouds drift on their own; the title shows the logo in their place */
    if (sky.scene == SCENE_TITLE) {
        putptr(v_bg, logo);
        putptr(v_bg + 4, (const u8 *)logo + 42 * 56);
        putptr(v_bg + 8, (const u8 *)logo + 42 * 56 * 2);
        *v_mod1 = 0;
        *v_con1 = fgd;
    } else {
        drift += sky.storm > 60 ? 48 : 12;
        bx = (u16)whole(((u32)cam << 5) + drift) & 511;
        bgptr(v_bg, 0, bx);
        *v_mod1 = BG_STRIDE - 42;
        *v_con1 = fgd | (15 - (bx & 15));
    }

    /* mountains */
    bx = (u16)(cam >> 2) & 511;
    d = 15 - (bx & 15);
    bgptr(v_bgb, BG_CLOUDS, bx);
    *v_con1b = fgd | d;

    /* below the horizon: desert, or the same mountains read upwards */
    if (half) {
        bgptr(v_bgc, BG_HORIZON - 1, bx);
        *v_modc = -(BG_STRIDE + 42);
    } else {
        bgptr(v_bgc, BG_HORIZON, bx);
        *v_modc = BG_STRIDE - 42;
    }
    *v_con1c = fgd | d;
    {
        u16 **r = ripple + 2, ph = frames >> 2;
        u16 con = fgd | d;
        if (!half) {
            for (i = 2; i < (G_RIPPLES - G_FLOOR) * 2; i++) **r++ = con;
        } else {
            for (i = 2; i < (G_RIPPLES - G_FLOOR) * 2; i++) {
                s16 q = (s16)d + swell[(ph + i * 5) & 31];
                if (q < 0) q = 0;
                if (q > 15) q = 15;
                **r++ = fgd | q;
            }
        }
    }

    /* giant: behind the clouds, but in front of clouds too thin to see */
    *v_con2 = sky.clouds < 40 ? PF_CON2 + 1 : PF_CON2;
    for (i = 0; i < 2; i++)
        putptr(v_spr + 16 + i * 4, sky.scene == SCENE_PLANET ? (const u8 *)giant + i * (GIANT_H * 4 + 8) : (const u8 *)no_sprite);

    /* where the panel starts: turn that block's first MOVE into a jump */
    if (patched) { patched[0] = patch_a; patched[1] = patch_b; patched = 0; }
    if (split < FIELD_H) {
        patched = grp_wait[split >> 1] + 2;
        patch_a = patched[0];
        patch_b = patched[1];
        patched[0] = COPJMP2;
        patched[1] = 0;
    }
    if (split != pan_split) panel_waits();

    if (sky.dark) flash_t = 0;
    else if (flash_t) {
        flash_t--;
        if (flash_t & 2) for (i = 1; i < 7; i++) v_field[(i - 1) * 2] = 0xeef;
        else field_colours();
    } else v_field[12] = lamp;
}
