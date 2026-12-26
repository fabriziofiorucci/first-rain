/* panel.c - the 16-colour panel under the playfield.
 *
 * Text goes into a grid of letters first. panel_refresh() then draws only the
 * letters that changed, as many as the frame has time for.
 */
#include "hw.h"
#include "video.h"
#include "panel.h"
#include "assets.h"

#define PLANE ((u32)PANEL_STRIDE * PANEL_H)
#define ROWS 16

/* the same numbers are in tools/panel.py, which shades these lines */
static const u8 rows_game[ROWS] = { 2, 17, 30, 38, 99, 110, 125, 138, 151, 0 };
static const u8 rows_page[ROWS] = { 3, 13, 23, 33, 43, 53, 63, 73, 83, 93, 103, 113, 123, 133, 143, 0 };
static const u8 paper_game[ROWS] = { C_BG, C_WELL, C_BLACK, C_BG, C_WELL, C_WELL, C_WELL, C_WELL, C_BG, 0 };
static const u8 *row_y = rows_game;
static u8 game_rows;
static u16 want[ROWS][40], have[ROWS][40];      /* letter | colour << 8 */
static u8 dirty[ROWS];

void panel_box(u16 x8, u16 y, u16 w8, u16 h, u16 colour)
{
    u16 p, i;
    u8 *base = panel_bits + y * PANEL_STRIDE + x8;
    for (p = 0; p < 4; p++, base += PLANE) {
        u8 v = colour >> p & 1 ? 0xff : 0, *d = base;
        u16 n = h;
        while (n--) {
            for (i = 0; i < w8; i++) d[i] = v;
            d += PANEL_STRIDE;
        }
    }
}

void panel_bar(u16 x8, u16 y, u16 w8, u16 px, u16 colour)
{
    u16 p, i, n;
    u8 *base = panel_bits + y * PANEL_STRIDE + x8;
    for (p = 0; p < 4; p++, base += PLANE) {
        u8 on = colour >> p & 1 ? 0xff : 0, off = C_WELL >> p & 1 ? 0xff : 0;
        u8 lit = C_WHITE >> p & 1 ? 0xff : 0;
        for (i = 0; i < w8; i++) {
            s16 left = (s16)px - (s16)(i * 8);
            u8 m = left >= 8 ? 0xff : left <= 0 ? 0 : (u8)(0xff00 >> left);
            u8 v = (on & m) | (off & ~m), top = i ? v : v, *d = base + i;
            if (m) top = (lit & m) | (off & ~m);
            for (n = 0; n < 6; n++, d += PANEL_STRIDE) *d = n == 1 ? top : v;
        }
    }
}

void panel_gauge(u16 x8, u16 y, u16 h, u16 px, u16 colour)
{
    u16 p, i;
    u8 *base = panel_bits + y * PANEL_STRIDE + x8;
    for (p = 0; p < 4; p++, base += PLANE) {
        u8 on = colour >> p & 1 ? 0x7e : 0, off = C_WELL >> p & 1 ? 0x7e : 0;
        u8 rim = C_BLACK >> p & 1 ? 0x81 : 0, *d = base;
        for (i = h; i; i--, d += PANEL_STRIDE) *d = rim | (i <= px ? (i & 1 ? on : off) : off);
    }
}

static void tile(u16 id, u8 *d)
{
    const u8 *s = (const u8 *)tiles_panel + (id << 5);
    u16 p, i;
    for (p = 0; p < 4; p++, d += PLANE - 8 * PANEL_STRIDE)
        for (i = 0; i < 8; i++, d += PANEL_STRIDE) *d = *s++;
}

static void tile_rows(const u8 *map, u16 x8, u16 y, u16 w, u16 h)
{
    u8 *d = panel_bits + y * PANEL_STRIDE + x8;
    u16 i;
    for (; h; h--, d += 8 * PANEL_STRIDE - w)
        for (i = 0; i < w; i++) tile(*map++, d++);
}

void panel_slot(u16 x8, u16 y, u16 on)
{
    tile_rows(maps_panel + 1600 + (on ? 12 : 0), x8, y, 4, 3);
}

void panel_icon(u16 id, u16 x8, u16 y, u16 dim)       /* any byte position */
{
    const u8 *s = (const u8 *)icons + id * 128;
    u8 *base = panel_bits + y * PANEL_STRIDE + x8;
    u16 p, i;
    for (p = 0; p < 4; p++, base += PLANE) {
        u8 *d = base, bg = C_WELL >> p & 1 ? 0xff : 0, m = 0xff;
        if (dim) m = 0xaa;
        for (i = 0; i < 16; i++, d += PANEL_STRIDE) {
            d[0] = (*s++ & m) | (bg & ~m);
            d[1] = (*s++ & m) | (bg & ~m);
            if (dim) m = ~m;
        }
    }
}

void panel_layout(u16 layout)
{
    u16 r, c;
    game_rows = layout == LAYOUT_GAME;
    row_y = game_rows ? rows_game : rows_page;
    tile_rows(maps_panel + (game_rows ? 0 : 800), 0, 0, 40, 20);
    panel_copper(game_rows ? copper_game : copper_page);
    for (r = 0; r < ROWS; r++) {
        dirty[r] = 0;
        for (c = 0; c < 40; c++) want[r][c] = have[r][c] = ' ';
    }
}

void text(u16 row, u16 col, u16 colour, const char *s)
{
    u16 *w = want[row] + col;
    dirty[row] = 1;
    colour <<= 8;
    while (*s && col++ < 40) *w++ = *s == ' ' ? ' ' : (u16)(colour | (u8)*s), s++;
}

void text_line(u16 row, u16 colour, const char *s)
{
    u16 n = 0, i;
    while (s[n]) n++;
    for (i = 0; i < 40; i++) want[row][i] = ' ';
    text(row, n < 40 ? (40 - n) >> 1 : 0, colour, s);
}

void number(u16 row, u16 col, u16 colour, u32 n, u16 width)
{
    char b[12];
    b[width] = 0;
    while (width--) {
        u32 q;
        if (n > 655359) n = 655359;             /* so that one DIVU will do */
        q = divu(n, 10);
        b[width] = '0' + (u16)(q >> 16);
        n = (u16)q;
        if (!n) break;
    }
    while (width-- && width < 12) b[width] = ' ';
    text(row, col, colour, b);
}

static void letter(u16 row, u16 col, u16 v)
{
    const u8 *g = font + ((v & 0xff) - 32) * 16;       /* ink, then all but shadow */
    u8 *d = panel_bits + row_y[row] * PANEL_STRIDE + col;
    u16 p, y, c = v >> 8, back = game_rows ? paper_game[row] : C_WELL;
    for (p = 0; p < 4; p++, d += PLANE) {
        u8 ink = c >> p & 1 ? 0xff : 0, paper = back >> p & 1 ? 0xff : 0, *q = d;
        u8 fall = C_BLACK >> p & 1 ? 0xff : 0;
        for (y = 0; y < 8; y++, q += PANEL_STRIDE) {
            u8 i = g[y], s = ~g[y + 8];
            *q = (i & ink) | (s & fall) | (~(i | s) & paper);
        }
    }
}

void panel_refresh(u16 budget)
{
    u16 r, c, left = budget + 1;
    for (r = 0; r < ROWS; r++) {
        if (!dirty[r]) continue;
        for (c = 0; c < 40; c++) {
            if (want[r][c] == have[r][c]) continue;
            if (budget ? !--left : raster() > 265) return;
            have[r][c] = want[r][c];
            letter(r, c, have[r][c]);
        }
        dirty[r] = 0;
    }
}
