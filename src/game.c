/* game.c - surviving on Kessa and bringing it to life. */
#include "video.h"
#include "panel.h"
#include "game.h"
#include "audio.h"

#define FX(v) ((s32)(v) << 8)           /* 24.8 fixed point */
#define PACK_ICON 16                     /* the backpack's blueprint */
#define LOCK_ICON (BLUEPRINTS + ITEMS)
#define LAPS 64                         /* start this many laps in, so that */
#define START_X (4096L * LAPS + 176)    /* walking left never goes negative */
#define SLICE_O2 (75 * SEC)

Game g;
Pad pad;

const char *const item_names[ITEMS] = {
    "IRON", "SILICA", "ICE", "COBALT", "TITANIUM", "URANITE", "IRIDIUM", "SEEDS", "FOOD"
};
const char *const stage_names[STAGES] = {
    "BARREN ROCK", "THIN HAZE", "BLUE SKY", "CLOUDS", "FIRST RAIN",
    "LAKES", "MOSS", "MEADOWS", "FOREST", "LIVING WORLD"
};
static const u32 stage_at[STAGES + 1] = {
    0, 400, 1500, 4000, 9000, 18000, 34000, 60000, 100000, 160000, 160000
};

/* Some stages also need one particular machine: a blueprint number, or 0. */
static const u8 stage_need[STAGES] = { 0, 0, 0, 3, 11, 0, 9, 12, 13, 0 };

/* The order here is the order on the build menu: ten per row. */
const Blueprint blueprints[BLUEPRINTS] = {
    { "SOLAR PANEL", "MAKES 4 ENERGY. MACHINES NEED ENERGY.", T_SOLAR, 4, 0, U_NONE, 0, { {I_IRON, 1}, {I_SILICA, 2} } },
    { "DRILL", "FREES GAS FROM THE ROCK: AIR PRESSURE.", T_DRILL, -2, 0, U_PRESSURE, 3, { {I_IRON, 3}, {I_TITANIUM, 1} } },
    { "HEATER", "WARMS THE PLANET.", T_HEATER, -3, 0, U_HEAT, 4, { {I_IRON, 2}, {I_SILICA, 2}, {I_COBALT, 1} } },
    { "ALGAE TANK", "TURNS LIGHT AND ICE INTO OXYGEN.", T_ALGAE, -3, 1, U_OXYGEN, 9, { {I_SILICA, 3}, {I_ICE, 2}, {I_COBALT, 1} } },
    { "WIND TURBINE", "MAKES 12 ENERGY. NEEDS AN ATMOSPHERE.", T_WIND, 12, 1, U_NONE, 0, { {I_IRON, 4}, {I_TITANIUM, 2} } },
    { "HABITAT", "A SECOND HOME: REFILLS YOUR OXYGEN.", T_HABITAT, -1, 1, U_NONE, 0, { {I_IRON, 4}, {I_SILICA, 3}, {I_TITANIUM, 2} } },
    { "CONDENSER", "GATHERS ICE FROM THE AIR.", T_CONDENSER, -2, 2, U_NONE, 0, { {I_IRON, 2}, {I_TITANIUM, 2}, {I_COBALT, 1} } },
    { "GREENHOUSE", "GROWS FOOD.", T_GROWER, -3, 2, U_NONE, 0, { {I_SILICA, 4}, {I_ICE, 2}, {I_IRON, 2} } },
    { "ROBOT MINER", "DIGS UP ORE BY ITSELF. EMPTY IT OFTEN.", T_MINER, -4, 3, U_NONE, 0, { {I_IRON, 4}, {I_TITANIUM, 3}, {I_COBALT, 3} } },
    { "SPORE TOWER", "SPREADS LIFE ON THE WIND.", T_SPORE, -8, 5, U_LIFE, 70, { {I_SEED, 3}, {I_TITANIUM, 3}, {I_SILICA, 3} } },
    { "REACTOR", "MAKES 80 ENERGY.", T_REACTOR, 80, 3, U_NONE, 0, { {I_URANITE, 3}, {I_TITANIUM, 4}, {I_COBALT, 3} } },
    { "DEEP TAP", "DRILLS TO THE MANTLE. HUGE PRESSURE.", T_TAP, -20, 3, U_PRESSURE, 40, { {I_TITANIUM, 5}, {I_IRON, 5}, {I_URANITE, 1} } },
    { "SUN FORGE", "A SMALL STAR IN A RING. HUGE HEAT.", T_FORGE, -24, 4, U_HEAT, 65, { {I_IRIDIUM, 2}, {I_COBALT, 4}, {I_SILICA, 5} } },
    { "ARBORETUM", "A FOREST UNDER GLASS. HUGE OXYGEN.", T_ARBORETUM, -20, 6, U_OXYGEN, 160, { {I_SEED, 5}, {I_SILICA, 6}, {I_TITANIUM, 4} } },
    { "ARK BEACON", "CALLS THE ARK SHIP. YOUR LAST JOB.", T_BEACON, -40, 9, U_NONE, 0, { {I_IRIDIUM, 5}, {I_URANITE, 5}, {I_TITANIUM, 8}, {I_SEED, 4} } },
    { "BIGGER OXYGEN TANK", "STAY OUT LONGER.", T_COUNT + G_TANK, 0, 0, U_NONE, 0, { {I_TITANIUM, 2}, {I_IRON, 2} } },
    { "BIGGER BACKPACK", "CARRY MORE.", T_COUNT + G_PACK, 0, 0, U_NONE, 0, { {I_IRON, 3}, {I_COBALT, 1} } },
    { "SPRING BOOTS", "WALK FASTER, JUMP HIGHER.", T_COUNT + G_BOOTS, 0, 2, U_NONE, 0, { {I_COBALT, 3}, {I_TITANIUM, 3} } },
    { "JETPACK", "HOLD UP TO FLY.", T_COUNT + G_JET, 0, 3, U_NONE, 0, { {I_TITANIUM, 4}, {I_COBALT, 4}, {I_URANITE, 1} } },
    { "BETTER CUTTER", "MINES FASTER.", T_COUNT + G_CUTTER, 0, 1, U_NONE, 0, { {I_COBALT, 2}, {I_SILICA, 2} } },
};
static const u8 gear_max[GEAR] = { 3, 3, 2, 1, 2 };
static const u16 tank_time[4] = { 75 * SEC, 130 * SEC, 210 * SEC, 320 * SEC };
static const u8 pack_size[4] = { 20, 30, 44, 60 };
static const u16 cut_time[3] = { 45, 26, 12 };

