/* world.c - what stands on the planet, and drawing a column of it. */
#include "video.h"
#include "world.h"

extern void col_tiles(const u16 *map);
extern void col_thing(const u16 *gfx, long stride, long y, long h);
extern void col_push(long slot);
extern volatile u16 frames;

#define COLS (WORLD_COLS + CAVE_COLS)
#define MAXW 4

Obj objs[MAX_OBJ];
u8 grown;
static u16 head[COLS];
static u16 anim_tick;

static void link(u16 i)
{
    Obj *o = &objs[i];
    o->next = head[o->col];
    head[o->col] = i;
}

static void unlink(u16 i)
{
    u16 *p = &head[objs[i].col];
    while (*p != NONE) {
        if (*p == i) { *p = objs[i].next; return; }
        p = &objs[*p].next;
    }
}

void world_relink(void)
{
    u16 i;
    for (i = 0; i < COLS; i++) head[i] = NONE;
    /* backwards, so that each chain lists plants before what stands in front */
    for (i = 0; i < MAX_OBJ; i++) if (objs[i].type < T_COUNT) link(i);
}

void world_reset(void)
{
    const Placement *p = (const Placement *)placements;
    u16 i;
    for (i = 0; i < MAX_OBJ; i++) {
        Obj *o = &objs[i];
        o->state = o->flags = o->stage = 0;
        o->timer = 0;
        o->type = T_COUNT;
        if (i < PLACED) {
            o->type = p[i].type;
            o->col = p[i].col;
            o->stage = p[i].stage;
            o->y = p[i].y - thing_types[o->type].h + (o->type >= T_ORE_IRON ? 2 : 1);
        }
    }
    world_relink();
    grown = 0;
}

void obj_dirty(u16 i)
{
    field_dirty(objs[i].col, thing_types[objs[i].type].cols);
}

u16 obj_add(u8 type, u16 col, u16 ground)
{
    u16 i;
    for (i = 0; i < MAX_OBJ; i++) {
        Obj *o = &objs[i];
        if (o->type != T_COUNT) continue;
        o->type = type;
        o->state = o->stage = 0;
        o->flags = 1;
        o->timer = 0;
        o->col = col;
        o->y = ground - thing_types[type].h + 1;
        link(i);
        obj_dirty(i);
        return i;
    }
    return NONE;
}

void obj_remove(u16 i)
{
    obj_dirty(i);
    unlink(i);
    objs[i].type = T_COUNT;
}

u16 ground_at(s32 x)
{
    if (sky.scene == SCENE_CAVE) return height_map[4096 + ((u16)x & 1023)];
    return height_map[(u16)x & 4095];
}

static u16 wrapcol(u16 col, u16 back)
{
    if (col >= WORLD_COLS) return col - back;
    return (col - back) & (WORLD_COLS - 1);
}

u16 obj_at(u16 col, u8 from, u8 to)
{
    u16 k;
    for (k = 0; k < MAXW; k++) {
        u16 i = head[wrapcol(col, k)];
        for (; i != NONE; i = objs[i].next) {
            Obj *o = &objs[i];
            if (o->type >= from && o->type <= to && thing_types[o->type].cols > k && o->stage <= grown)
                return i;
        }
    }
    return NONE;
}

/* A machine needs level ground and nothing but plants in the way. */
static u16 site_ok(u16 col, u8 w, u16 *ground)
{
    u16 k, x, lo = 255, hi = 0;
    for (k = 0; k < w; k++) {
        u16 c = (col + k) & (WORLD_COLS - 1);
        const u8 *h = height_map + c * 16;
        for (x = 0; x < 16; x += 3) {
            if (h[x] < lo) lo = h[x];
            if (h[x] > hi) hi = h[x];
        }
        if (obj_at(c, T_POD, T_BEACON) != NONE || obj_at(c, T_SPENT, T_DOOR) != NONE) return 0;
        x = obj_at(c, T_ORE_IRON, T_ORE_SEED);
        if (x != NONE && !objs[x].state) return 0;      /* mined-out ore may go */
    }
    *ground = hi;
    return hi - lo <= 3;
}

u16 find_site(u16 col, u8 type, u16 *ground)
{
    u8 w = thing_types[type].cols;
    u16 d;
    col -= w >> 1;
    for (d = 0; d < 13; d++) {
        if (site_ok((col + d) & (WORLD_COLS - 1), w, ground)) return (col + d) & (WORLD_COLS - 1);
        if (site_ok((col - d) & (WORLD_COLS - 1), w, ground)) return (col - d) & (WORLD_COLS - 1);
    }
    return NONE;
}

/* Compose one column off screen and push it into the scroll ring. */
void compose(u16 col, u16 slot)
{
    s16 k;
    u16 pass;
    col_tiles(tile_map + col * (FIELD_H / 16));
    for (pass = 0; pass < 2; pass++)            /* trees first, the rest before them */
    for (k = MAXW - 1; k >= 0; k--) {
        u16 i = head[wrapcol(col, k)];
        for (; i != NONE; i = objs[i].next) {
            Obj *o = &objs[i];
            const ThingType *t = &thing_types[o->type];
            const u16 *gfx;
            s16 y = o->y, h = t->h, skip = 0;
            u16 f = 0;
            if ((o->type < T_BUSH) != pass || t->cols <= k || o->stage > grown) continue;
            if (o->type >= T_ORE_IRON && o->type <= T_ORE_SEED && o->state) {
                y += h - 8;             /* mined out: pebbles until it regrows */
                t = &thing_types[T_SPENT];
                h = 8;
            } else if (t->frames > 1) {
                f = ((anim_tick >> 2) + i) & 3;
                if (f >= t->frames) f = t->frames == 3 ? 1 : f & 1;
            }
            gfx = t->gfx + (u16)(f * t->cols + k) * (u16)(t->h * 4);
            if (y < 0) { skip = -y; h += y; y = 0; }
            if (y + h > FIELD_H) h = FIELD_H - y;
            if (h > 0) col_thing(gfx + skip, t->h, y, h);
        }
    }
    col_push(slot);
}

/* Every few frames mark one animated machine on screen as stale. The normal
 * redraw path does the rest, so animation can never exceed the frame budget. */
void anim_step(void)
{
    static u16 walk;
    u16 n, base;
    anim_tick++;
    if (anim_tick & 3) return;
    base = sky.scene == SCENE_CAVE ? 0 : (u16)(cam >> 4);
    if (sky.scene == SCENE_CAVE) return;
    for (n = 0; n < 24; n++) {
        u16 i;
        if (++walk >= 25) walk = 0;
        for (i = head[(base - 3 + walk) & (WORLD_COLS - 1)]; i != NONE; i = objs[i].next)
            if (thing_types[objs[i].type].frames > 1) { obj_dirty(i); return; }
    }
}
