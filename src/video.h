#ifndef VIDEO_H
#define VIDEO_H
#include "types.h"
#include "config.h"

enum { SCENE_PLANET, SCENE_CAVE, SCENE_TITLE };

/* What the sky should look like. The game sets these, video.c turns them into
 * colours a few raster lines at a time. */
typedef struct {
    u8 scene;
    u8 tod;             /* time of day: 0 morning, 115 dusk, 180 night, 230 dawn */
    u16 life;           /* 0..768: barren, haze, blue sky, lush */
    u16 green;          /* 0..256: soil turns to grass */
    u16 clouds;         /* 0..256 */
    u16 wet;            /* 0..256: desert turns to lake */
    u16 storm;          /* 0..256: dust in the air, or rain clouds */
    u16 dark;           /* faded to black */
} Sky;
extern Sky sky;

void panel_copper(const u16 *lines);     /* new colours for the panel's lines */
extern s32 cam;                 /* left edge of the view, in world pixels */
extern u16 split;               /* playfield lines shown above the panel */
extern u8 panel_bits[];

void video_init(void);
void video_frame(void);         /* once per frame, right after vertical blank */
void sky_all(void);             /* recompute every colour now */
void sky_idle(void);            /* spend the rest of the frame on colours */
void flash(u16 n);              /* lightning, n frames */
void field_reset(void);         /* redraw all columns */
void field_step(void);          /* draw what scrolled in or changed */
void field_dirty(s32 col, u16 n);
void compose(u16 world_col, u16 slot);  /* world.c */

void scene_fade(u16 dark);              /* the whole scene to black, or back */
extern u32 track_buffer[];              /* 13 KB of chip RAM, in use only while saving or loading */
void sprite_man(s16 x, s16 y, u16 frame, u16 show);
void sprite_fx(u16 which, const u16 *data);     /* sprites 2 and 3 */
void wait_vbl(void);
extern u16 lamp;                /* accent colour, pulsed by the game */
extern s16 shake;
#endif