static const char *const stage_news[STAGES] = {
    "", "A THIN HAZE HANGS OVER THE DUNES.", "THE SKY TURNS BLUE!", "THE FIRST CLOUDS. EVER.",
    "RAIN! THE FIRST RAIN ON KESSA!", "THE BASINS FILL. YOU HAVE LAKES.", "MOSS CREEPS OVER THE STONES.",
    "GRASS AND FLOWERS, ALL THE WAY ROUND.", "TREES! THE AIR SMELLS OF RAIN.", "YOU CAN BREATHE. HELMET OFF!"
};
static const char *const logs[5] = {
    "LOG 1: THE HULL IS GONE. WE WALK EAST.",
    "LOG 2: ORE FALLS FROM THE SKY AT NIGHT.",
    "LOG 3: THE WHOLE CAVE GLOWS. URANITE!",
    "LOG 4: IF ONLY SOMETHING GREW HERE...",
    "LOG 5: WHOEVER COMES NEXT: PLANT A TREE."
};

/* --- not saved --- */
static s16 vx, vy;
static u8 on_ground, facing, mining, step_t, menu_open, menu_sel, alarm_t, dead, repeat_t;
static u16 fuel, mine_t, msg_t, supply, demand, sec_t, storm_t, rain_on, meteors_left, meteor_gap;
static u16 anim, prompt_obj, shake_t;
static s32 cam_fx;                      /* camera, 24.8 fixed point */
static const char *goal;
static u16 shown[24];                   /* what the panel shows now */

u16 rnd(void)
{
    static u16 s = 0x1d2b;
    s ^= s << 7;
    s ^= s >> 9;
    s ^= s << 8;
    return s;
}

/* ------------------------------------------------------------------ */
/* helpers */

static u16 carried(void)
{
    u16 i, n = 0;
    for (i = 0; i < ITEMS; i++) n += g.item[i];
    return n;
}

static void say(const char *s, u16 colour, u16 secs)
{
    text_line(R_MSG, colour, s);
    msg_t = secs * SEC;
}

static u16 owned(u16 item) { return g.item[item] + g.store[item]; }

static u16 room_for(u16 item)
{
    u16 room = pack_size[g.gear[G_PACK]] - carried();
    /* supplies are never stowed, so they must not be able to fill the pack */
    if ((item == I_ICE || item == I_FOOD) && room > 9 - g.item[item]) room = 9 - g.item[item];
    return room;
}

static u16 take(u16 item, u16 n)        /* into the backpack; returns how many fit */
{
    u16 room = room_for(item);
    if (n > room) n = room;
    g.item[item] += n;
    return n;
}

static s32 px(void) { return whole(g.x); }

static u16 here_col(void)
{
    u16 c = (u16)(px() >> 4);
    return g.in_cave ? WORLD_COLS + (c & 63) : c & 255;
}

/* value lists indexed by stage, blended by progress towards the next one */
static u16 blend(const u16 *t, u16 s, u16 f)
{
    u16 a = t[s], b = t[s + 1 < STAGES ? s + 1 : s];
    return a + (((s32)((s16)b - (s16)a) * f) >> 8);
}

void sky_from_stage(u16 s, u16 f)
{
    static const u16 life[STAGES] = { 0, 150, 430, 560, 600, 640, 690, 730, 768, 768 };
    static const u16 clouds[STAGES] = { 0, 0, 24, 170, 235, 225, 205, 190, 180, 170 };
    static const u16 wet[STAGES] = { 0, 0, 0, 0, 20, 200, 256, 256, 256, 256 };
    static const u16 green[STAGES] = { 0, 0, 0, 0, 0, 30, 170, 256, 256, 256 };
    sky.life = blend(life, s, f);
    sky.clouds = blend(clouds, s, f);
    sky.wet = blend(wet, s, f);
    sky.green = blend(green, s, f);
}

static u16 stage_frac(void)
{
    u32 a = stage_at[g.stage], b = stage_at[g.stage + 1];
    if (g.stage >= STAGES - 1 || b <= a) return 0;
    if (g.units >= b) return 256;
    return (u16)(((g.units - a) << 8) / (b - a));
}

static void count_power(void)
{
    u16 i, k;
    supply = 6;                         /* the landing pod's own cells */
    demand = 0;
    for (i = 0; i < MAX_OBJ; i++) {
        if (!(objs[i].flags & 1) || objs[i].type >= T_ORE_IRON) continue;
        for (k = 0; k < 15; k++) {
            if (blueprints[k].type != objs[i].type) continue;
            if (blueprints[k].power > 0) supply += blueprints[k].power;
            else demand -= blueprints[k].power;
        }
    }
}

static u16 machines(void)
{
    u16 i, n = 0;
    for (i = 0; i < MAX_OBJ; i++) if ((objs[i].flags & 1) && objs[i].type < T_ORE_IRON) n++;
    return n;
}

/* ------------------------------------------------------------------ */
/* the panel */

