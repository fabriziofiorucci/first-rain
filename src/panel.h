#ifndef PANEL_H_
#define PANEL_H_
#include "types.h"

/* text rows of the two panel layouts */
enum { R_BARS, R_INV, R_MSG, R_STAT, R_NAME, R_DESC, R_COST, R_NOTE, R_HINT };
enum { LAYOUT_GAME, LAYOUT_PAGE };

/* little pictures in the font */
#define S_DROP "["
#define S_APPLE "\\"
#define S_HEART "]"
#define S_BOLT "^"

/* panel colours */
enum { C_BG, C_BLACK, C_WELL, C_LINE, C_GREY, C_WHITE, C_CYAN, C_BLUE, C_GREEN,
       C_RED, C_ORANGE, C_YELLOW, C_RUST, C_PURPLE, C_TEAL, C_LIGHT };

void panel_layout(u16 layout);                  /* clear and choose text rows */
void text(u16 row, u16 col, u16 colour, const char *s);
void text_line(u16 row, u16 colour, const char *s);     /* centred, clears the rest */
void number(u16 row, u16 col, u16 colour, u32 n, u16 width);
void panel_refresh(u16 budget);                 /* draw up to n changed letters, */
                                                /* or 0: what fits in this frame */
void panel_box(u16 x8, u16 y, u16 w8, u16 h, u16 colour);
void panel_bar(u16 x8, u16 y, u16 w8, u16 px, u16 colour);
void panel_gauge(u16 x8, u16 y, u16 h, u16 px, u16 colour);      /* upright */
void panel_slot(u16 x8, u16 y, u16 on);         /* a frame in the build menu */
void panel_icon(u16 id, u16 x8, u16 y, u16 dim);
#endif
