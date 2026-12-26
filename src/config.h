/* config.h - sizes shared by C and assembler. */
#ifndef CONFIG_H
#define CONFIG_H
#define FIELD_H     208         /* playfield lines above the panel */
#define FIELD_TOP   44          /* first display line on a PAL screen */
#define RING_COLS   22          /* 21 fetched columns + 1 being prepared */
#define RING_STRIDE (RING_COLS * 2 * 2)     /* the ring is stored twice */
#define BG_STRIDE   108
#define BG_CLOUDS   56          /* backdrop rows: clouds, mountains, floor */
#define BG_HORIZON  124
#define BG_ROWS     184
#define PANEL_H     160
#define PANEL_STRIDE 40
#define WORLD_COLS  256         /* columns round the planet */
#define CAVE_COLS   64          /* columns of cave, stored after them */
#endif