static void draw_bars(u16 force)
{
    static const u8 col[4] = { C_CYAN, C_BLUE, C_GREEN, C_RED };
    static const char *const tag[4] = { "O2", S_DROP, S_APPLE, S_HEART };
    static const u8 at[4] = { 0, 10, 20, 30 }, ink[4] = { C_WHITE, C_CYAN, C_GREEN, C_RED };
    u16 v[4], i;
    v[0] = DIV16(MUL16(g.o2, 48), tank_time[g.gear[G_TANK]]);
    v[1] = DIV16(MUL16(g.water, 56), 1000);
    v[2] = DIV16(MUL16(g.food, 56), 1000);
    v[3] = DIV16(MUL16(g.health, 56), 1000);
    for (i = 0; i < 4; i++) {
        if (!force && shown[i] == v[i]) continue;
        shown[i] = v[i];
        if (force) text(R_BARS, at[i] + !!i, ink[i], tag[i]);
        panel_bar(at[i] + (i ? 2 : 3), 2, i ? 7 : 6, v[i], v[i] < 12 && (i != 3) ? C_ORANGE : col[i]);
        if (!force) return;             /* one bar per frame is plenty */
    }
}

static void draw_items(u16 force)
{
    u16 i, n = carried(), size = pack_size[g.gear[G_PACK]];
    for (i = 0; i < ITEMS; i++) {
        u16 own = owned(i);
        if (!force && shown[4 + i] == own) continue;
        shown[4 + i] = own;
        panel_icon(BLUEPRINTS + i, i * 4, 12, !own);
        number(R_INV, i * 4 + 2, own ? C_WHITE : C_LINE, own, 2);
        if (!force) return;
    }
    n = DIV16(MUL16(n, 15), size);              /* how full the backpack is */
    if (force || shown[14] != n) {
        shown[14] = n;
        panel_icon(PACK_ICON, 36, 12, 0);
        panel_gauge(38, 12, 15, n, n >= 15 ? C_RED : C_ORANGE);
    }
}

static void draw_status(u16 force)
{
    u16 bar = (stage_frac() * 9u) >> 5;         /* 0..72 */
    s16 e = (s16)supply - (s16)demand;
    if (force || shown[15] != g.stage) {
        shown[15] = g.stage;
        text(R_STAT, 1, C_YELLOW, "            ");
        text(R_STAT, 1, C_YELLOW, stage_names[g.stage]);
    }
    if (force || shown[16] != bar) {
        shown[16] = bar;
        panel_bar(14, 39, 9, g.stage == STAGES - 1 ? 72 : bar, C_YELLOW);
    }
    if (force || shown[17] != (u16)(g.units >> 1)) {
        shown[17] = (u16)(g.units >> 1);
        number(R_STAT, 24, C_WHITE, g.units, 6);
        if (force) text(R_STAT, 31, C_YELLOW, S_BOLT);
    }
    if (force || (s16)shown[18] != e) {
        char b[2] = { e < 0 ? '-' : '+', 0 };
        shown[18] = e;
        text(R_STAT, 32, e < 0 ? C_RED : C_GREEN, b);
        number(R_STAT, 33, e < 0 ? C_RED : C_GREEN, e < 0 ? -e : e, 3);
    }
}

static const char *next_goal(void)
{
    if (!g.has_built[0]) {
        if (owned(I_IRON) < 1 || owned(I_SILICA) < 2) return "GOAL: MINE IRON AND SILICA";
        return "GOAL: BUILD A SOLAR PANEL (PULL DOWN)";
    }
    if (!g.has_built[1]) return "GOAL: BUILD A DRILL (IRON, TITANIUM)";
    if (!g.has_built[2]) return "GOAL: BUILD A HEATER (NEEDS COBALT)";
    if (demand > supply) return "GOAL: MORE ENERGY! MACHINES RUN SLOW";
    if (g.stage < 1) return "GOAL: BUILD MORE DRILLS AND HEATERS";
    if (!g.has_built[3]) return "GOAL: BUILD AN ALGAE TANK";
    if (!g.gear[G_TANK]) return "GOAL: MAKE A BIGGER OXYGEN TANK";
    if (g.stage < 3) return "GOAL: THICKEN THE AIR UNTIL CLOUDS FORM";
    switch (g.stage < STAGES - 1 && !g.has_built[stage_need[g.stage + 1]] ? g.stage : 0) {
    case 3:
        if (!owned(I_URANITE) && !g.has_built[10]) return "GOAL: FIND URANITE IN THE CAVE, EAST";
        if (!g.has_built[10]) return "GOAL: BUILD A REACTOR";
        return "GOAL: BUILD A DEEP TAP TO MAKE IT RAIN";
    case 5: return "GOAL: GATHER SEEDS FOR A SPORE TOWER";
    case 6: return "GOAL: SUN FORGE. METEORS BRING IRIDIUM";
    case 7: return "GOAL: AN ARBORETUM, TO SEED THE FORESTS";
    }
    if (g.stage < 9) return "GOAL: BRING THE WHOLE PLANET TO LIFE";
    if (!g.has_built[14]) return "GOAL: BUILD THE ARK BEACON";
    return "KESSA IS ALIVE. STAY AS LONG AS YOU LIKE";
}

static u16 affordable(u16 b)
{
    u16 i;
    for (i = 0; i < 4; i++) if (owned(blueprints[b].cost[i][0]) < blueprints[b].cost[i][1]) return 0;
    return 1;
}

static u16 gear_full(u16 b)
{
    u8 t = blueprints[b].type;
    return t >= T_COUNT && g.gear[t - T_COUNT] >= gear_max[t - T_COUNT];
}

#define ROW1 48                         /* the slots; their icons are 4 lines lower */
#define ROW2 72
static void menu_icon(u16 b)
{
    u16 x = (b % 10) * 4 + 1, y = b < 10 ? ROW1 : ROW2;
    if (g.stage < blueprints[b].stage) {
        panel_icon(LOCK_ICON, x, y + 4, 0);
    } else panel_icon(b, x, y + 4, !affordable(b) || gear_full(b));
}

static void menu_mark(u16 b, u16 on)
{
    panel_slot((b % 10) * 4, b < 10 ? ROW1 : ROW2, on);
    menu_icon(b);
}

