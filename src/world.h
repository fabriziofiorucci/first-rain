#ifndef WORLD_H
#define WORLD_H
#include "types.h"
#include "assets.h"

#define MAX_OBJ     340
#define MAX_BUILT   60
#define NONE        0xffff

typedef struct {
    u8 type;                    /* T_... ; T_COUNT = free entry */
    u8 state;                   /* ore: 1 = mined out; producers: items in stock */
    u8 stage;                   /* plants: life stage at which they appear */
    u8 flags;                   /* 1 = built by the player, 2 = fell from the sky */
    s16 y;                      /* top line */
    u16 col;                    /* first 16-pixel column */
    u16 timer;                  /* seconds until regrown / next item */
    u16 next;                   /* chain of objects starting in the same column */
} Obj;

extern Obj objs[MAX_OBJ];
extern u8 grown;                /* plants up to this stage are drawn */

void world_reset(void);
void world_relink(void);        /* rebuild the column index after loading */
u16  obj_add(u8 type, u16 col, u16 ground);     /* returns index or NONE */
void obj_remove(u16 i);
void obj_dirty(u16 i);
u16  ground_at(s32 x);          /* x in world pixels; cave starts at 4096 */
u16  obj_at(u16 col, u8 from, u8 to);           /* object of a type range covering col */
u16  find_site(u16 col, u8 type, u16 *ground);  /* flat free place near col */
void anim_step(void);           /* keep machines on screen moving */
#endif
