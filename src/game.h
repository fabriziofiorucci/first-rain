#ifndef GAME_H
#define GAME_H
#include "types.h"
#include "world.h"

#define SEC 50                  /* frames */
#define STAGES 10

enum { I_IRON, I_SILICA, I_ICE, I_COBALT, I_TITANIUM, I_URANITE, I_IRIDIUM, I_SEED, I_FOOD, ITEMS };
enum { G_TANK, G_PACK, G_BOOTS, G_JET, G_CUTTER, GEAR };
enum { U_NONE, U_PRESSURE, U_HEAT, U_OXYGEN, U_LIFE };

typedef struct {
    const char *name, *desc;
    u8 type;                    /* machine to place, or T_COUNT + gear index */
    s8 power;                   /* > 0 makes energy, < 0 uses it */
    u8 stage;                   /* planet stage that unlocks it */
    u8 kind;                    /* what it adds to the planet */
    u16 rate;                   /* ... per second */
    u8 cost[4][2];              /* item, amount */
} Blueprint;

#define BLUEPRINTS 20
extern const Blueprint blueprints[BLUEPRINTS];
extern const char *const item_names[ITEMS];
extern const char *const stage_names[STAGES];

/* Everything a saved game must contain, apart from objs[]. */
typedef struct {
    u32 magic;
    s32 x;                      /* feet, world pixels << 8 */
    s32 y;
    s32 door_x;                 /* where to come back from the cave */
    u32 units;                  /* the planet's life, all kinds together */
    u32 seconds;
    u16 o2, water, food, health;
    u16 event_in;
    u8 item[ITEMS];
    u8 gear[GEAR];
    u8 stage, in_cave, tod, won, tod_frac, crates;
    u8 has_built[BLUEPRINTS];
    u8 store[ITEMS];            /* ore stowed at the pod; building uses it too */
    u8 pad;
} Game;
extern Game g;

/* controls, sampled once per frame */
typedef struct { u8 left, right, up, down, fire, fire_hit, up_hit, down_hit, esc_hit; } Pad;
extern Pad pad;
extern volatile u8 keys[128];
extern volatile u8 last_key;
extern volatile u16 frames;

void game_new(void);
void game_enter(void);          /* set up scene and panel for g */
u16  game_frame(void);          /* returns 1 when the beacon has been lit */
void sky_from_stage(u16 stage, u16 frac);
u16  rnd(void);
void pad_read(void);

/* fx.c */
enum { WX_NONE, WX_RAIN, WX_DUST, WX_BIRDS, WX_FLIES };
void weather_frame(u16 kind, u16 both);
void meteor_start(s32 x, s16 ground);
u16  meteor_frame(void);        /* 0 idle, 1 flying, 2 just hit */
extern s32 meteor_x;
void beam_show(s16 x, s16 y, u16 left);

/* disk.c */
u16 disk_save(void);
u16 disk_load(void);
#endif