static void menu_info(void)
{
    const Blueprint *b = &blueprints[menu_sel];
    u16 i, locked = g.stage < b->stage;
    text_line(R_NAME, locked ? C_GREY : C_YELLOW, locked ? "?" : b->name);
    text_line(R_NOTE, C_GREY, "");
    panel_box(1, 120, 38, 16, C_WELL);
    text_line(R_COST, C_WHITE, "");
    panel_refresh(400);
    if (locked) {
        text_line(R_DESC, C_GREY, "NOT YET. THE PLANET MUST REACH:");
        text_line(R_COST, C_ORANGE, stage_names[b->stage]);
        return;
    }
    text_line(R_DESC, C_WHITE, b->desc);
    if (gear_full(menu_sel)) { text_line(R_COST, C_GREEN, "YOU HAVE THE BEST ONE"); return; }
    for (i = 0; i < 4 && b->cost[i][1]; i++) {
        u16 it = b->cost[i][0], x = 2 + i * 10, ok = owned(it) >= b->cost[i][1];
        panel_icon(BLUEPRINTS + it, x, 120, 0);
        number(R_COST, x + 2, ok ? C_GREEN : C_RED, owned(it), 2);
        text(R_COST, x + 4, C_GREY, "/");
        number(R_COST, x + 5, C_WHITE, b->cost[i][1], 1);
        text(R_NOTE, x, ok ? C_GREY : C_ORANGE, item_names[it]);
    }
}

static void menu_draw(void)
{
    u16 i;
    for (i = 0; i < BLUEPRINTS; i++) menu_icon(i);
    menu_mark(menu_sel, 1);
    text_line(R_HINT, C_LIGHT, "FIRE: BUILD    DOWN PAST THE END: CLOSE");
    menu_info();
}

static void panel_all(void)
{
    panel_layout(LAYOUT_GAME);
    draw_bars(1);
    draw_items(1);
    draw_status(1);
    goal = 0;
    msg_t = 0;
    prompt_obj = 0xfffe;
    panel_refresh(1000);
}

/* ------------------------------------------------------------------ */
/* building */

/* A machine now stands where this ore grew. Let it grow somewhere else, so that
 * the planet can never run out of anything. */
static void ore_moves(u8 type, u8 stage)
{
    u16 tries, ground, col, i;
    for (tries = 0; tries < 20; tries++) {
        col = find_site(rnd() >> 4 & 255, type, &ground);
        if (col == NONE || (col > 1 && col < 20)) continue;     /* not at the pod */
        i = obj_add(type, col, ground + 1);
        if (i == NONE) return;
        objs[i].flags = 0;
        objs[i].stage = stage;
        objs[i].state = 1;
        objs[i].timer = 60;
        return;
    }
}

static void clear_plants(u16 col, u16 w)
{
    u16 i;
    for (i = 0; i < MAX_OBJ; i++) {
        Obj *o = &objs[i];
        u16 k;
        if (o->type >= T_COUNT || o->col >= WORLD_COLS) continue;
        if (o->type < T_TUFT && !(o->type >= T_ORE_IRON && o->type <= T_ORE_SEED && (o->state || o->stage > g.stage))) continue;
        for (k = 0; k < thing_types[o->type].cols; k++)
            if (((o->col + k - col) & 255) < w) {
                u8 type = o->type, stage = o->stage;
                obj_remove(i);
                if (type < T_TUFT) ore_moves(type, stage);
                break;
            }
    }
}

static u16 build(u16 b)
{
    const Blueprint *bp = &blueprints[b];
    u16 i, ground = 0, col = 0;
    if (g.stage < bp->stage) { text_line(R_NOTE, C_ORANGE, "THE PLANET IS NOT READY FOR THIS"); fx_play(FX_ERROR); return 0; }
    if (gear_full(b)) { fx_play(FX_ERROR); return 0; }
    if (!affordable(b)) { text_line(R_HINT, C_RED, "YOU NEED MORE MATERIAL"); fx_play(FX_ERROR); return 0; }
    if (bp->type < T_COUNT) {
        if (g.in_cave) { text_line(R_HINT, C_RED, "NOT IN HERE. BUILD UNDER THE SKY."); fx_play(FX_ERROR); return 0; }
        if (machines() >= MAX_BUILT) { text_line(R_HINT, C_RED, "THE PLANET IS FULL OF MACHINES"); fx_play(FX_ERROR); return 0; }
        col = find_site(here_col(), bp->type, &ground);
        if (col == NONE) { text_line(R_HINT, C_RED, "NO LEVEL, FREE GROUND NEARBY"); fx_play(FX_ERROR); return 0; }
    }
    for (i = 0; i < 4; i++) {           /* pay from the backpack, then the pod */
        u8 it = bp->cost[i][0], n = bp->cost[i][1], p = g.item[it] < n ? g.item[it] : n;
        g.item[it] -= p;
        g.store[it] -= n - p;
    }
    if (bp->type < T_COUNT) {
        if ((i = obj_add(bp->type, col, ground)) != NONE) objs[i].timer = 40;
        clear_plants(col, thing_types[bp->type].cols);
        count_power();
        if (b == 14) g.won = 1;
    } else {
        u8 k = bp->type - T_COUNT;
        g.gear[k]++;
        if (k == G_TANK) g.o2 = tank_time[g.gear[G_TANK]];
    }
    if (g.has_built[b] < 255) g.has_built[b]++;
    fx_play(FX_BUILD);
    return 1;
}

static void menu_close(void)
{
    menu_open = 0;
    menu_mark(menu_sel, 0);
}

static void menu_frame(void)
{
    u16 old = menu_sel, go = 0;
    if (split > 96) { split -= 8; if (split < 96) split = 96; return; }
    if (repeat_t) repeat_t--;
    if (!(pad.left | pad.right)) repeat_t = 0;
    if (!repeat_t && (pad.left | pad.right)) { go = 1; repeat_t = 10; }
    if (go && pad.left && menu_sel % 10) menu_sel--;
    if (go && pad.right && menu_sel % 10 < 9) menu_sel++;
    if (pad.up_hit) { if (menu_sel >= 10) menu_sel -= 10; else { menu_close(); return; } }
    if (pad.down_hit) { if (menu_sel < 10) menu_sel += 10; else { menu_close(); return; } }
    if (pad.esc_hit) { menu_close(); return; }
    if (menu_sel != old) {
        menu_mark(old, 0);
        menu_mark(menu_sel, 1);
        text_line(R_HINT, C_LIGHT, "FIRE: BUILD    DOWN PAST THE END: CLOSE");
        menu_info();
        fx_play(FX_TICK);
    }
    if (pad.fire_hit && build(menu_sel)) {
        const Blueprint *b = &blueprints[menu_sel];
        menu_close();
        say(b->name, C_GREEN, 2);
        draw_items(1);
        draw_status(1);
    }
}

/* ------------------------------------------------------------------ */
/* moving between the surface and the cave */

/* The camera keeps fractions of a pixel, like the astronaut. At walking speed
 * both move the same whole number of pixels each frame, so nothing judders. */
static void camera(u16 snap)
{
    s32 t = g.x - FX(160) + (facing ? -FX(28) : FX(28));
    s16 d;
    if (g.in_cave) { if (t < FX(2)) t = FX(2); if (t > FX(1024 - 338)) t = FX(1024 - 338); }
    t -= cam_fx;
    if (snap) cam_fx += t;
    else {
        d = t > FX(100) ? FX(100) : t < -FX(100) ? -FX(100) : (s16)t;
        d = ((s32)d * 21) >> 8;
        if (d > FX(6)) d = FX(6);
        if (d < -FX(6)) d = -FX(6);
        cam_fx += d;
    }
    cam = whole(cam_fx);
}

static s16 man_x(void) { return (s16)whole(g.x - cam_fx); }     /* on the screen */

static void man_show(u16 picture)
{
    if (facing) picture += MAN_FRAMES;
    sprite_man(man_x() - 9, (s16)whole(g.y) - 31, picture, !dead);
}

/* Everything a new scene needs, sprites too, while the screen is still black. */
static void scene_set(void)
{
    sky.scene = g.in_cave ? SCENE_CAVE : SCENE_PLANET;
    if (g.in_cave) { sky.wet = 256; sky.storm = 0; sky.clouds = 0; }
    else sky_from_stage(g.stage, stage_frac());
    camera(1);
    field_reset();
    weather_frame(WX_NONE, 1);
    man_show(0);
}

static void use_door(void)
{
    fx_stop();
    scene_fade(1);
    if (!g.in_cave) {
        g.door_x = g.x;
        g.in_cave = 1;
        g.x = FX(4 * 16 + 40);
    } else {
        g.in_cave = 0;
        g.x = g.door_x;
    }
    vx = vy = 0;
    g.y = FX(ground_at(px()));
    if (g.in_cave) { sky.scene = SCENE_CAVE; g.y = FX(ground_at(px())); }
    else { sky.scene = SCENE_PLANET; g.y = FX(ground_at(px())); }
    storm_t = rain_on = 0;
    scene_set();
    scene_fade(0);
    prompt_obj = 0xfffe;
}

/* ------------------------------------------------------------------ */
/* using what is in front of you */

static u16 lake_here(void)
{
    return !g.in_cave && g.stage >= 5 && ground_at(px()) >= 176;
}

static u16 usable(void)                 /* object the fire button would act on */
{
    u16 c = here_col(), i;
    if ((i = obj_at(c, T_ORE_IRON, T_ORE_SEED)) != NONE && !objs[i].state) return i;
    if ((i = obj_at(c, T_DOOR, T_DOOR)) != NONE) return i;
    if ((i = obj_at(c, T_CRATE, T_CRATE)) != NONE) return i;
    if ((i = obj_at(c, T_CONDENSER, T_MINER)) != NONE && objs[i].state) return i;
    return NONE;
}

static void draw_prompt(void)
{
    u16 i = usable(), lake = lake_here(), id = i == NONE ? (lake ? 0xfffd : NONE) : i;
    const char *w;
    if (msg_t) { if (!--msg_t) { prompt_obj = 0xfffe; goal = 0; } return; }
    w = next_goal();
    if (id == prompt_obj && (id != NONE || w == goal)) return;
    prompt_obj = id;
    goal = w;
    if (id == NONE) { text_line(R_MSG, C_LIGHT, w); return; }
    if (id == 0xfffd) { text_line(R_MSG, C_CYAN, "FIRE: DRINK FROM THE LAKE"); return; }
    switch (objs[i].type) {
    case T_DOOR: text_line(R_MSG, C_CYAN, g.in_cave ? "FIRE: LEAVE THE CAVE" : "FIRE: ENTER THE CAVE"); break;
    case T_CRATE: text_line(R_MSG, C_CYAN, "FIRE: OPEN THE CRATE"); break;
    case T_MINER: text_line(R_MSG, C_CYAN, "FIRE: EMPTY THE ROBOT MINER"); break;
    case T_CONDENSER: text_line(R_MSG, C_CYAN, "FIRE: TAKE THE ICE"); break;
    case T_GROWER: text_line(R_MSG, C_CYAN, "FIRE: HARVEST"); break;
    default: {
        static char line[] = "HOLD FIRE: MINE          ";
        const char *n = item_names[objs[i].type - T_ORE_IRON];
        u16 k;
        for (k = 0; k < 9; k++) line[16 + k] = *n ? *n++ : 0;
        text_line(R_MSG, C_CYAN, line);
    } }
}

static void stock(u16 i, u16 item)
{
    u16 n = take(item, objs[i].state);
    if (!n) { say("YOU CARRY ENOUGH OF THAT", C_RED, 2); fx_play(FX_ERROR); return; }
    objs[i].state -= n;
    fx_play(FX_PICK);
}

static u16 lucky_ore(void)              /* what a robot miner digs up */
{
    static const u8 mix[16] = { I_IRON, I_IRON, I_SILICA, I_SILICA, I_TITANIUM, I_TITANIUM, I_COBALT, I_COBALT,
                                I_IRON, I_SILICA, I_TITANIUM, I_COBALT, I_URANITE, I_ICE, I_URANITE, I_IRIDIUM };
    return mix[rnd() >> 4 & 15];
}

static void use(void)
{
    u16 i = usable();
    mining = 0;
    if (i != NONE && objs[i].type >= T_ORE_IRON && objs[i].type <= T_ORE_SEED) {
        if (!room_for(objs[i].type - T_ORE_IRON)) {
            if (pad.fire_hit) {
                say(objs[i].type == T_ORE_ICE ? "YOU CARRY ENOUGH ICE" : "BACKPACK FULL. EMPTY IT AT THE POD", C_RED, 2);
                fx_play(FX_ERROR);
            }
            return;
        }
        mining = 1;
        facing = (s16)(objs[i].col * 16 + 16 - ((u16)px() & (g.in_cave ? 1023 : 4095))) < 0;
        if (g.in_cave) facing = (s16)((objs[i].col - WORLD_COLS) * 16 + 16 - (s16)px()) < 0;
        fx_loop(FX_LASER);
        if (++mine_t < cut_time[g.gear[G_CUTTER]]) return;
        mine_t = 0;
        fx_stop();
        take(objs[i].type - T_ORE_IRON, 1);
        fx_play(FX_PICK);
        prompt_obj = 0xfffe;
        if (++objs[i].timer < 3) return;                /* every rock holds three */
        if (objs[i].flags & 2) obj_remove(i);           /* fallen stars do not regrow */
        else {
            obj_dirty(i);
            objs[i].state = 1;
            objs[i].timer = 120 + (rnd() & 63);
        }
        return;
    }
    if (!pad.fire_hit) return;
    if (i == NONE) {
        if (lake_here() && g.water < 900) { g.water = 1000; fx_play(FX_DRINK); say("COLD, CLEAR WATER", C_CYAN, 2); }
        return;
    }
    switch (objs[i].type) {
    case T_DOOR: use_door(); break;
    case T_CRATE: {
        u16 col = objs[i].col, gy = objs[i].y + thing_types[T_CRATE].h - 1;
        obj_remove(i);
        i = obj_add(T_CRATE_OPEN, col, gy);
        if (i != NONE) objs[i].flags = 0;
        take(I_TITANIUM, 2);
        take(I_IRIDIUM, g.crates > 0);
        take(I_COBALT, 2);
        take(I_FOOD, 1);
        fx_play(FX_BUILD);
        say(logs[g.crates < 5 ? g.crates : 4], C_LIGHT, 6);
        g.crates++;
        break; }
    case T_MINER: {
        u16 n = 0;
        while (objs[i].state && take(lucky_ore(), 1)) { objs[i].state--; n = 1; }
        if (n) fx_play(FX_PICK); else { say("BACKPACK FULL. EMPTY IT AT THE POD", C_RED, 2); fx_play(FX_ERROR); }
        break; }
    case T_CONDENSER: stock(i, I_ICE); break;
    case T_GROWER: stock(i, I_FOOD); break;
    }
    if (msg_t < 10) prompt_obj = 0xfffe;
}

/* ------------------------------------------------------------------ */
/* the astronaut */

static void walk(void)
{
    static const s16 speed[3] = { 512, 640, 768 }, leap[3] = { -1080, -1200, -1330 };
    s16 top = speed[g.gear[G_BOOTS]], jet = 0;
    s32 nx;
    u16 gy;

    if (sky.storm > 128 && !rain_on) top -= 128;
    if (mining || menu_open) { vx = 0; }
    else if (pad.left) { vx -= 64; if (vx < -top) vx = -top; facing = 1; }
    else if (pad.right) { vx += 64; if (vx > top) vx = top; facing = 0; }
    else if (vx > 64) vx -= 64;
    else if (vx < -64) vx += 64;
    else vx = 0;

    if (vx) {
        nx = g.x + vx;
        gy = ground_at(whole(nx) + (vx > 0 ? 4 : -4));
        if (FX(gy) < g.y - FX(12)) vx = 0;      /* a wall */
        else g.x = nx;
    }

    gy = ground_at(px());
    if (on_ground) {
        fuel = 70;
        g.y = g.y < FX(gy) - FX(8) ? g.y : FX(gy);
        if (g.y < FX(gy)) on_ground = 0;
        if (!menu_open && !mining && pad.up_hit) { vy = leap[g.gear[G_BOOTS]]; on_ground = 0; }
    }
    if (!on_ground) {
        if (g.gear[G_JET] && pad.up && fuel && vy > -500) {
            vy -= 110;
            fuel--;
            jet = 1;
        }
        vy += 56;
        if (vy > 1400) vy = 1400;
        g.y += vy;
        if (g.y < FX(92)) { g.y = FX(92); if (vy < 0) vy = 0; }
        if (g.y >= FX(gy)) { g.y = FX(gy); vy = 0; on_ground = 1; fx_soft(FX_STEP); }
    }
    if (jet) fx_loop(FX_JET);
    else if (!mining) { if (storm_t && !rain_on) fx_loop(FX_WIND); else if (storm_t) fx_loop(FX_RAIN); else fx_stop(); }

    /* pick the picture */
    {
        u16 f;
        anim++;
        if (mining) f = 11 + (anim >> 2 & 1);
        else if (jet) f = 9 + (anim >> 1 & 1);
        else if (!on_ground) f = 8;
        else if (vx) {
            u16 st = MOD16((u32)(anim >> 2), 6);
            f = 2 + st;
            if ((st == 1 || st == 4) && step_t != st) fx_soft(FX_STEP);
            step_t = st;
        } else f = anim >> 5 & 1;
        camera(0);                      /* first, so that both match */
        man_show(f);
    }
}

static void die(void)
{
    u16 i;
    fx_stop();
    fx_play(FX_BOOM);
    say("EVERYTHING GOES DARK...", C_RED, 3);
    panel_refresh(100);
    dead = 1;
    scene_fade(1);
    for (i = 0; i < 50; i++) wait_vbl();
    for (i = 0; i < I_FOOD; i++) g.item[i] -= g.item[i] >> 1;
    g.in_cave = 0;
    sky.scene = SCENE_PLANET;
    g.x = FX(START_X);
    g.y = FX(ground_at(START_X));
    g.o2 = tank_time[g.gear[G_TANK]];
    g.water = g.food = 600;
    g.health = 700;
    vx = vy = 0;
    storm_t = 0;
    sky.storm = 0;
    dead = 0;
    scene_set();
    scene_fade(0);
    say("THE POD FOUND YOU. HALF YOUR LOAD LOST.", C_ORANGE, 5);
}

static void vitals(void)
{
    u16 c = here_col(), max = tank_time[g.gear[G_TANK]], base;
    static u8 slow, near;
    if (!(slow & 7)) {
        near = 0;                       /* at the door counts too */
        for (max = 0; max < 3 && !g.in_cave && !near; max++)
            near = obj_at((c + max - 1) & 255, T_POD, T_POD) != NONE || obj_at((c + max - 1) & 255, T_HABITAT, T_HABITAT) != NONE;
        max = tank_time[g.gear[G_TANK]];
    }
    base = near;
    if (base && !(slow & 3)) {          /* ore goes into the pod by itself */
        static u16 it;
        u16 k;
        for (k = 0; k < ITEMS; k++) {
            if (++it >= ITEMS) it = 0;
            if (it == I_ICE || it == I_FOOD || !g.item[it] || g.store[it] >= 90) continue;
            g.item[it]--;
            g.store[it]++;
            break;
        }
    }
    slow++;
    if (base || g.stage >= 9) {
        g.o2 = g.o2 + 24 > max ? max : g.o2 + 24;
    } else if (g.o2) {
        if (g.stage < 8 || (slow & 1)) g.o2--;
        if (sky.storm > 128 && !rain_on && (slow & 1) && g.o2) g.o2--;
    }
    if (!(slow & 15)) { if (g.water) g.water--; }       /* about 5 minutes */
    if ((slow & 31) == 7) { if (g.food) g.food--; }     /* about 10 */
    if (g.water < 350 && g.item[I_ICE]) {
        g.item[I_ICE]--;
        g.water += 450;
        fx_play(FX_DRINK);
        say("YOU MELT SOME ICE AND DRINK", C_CYAN, 2);
    }
    if (g.food < 350 && g.item[I_FOOD]) {
        g.item[I_FOOD]--;
        g.food += 550;
        fx_play(FX_DRINK);
        say("YOU EAT SOMETHING", C_GREEN, 2);
    }
    if (!g.o2) g.health = g.health > 3 ? g.health - 3 : 0;
    else if (!g.water || !g.food) { if (!(slow & 3) && g.health) g.health--; }
    else if (g.health < 1000 && !(slow & 7)) g.health += base ? 6 : 1;
    if (g.health > 1000) g.health = 1000;

    if (alarm_t) alarm_t--;
    if (g.o2 < max >> 2 && !base && !alarm_t && g.stage < 9) {
        fx_play(FX_ALARM);
        alarm_t = 100;
        if (!msg_t) say("OXYGEN LOW! BACK TO THE POD!", C_RED, 1);
    }
    if (!g.water && !msg_t) say("YOU NEED WATER. FIND ICE.", C_RED, 1);
    if (!g.food && !msg_t) say("YOU NEED FOOD. LOOK FOR CRATES.", C_RED, 1);
    if (!g.health) die();
}

/* ------------------------------------------------------------------ */
/* once a second: the planet */

static u16 gain;

/* The list of things is walked in slices, one per frame, so that the second
 * hand never costs a frame. n: frames since the second began. */
static void machines_work(u16 n)
{
    u16 i = n * 8, end = i + 8;
    for (; i < end && i < MAX_OBJ; i++) {
        Obj *o = &objs[i];
        if (o->type >= T_COUNT) continue;
        if (o->type >= T_ORE_IRON) {
            if (o->state && o->type <= T_ORE_SEED && !--o->timer) { o->state = 0; obj_dirty(i); }
            continue;
        }
        if (!(o->flags & 1)) continue;
        switch (o->type) {
        case T_DRILL: gain += 3; break;
        case T_HEATER: gain += 4; break;
        case T_ALGAE: gain += 9; break;
        case T_SPORE: gain += 70; break;
        case T_TAP: gain += 40; break;
        case T_FORGE: gain += 65; break;
        case T_ARBORETUM: gain += 160; break;
        case T_CONDENSER: case T_GROWER: case T_MINER:
            if (o->state < 5 && !--o->timer) { o->state++; o->timer = o->type == T_MINER ? 14 : o->type == T_GROWER ? 60 : 30; }
            break;
        }
    }
}

static void planet(void)
{
    u16 k, eff = 256;

    g.seconds++;
    if (demand > supply) eff = DIV16((u32)supply << 8, demand);
    g.units += MUL16(gain, eff) >> 8;
    gain = 0;
    if (g.units > 600000) g.units = 600000;

    if (g.stage < STAGES - 1 && g.units >= stage_at[g.stage + 1] && !g.has_built[stage_need[g.stage + 1]])
        if (stage_need[g.stage + 1]) g.units = stage_at[g.stage + 1] - 1;   /* held up */

    if (g.stage < STAGES - 1 && g.units >= stage_at[g.stage + 1]) {
        g.stage++;
        grown = g.stage;
        for (k = 0; k < 256; k += 16) field_dirty(k, 16);
        say(stage_news[g.stage], C_YELLOW, 6);
        fx_play(FX_STAGE);
        if (g.stage == 4) { storm_t = 50 * SEC; rain_on = 1; }
        music_layers(g.stage >= 6 ? 15 : g.stage >= 2 ? 7 : 3);
    }
    if (!g.in_cave) sky_from_stage(g.stage, stage_frac());

    /* weather and falling stars */
    if (g.in_cave || storm_t || meteors_left) return;
    if (g.event_in) { g.event_in--; return; }
    g.event_in = 45 + (rnd() & 63);
    k = rnd() >> 3 & 7;
    if (g.stage >= 4 && k < 4) {
        storm_t = 35 * SEC;
        rain_on = 1;
        say("RAIN", C_CYAN, 2);
    } else if (g.stage < 4 && k < 3) {
        storm_t = 30 * SEC;
        rain_on = 0;
        say("A DUST STORM! IT EATS YOUR OXYGEN", C_ORANGE, 3);
    } else {
        meteors_left = 4 + (rnd() & 3);
        meteor_gap = 50;
        say("METEORS! WATCH THE SKY", C_ORANGE, 3);
    }
}

static void events(void)
{
    u16 want = 0, m;
    static u8 bolt;

    if (storm_t) {
        storm_t--;
        want = storm_t > 300 ? 240 : 0;
        if (rain_on && g.stage >= 4 && !(rnd() & 0x1ff) && !bolt) { flash(7); bolt = 60; }
        if (bolt && !--bolt) fx_play(FX_BOOM);
    }
    if (frames & 1) {                   /* slowly: the sky is recoloured in strips */
        if (sky.storm < want) sky.storm++;
        else if (sky.storm > want) sky.storm--;
    }

    m = meteor_frame();
    if (m == 2) {
        s32 d = meteor_x - px();
        u16 ground, col, fallen = 0;
        fx_play(FX_BOOM);
        for (col = 0; col < MAX_OBJ; col++) if (objs[col].type < T_COUNT && (objs[col].flags & 2)) fallen++;
        shake_t = 14;
        if (d < 0) d = -d;
        if (d < 26) { g.health = g.health > 300 ? g.health - 300 : 0; say("DIRECT HIT!", C_RED, 2); }
        col = find_site((u16)(meteor_x >> 4) & 255, T_ORE_IRIDIUM, &ground);
        if (col != NONE && fallen < 7) {
            u16 i;
            clear_plants(col, 2);
            i = obj_add((rnd() & 0x30) ? T_ORE_IRIDIUM : T_ORE_COBALT, col, ground + 1);
            if (i != NONE) objs[i].flags = 2;
        }
    } else if (!m && meteors_left && !g.in_cave) {
        if (meteor_gap) meteor_gap--;
        else {
            s32 x = cam + 30 + (rnd() % 260);
            meteors_left--;
            meteor_gap = 30 + (rnd() & 31);
            meteor_start(x, ground_at(x));
        }
    }
    shake = shake_t ? (shake_t-- & 2 ? 2 : -2) : 0;

    /* sprites 2 and 3 */
    if (mining) beam_show(man_x() + (facing ? -23 : 7), (s16)whole(g.y) - 15, facing);
    {
        u16 k = WX_NONE, both = !mining && !m;
        if (g.in_cave) k = WX_FLIES;
        else if (sky.storm > 50) k = rain_on ? WX_RAIN : WX_DUST;
        else if (g.stage >= 6 && sky.tod > 140 && sky.tod < 215) k = WX_FLIES;
        else if (g.stage >= 7 && sky.tod < 120) k = WX_BIRDS;
        weather_frame(k, both);
    }
}

/* ------------------------------------------------------------------ */

void game_new(void)
{
    u16 i;
    u8 *p = (u8 *)&g;
    for (i = 0; i < sizeof g; i++) p[i] = 0;
    world_reset();
    g.x = FX(START_X);
    g.y = FX(height_map[176]);
    g.o2 = tank_time[0];
    g.water = g.food = 800;
    g.health = 1000;
    g.item[I_FOOD] = 2;
    g.item[I_ICE] = 1;
    g.event_in = 100;
    g.tod = 20;
    i = obj_add(T_POD, 7, height_map[7 * 16]);
    objs[i].flags = 0;
}

void game_enter(void)
{
    vx = vy = 0;
    on_ground = 1;
    facing = mining = menu_open = dead = 0;
    menu_sel = 0;
    storm_t = rain_on = meteors_left = shake_t = mine_t = 0;
    sec_t = 0;
    grown = g.stage;
    split = FIELD_H;
    sky.tod = g.tod;
    sky.storm = 0;
    lamp = 0xfa2;
    count_power();
    panel_all();
    scene_set();
    music_layers(g.stage >= 6 ? 15 : g.stage >= 2 ? 7 : 3);
}

u16 game_frame(void)
{
    static const u16 glow[16] = { 0xfa2, 0xfa2, 0xfb3, 0xfb4, 0xfc5, 0xfc6, 0xfd7, 0xfd7, 0xfc6, 0xfc5, 0xfb4, 0xfb3, 0xfa2, 0xf92, 0xf91, 0xf92 };
    u16 was_won = g.won;
    pad_read();

    if (menu_open) {
        menu_frame();
        sprite_man(-50, 0, 0, split > 200);
        sprite_fx(0, 0);
        sprite_fx(1, 0);
        fx_stop();
    } else {
        if (split < FIELD_H) { split += 8; if (split > FIELD_H) split = FIELD_H; }
        if (pad.down_hit && on_ground && split == FIELD_H) {
            menu_open = 1;
            mining = 0;
            menu_draw();
            fx_play(FX_TICK);
        }
        if (pad.fire && on_ground) use(); else { mining = 0; mine_t = 0; }
        MARK(2);
        walk();
        MARK(3);
        events();
        MARK(4);
        vitals();
        machines_work(sec_t);
        if (++sec_t >= SEC) { sec_t = 0; planet(); }
        MARK(5);
        if (++g.tod_frac >= 56) { g.tod_frac = 0; g.tod++; sky.tod = g.tod; }
        anim_step();
        MARK(6);
        if (msg_t || !(frames & 3)) draw_prompt();
        MARK(7);
    }
    switch (frames & 3) {
    case 0: draw_bars(0); break;
    case 2: draw_items(0); break;
    case 3: if (!(frames & 4)) draw_status(0); break;
    }
    lamp = glow[frames >> 3 & 15];
    return g.won && !was_won;
}
