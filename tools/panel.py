"""Everything drawn on the 16-colour panel, the font, and the title logo."""
import numpy as np

import things
from pix import Pic, rgb4

# 0 is the console's metal, 1 black, 2 the dark glass of the displays. Their
# order must match the C_ names in src/panel.h.
PANEL = [0x334, 0x001, 0x113, 0x557, 0x88a, 0xeef, 0x4df, 0x37f,
         0x5c4, 0xe33, 0xf82, 0xfd4, 0x843, 0xa5e, 0x265, 0xbbd]

# The font: 7 x 7 letters with two-pixel stems, '#' set. After 'Z' come little
# pictures for the gauges: [ drop, \\ apple, ] heart, ^ lightning, _ planet.
FONT = {
    "!": "..##... ..##... ..##... ..##... ....... ..##... ..##...",
    "'": "..##... ..##... .##.... ....... ....... ....... .......",
    "(": "...##.. ..##... .##.... .##.... .##.... ..##... ...##..",
    ")": ".##.... ..##... ...##.. ...##.. ...##.. ..##... .##....",
    "+": "....... ..##... ..##... ######. ..##... ..##... .......",
    ",": "....... ....... ....... ....... ..##... ..##... .##....",
    "-": "....... ....... ....... ######. ....... ....... .......",
    ".": "....... ....... ....... ....... ....... ..##... ..##...",
    "/": ".....## ....##. ...##.. ..##... .##.... ##..... #......",
    ":": "....... ..##... ..##... ....... ..##... ..##... .......",
    "0": ".#####. ##...## ##..### ##.#.## ###..## ##...## .#####.",
    "1": "..##... .###... ..##... ..##... ..##... ..##... .#####.",
    "2": "######. .....## .....## .#####. ##..... ##..... #######",
    "3": "######. .....## .....## ..####. .....## .....## ######.",
    "4": "##...## ##...## ##...## .###### .....## .....## .....##",
    "5": "####### ##..... ##..... ######. .....## .....## ######.",
    "6": ".#####. ##..... ##..... ######. ##...## ##...## .#####.",
    "7": "####### .....## ....##. ...##.. ..##... ..##... ..##...",
    "8": ".#####. ##...## ##...## .#####. ##...## ##...## .#####.",
    "9": ".#####. ##...## ##...## .###### .....## .....## .#####.",
    "?": ".#####. ##...## .....## ...###. ..##... ....... ..##...",
    "A": "..###.. .##.##. ##...## ##...## ####### ##...## ##...##",
    "B": "######. ##...## ##...## ######. ##...## ##...## ######.",
    "C": ".#####. ##...## ##..... ##..... ##..... ##...## .#####.",
    "D": "#####.. ##..##. ##...## ##...## ##...## ##..##. #####..",
    "E": "####### ##..... ##..... #####.. ##..... ##..... #######",
    "F": "####### ##..... ##..... #####.. ##..... ##..... ##.....",
    "G": ".#####. ##...## ##..... ##.#### ##...## ##...## .######",
    "H": "##...## ##...## ##...## ####### ##...## ##...## ##...##",
    "I": ".####.. ..##... ..##... ..##... ..##... ..##... .####..",
    "J": ".....## .....## .....## .....## ##...## ##...## .#####.",
    "K": "##...## ##..##. ##.##.. ####... ##.##.. ##..##. ##...##",
    "L": "##..... ##..... ##..... ##..... ##..... ##..... #######",
    "M": "##...## ###.### ####### ##.#.## ##...## ##...## ##...##",
    "N": "##...## ###..## ####.## ##.#### ##..### ##...## ##...##",
    "O": ".#####. ##...## ##...## ##...## ##...## ##...## .#####.",
    "P": "######. ##...## ##...## ######. ##..... ##..... ##.....",
    "Q": ".#####. ##...## ##...## ##...## ##.#.## ##..##. .###.##",
    "R": "######. ##...## ##...## ######. ##.##.. ##..##. ##...##",
    "S": ".###### ##..... ##..... .#####. .....## .....## ######.",
    "T": "######. ..##... ..##... ..##... ..##... ..##... ..##...",
    "U": "##...## ##...## ##...## ##...## ##...## ##...## .#####.",
    "V": "##...## ##...## ##...## ##...## .##.##. ..###.. ...#...",
    "W": "##...## ##...## ##...## ##.#.## ####### ###.### ##...##",
    "X": "##...## .##.##. ..###.. ..###.. ..###.. .##.##. ##...##",
    "Y": "##..##. ##..##. ##..##. .####.. ..##... ..##... ..##...",
    "Z": "####### ....##. ...##.. ..##... .##.... ##..... #######",
    "[": "...#... ..###.. ..###.. .#####. .#.#### .#.#### ..###..",
    "\\": "....##. ...#... .##.##. #.##### #.##### ####### .#####.",
    "]": ".##.##. #.##### #.##### ####### .#####. ..###.. ...#...",
    "^": "...###. ..###.. .###... .#####. ...##.. ..##... .#.....",
    "_": "..###.. .#.###. #.##### ####### ####### .#####. ..###..",
}


def font():
    """16 bytes a character, ' ' to '_': 8 rows of ink, 8 rows of not-shadow."""
    out = bytearray()
    for code in range(32, 96):
        rows = FONT.get(chr(code), " ".join(["......."] * 7)).split()
        ink = [int(r.replace(".", "0").replace("#", "1") + "0", 2) for r in rows] + [0]
        fall = [0] + [r >> 1 for r in ink[:7]]
        out += bytes(ink) + bytes(~(f & ~i) & 255 for f, i in zip(fall, ink))
    return bytes(out)


# --- the console -------------------------------------------------------------
METAL, BLACK, GLASS, EDGE, GREY, WHITE, AMBER = 0, 1, 2, 3, 4, 5, 11


def raised(p, x0, y0, x1, y1):
    """A metal plate: light above and left, dark below and right."""
    p.put(p.box(x0, y0, x1, y1), METAL)
    p.put(p.box(x0, y0, x1, y0) | p.box(x0, y0, x0, y1), EDGE)
    p.put(p.box(x0, y1, x1, y1) | p.box(x1, y0, x1, y1), BLACK)


def sunk(p, x0, y0, x1, y1, fill=GLASS):
    """A hole in the metal with something behind it. The corners are cut."""
    p.put(p.box(x0, y0, x1, y1), fill)
    p.put(p.box(x0, y0, x1, y0) | p.box(x0, y0, x0, y1), BLACK)
    p.put(p.box(x0 + 1, y1, x1, y1) | p.box(x1, y0 + 1, x1, y1), GREY)


def console():
    """Heads-up display (first 47 lines) and the build menu below it."""
    p = Pic(320, 160)
    p.put(p.box(0, 0, 319, 0), GREY)
    for x in (0, 80, 160, 240):                         # four gauges
        sunk(p, x + (22 if x == 0 else 14), 1, x + 72, 9)
        p.put(p.box(x + 77, 1, x + 77, 9), BLACK).put(p.box(x + 78, 1, x + 78, 9), EDGE)
    sunk(p, 0, 11, 319, 28)                             # the tray with the ore
    for x in range(32, 289, 32):
        p.put(p.box(x - 1, 12, x - 1, 27), BLACK)
        p.put(p.box(x, 12, x, 12) | p.box(x, 27, x, 27), EDGE)
    sunk(p, 0, 29, 319, 37, BLACK)                      # the message display
    sunk(p, 110, 38, 185, 45)                           # progress to the next stage
    p.put(p.box(243, 39, 243, 44), BLACK).put(p.box(244, 39, 244, 44), EDGE)
    for x in range(298, 316, 4):                        # a vent
        p.put(p.box(x, 39, x + 1, 43), BLACK).put(p.box(x + 2, 40, x + 2, 43), GREY)

    p.put(p.box(0, 48, 319, 48), BLACK).put(p.box(0, 49, 319, 49), GREY)
    for i in range(20):
        p.p[48 + i // 10 * 24:72 + i // 10 * 24, i % 10 * 32:i % 10 * 32 + 32] = slot(False)
    sunk(p, 0, 96, 319, 147)                            # the big display
    corners(p, 97, 146)
    p.put(p.box(0, 148, 319, 148), BLACK)
    p.put(p.box(0, 159, 319, 159), BLACK)
    return p.p


def corners(p, y0, y1):
    for x, d in ((3, 1), (316, -1)):
        for y, e in ((y0 + 2, 1), (y1 - 2, -1)):
            p.put(p.box(min(x, x + 5 * d), y, max(x, x + 5 * d), y), 14)
            p.put(p.box(x, min(y, y + 5 * e), x, max(y, y + 5 * e)), 14)


def slot(on):
    """One blueprint's place in the menu, 32 x 24."""
    p = Pic(32, 24)
    raised(p, 0, 0, 31, 23)
    sunk(p, 5, 2, 26, 21)
    if on:
        p.put(p.box(3, 0, 28, 23) & ~p.box(5, 2, 26, 21), 10)
        p.put(p.box(4, 1, 27, 22) & ~p.box(5, 2, 26, 21), AMBER)
        gap = p.box(11, 0, 20, 23) | p.box(3, 8, 28, 15)
        p.put(gap & ~p.box(5, 2, 26, 21), METAL)        # only the corners light up
    return p.p


def page():
    """The full-page display of the title, the story and the ending."""
    p = Pic(320, 160)
    p.put(p.box(0, 0, 319, 159), GLASS)
    p.put(p.box(0, 0, 319, 0), GREY).put(p.box(0, 1, 319, 1), BLACK)
    p.put(p.box(0, 157, 319, 157), BLACK).put(p.box(0, 158, 319, 159), EDGE)
    corners(p, 1, 45)
    return p.p


def tiles():
    """Cut the pictures into 8 x 8 tiles; returns (tiles, maps)."""
    seen, art, maps = {}, [], []
    for pic in (console(), page(), slot(False), slot(True)):
        h, w = pic.shape
        for y in range(0, h, 8):
            for x in range(0, w, 8):
                t = pic[y:y + 8, x:x + 8]
                if t.tobytes() not in seen:
                    seen[t.tobytes()] = len(art)
                    art.append(t)
                maps.append(seen[t.tobytes()])
    return art, maps


# --- colours by raster line ----------------------------------------------------
GAME_TEXT, PAGE_TEXT = (2, 30, 38, 99, 110, 138, 151), tuple(range(3, 147, 10))


def blend(a, b, t, d=0.):
    """Between two colours, with an ordered dither offset d from line to line."""
    ch = [(a >> s & 15) + ((b >> s & 15) - (a >> s & 15)) * t for s in (8, 4, 0)]
    r, g, b = (int(np.clip(np.floor(v + .5 + d), 0, 15)) for v in ch)
    return r << 8 | g << 4 | b


def metal(top, bottom, y0, y1, y):
    return blend(top, bottom, (y - y0) / (y1 - y0), .25 if y & 1 else -.25)


def line_colours(layout):
    """The palette of each of the panel's 160 lines. The Copper does the rest."""
    rows = [list(PANEL) for _ in range(160)]
    for y, pal in enumerate(rows):
        if layout == 0:
            pal[0] = metal(0x668, 0x224, 0, 47, y) if y < 48 else metal(0x557, 0x223, 48, 159, y)
            if y < 48:
                pal[2] = metal(0x001, 0x235, 11, 28, min(max(y, 11), 28))
            elif y < 96:
                pal[2] = metal(0x002, 0x236, 0, 23, y % 24)
            if 29 <= y < 38:
                pal[1] = [0x001, 0x012, 0x023, 0x034, 0x045, 0x045, 0x034, 0x023, 0x012][y - 29]
        if y >= 96 or layout == 1:                      # the glow of an old tube
            y0 = 96 if layout == 0 else 0
            pal[2] = metal(0x025, 0x013 if layout == 0 else 0x113, y0, 159, y)
            if y & 1:
                pal[2] = blend(pal[2], 0x001, .5)
        for top in (GAME_TEXT, PAGE_TEXT)[layout]:      # letters and bars shine
            k = y - top
            if 0 <= k < 8:
                for c in (4, 5, 6, 7, 8, 9, 10, 11, 15):
                    pal[c] = blend(PANEL[c], 0xfff, (.75, .5, .2, 0, 0, 0, 0, 0)[k])
                    pal[c] = blend(pal[c], 0x112, (0, 0, 0, 0, .12, .24, .36, .45)[k])
    return rows


def copper(layout):
    """Only the changes: for each line a count, then pairs of colour and value."""
    out, now = [], list(PANEL)
    for pal in line_colours(layout):
        new = [(c, v) for c, v in enumerate(pal) if v != now[c]]
        out.append(len(new))
        for c, v in new:
            out += [c, v]
        now = pal
    return out


def lock():
    p = Pic(16, 16)
    p.put(p.oval(7.5, 6, 4, 4.6) & ~p.oval(7.5, 6, 2.2, 2.9) & p.box(0, 0, 15, 7), EDGE)
    p.put(p.box(3, 7, 12, 13), EDGE).put(p.box(3, 13, 12, 13), BLACK).put(p.box(7, 9, 8, 11), BLACK)
    return np.where(p.p == 0, GLASS, p.p)


def to_rgb(p, pal):
    return np.array([rgb4(c) for c in pal], float)[p]


def quantise(rgb, solid):
    pal = np.array([rgb4(c) for c in PANEL], float)
    d = ((rgb[:, :, None, :] - pal[None, None, 1:]) ** 2 * [3, 5, 2]).sum(-1)
    return np.where(solid, d.argmin(-1) + 1, GLASS)


def shrink(p, pal, size=16):
    """Area-average an indexed picture down into a size x size icon."""
    h, w = p.shape
    k = max(w, h)
    sq = np.zeros((k, k), int)
    sq[k - h:, (k - w) // 2:(k - w) // 2 + w] = p
    n = 8
    idx = (np.arange(size * n) + .5) * k / (size * n)
    big = sq[idx.astype(int)][:, idx.astype(int)]
    rgb, on = to_rgb(big, pal), (big > 0).astype(float)
    cells = lambda a: a.reshape(size, n, size, n, -1).sum((1, 3))
    cover = cells(on[..., None])
    mean = cells(rgb * on[..., None]) / np.maximum(cover, 1)
    mean = np.clip((mean - 7.5) * 1.15 + 8.3, 0, 15)
    return quantise(mean, cover[..., 0] > n * n * .4)


FIELD = [0, 0x112, 0x422, 0x743, 0x5a3, 0x789, 0xeef, 0xfa2]
ORE_PAL = {
    "iron": [0, 0x112, 0x611, 0xa42, 0xc64, 0x789, 0xeef, 0xf82],
    "silica": [0, 0x431, 0x422, 0x743, 0x5a3, 0xc92, 0xfe7, 0xfa2],
    "ice": [0, 0x137, 0x422, 0x743, 0x5a3, 0x4bf, 0xdff, 0xfa2],
    "cobalt": [0, 0x113, 0x422, 0x743, 0x5a3, 0x33d, 0x7af, 0xfa2],
    "titanium": [0, 0x223, 0x422, 0x743, 0x5a3, 0x889, 0xeef, 0xfa2],
    "uranite": [0, 0x121, 0x263, 0x743, 0x5a3, 0x789, 0xef9, 0x5d3],
    "iridium": [0, 0x213, 0x422, 0x537, 0x5a3, 0xa5e, 0xedf, 0xfd4],
    "seed": [0, 0x121, 0x422, 0x743, 0x5c4, 0x789, 0xeef, 0xfd4],
}


def gear():
    out = []
    p = Pic(16, 16)                                             # oxygen tank
    p.cyl(3, 4, 7, 14, [7, 6, 5]).cyl(9, 4, 13, 14, [7, 6, 5])
    p.put(p.box(4, 1, 6, 3) | p.box(10, 1, 12, 3), 4).put(p.box(5, 1, 11, 1), 4)
    out.append(p)
    p = Pic(16, 16)                                             # backpack
    p.shade(p.box(2, 3, 13, 15), 1 - (p.x - 2) / 14, [12, 10, 11])
    p.put(p.box(4, 8, 11, 13), 12).put(p.box(5, 9, 10, 9), 11).put(p.box(5, 1, 10, 1) | p.box(5, 1, 5, 3) | p.box(10, 1, 10, 3), 4)
    out.append(p)
    p = Pic(16, 16)                                             # boots
    p.put(p.box(2, 2, 6, 11) | p.box(2, 9, 8, 13), 4).put(p.box(9, 2, 13, 11) | p.box(9, 9, 15, 13), 15)
    p.put(p.box(1, 13, 8, 14) | p.box(9, 13, 15, 14), 10).put(p.box(2, 4, 6, 4) | p.box(9, 4, 13, 4), 6)
    out.append(p)
    p = Pic(16, 16)                                             # jetpack
    p.cyl(3, 1, 6, 10, [3, 4, 5]).cyl(9, 1, 12, 10, [3, 4, 5]).put(p.box(6, 4, 9, 6), 3)
    p.put(p.box(4, 11, 5, 13) | p.box(10, 11, 11, 13), 11).put(p.box(4, 13, 5, 15) | p.box(10, 13, 11, 15), 10)
    out.append(p)
    p = Pic(16, 16)                                             # cutter
    p.put(p.seg(3, 13, 9, 7, 2), 4).put(p.seg(3, 12, 8, 7, .7), 5).put(p.seg(9, 7, 12, 4, 1.2), 10)
    p.put(p.seg(12, 4, 15, 1, .8), 6).put(p.box(5, 13, 8, 15), 3)
    out.append(p)
    p = Pic(16, 16)                                             # food pack
    p.shade(p.box(2, 5, 13, 14), 1 - (p.x - 2) / 14, [14, 8, 8]).put(p.box(2, 3, 13, 5), 4)
    p.put(p.box(5, 8, 10, 12), 5).put(p.box(7, 9, 8, 11) | p.box(6, 10, 9, 10), 9)
    out.append(p)
    return [np.where(q.p == 0, GLASS, q.p) for q in out]


def icons():
    """Blueprints first (machines 1.., then gear), the ores, food, a padlock."""
    objs = dict(things.things())
    out = [shrink(objs[n][0].p, FIELD) for n, _, _ in things.MACHINES[1:]]
    g = gear()
    out += g[:5]
    out += [shrink(objs["ore_" + o][0].p, ORE_PAL[o]) for o in things.ORES]
    return out + g[5:] + [lock()]


# --- logo --------------------------------------------------------------------
# Letters as strokes on a 4 x 6 grid.
STROKES = {
    "F": [[(0, 6), (0, 0), (3.6, 0)], [(0, 2.9), (2.9, 2.9)]],
    "I": [[(0, 0), (0, 6)]],
    "R": [[(0, 6), (0, 0), (2.6, 0), (3.6, .9), (3.6, 2.2), (2.6, 3.1), (0, 3.1)], [(1.7, 3.1), (3.7, 6)]],
    "S": [[(3.6, .4), (3, 0), (.8, 0), (0, .8), (0, 2.1), (.8, 2.9), (2.8, 3), (3.6, 3.9), (3.6, 5.2), (2.8, 6), (.6, 6), (0, 5.5)]],
    "T": [[(0, 0), (4, 0)], [(2, 0), (2, 6)]],
    "A": [[(0, 6), (0, 1.4), (1.2, 0), (2.4, 0), (3.6, 1.4), (3.6, 6)], [(0, 3.7), (3.6, 3.7)]],
    "N": [[(0, 6), (0, 0), (3.6, 6), (3.6, 0)]],
}


def logo():
    p = Pic(336, 56)
    r = np.random.default_rng(12)
    for _ in range(46):
        p.put((p.x == r.integers(0, 336)) & (p.y == r.integers(0, 54)), 7)
    face = np.zeros(p.p.shape, bool)
    drop = np.zeros(p.p.shape, bool)
    x0, sx, sy, top = 23, 6.4, 5.2, 13
    for n, ch in enumerate("FIRST RAIN"):
        if ch == " ":
            x0 += 16
            continue
        if ch == "I" and n > 5:                 # the I of RAIN is a raindrop
            cx, cy = x0 + 4, top + sy * 4.3
            drop |= p.oval(cx, cy, 7.4, 8.4) | p.poly([(cx + 2, top - 5), (cx + 7, cy - 3), (cx - 7, cy - 3)])
            x0 += 18
            continue
        for path in STROKES[ch]:
            for (xa, ya), (xb, yb) in zip(path, path[1:]):
                lean = lambda y: (6 - y) * .9
                face |= p.seg(x0 + xa * sx + lean(ya), top + ya * sy, x0 + xb * sx + lean(yb), top + yb * sy, 3.1)
        x0 += {"I": 14, "T": 33}.get(ch, 34)
    both = face | drop
    grow = lambda m, dx, dy: np.roll(np.roll(m, dx, 1), dy, 0)
    shadow = both.copy()
    for k in range(1, 5):
        shadow |= grow(both, k, k)
    fat = shadow.copy()
    for dx in (-2, -1, 0, 1, 2):
        for dy in (-2, -1, 0, 1, 2):
            fat |= grow(shadow, dx, dy)
    p.put(fat, 1).put(shadow, 4).put(face, 2)
    p.put(face & ~grow(face, 1, 1), 3)
    p.put(drop, 5).put(drop & ~grow(drop, 1, 1), 3)
    p.put(drop & ~grow(drop, -2, -2) & ~grow(drop, 1, 1), 6)
    return p.p


def preview(layout):
    """What the Copper makes of it, as RGB."""
    pic = (console, page)[layout]()
    if layout == 0:
        for i, a in enumerate(icons()[:20]):
            pic[52 + i // 10 * 24:68 + i // 10 * 24, i % 10 * 32 + 8:i % 10 * 32 + 24] = a
        for i, a in enumerate(icons()[20:29]):
            pic[12:28, i * 32:i * 32 + 16] = a
    f = font()
    for row, text in zip((GAME_TEXT, PAGE_TEXT)[layout], ("O2 0123456789 POWER+  [ \\\\ ] ^ _", "GOAL: MINE IRON AND SILICA, THE QUICK", "BARREN ROCK 456", "SUN FORGE JUMPS?", "A SMALL STAR (BROWN) FOX. VEX!", "7/8 LAZY", "FIRE: BUILD") ):
        for i, ch in enumerate(text):
            for y in range(8):
                for x in range(8):
                    if row + y < 160:
                        if f[(ord(ch) - 32) * 16 + y] >> (7 - x) & 1:
                            pic[row + y, x + i * 8 + 8] = (5, 11, 6)[row % 3]
                        elif not f[(ord(ch) - 32) * 16 + 8 + y] >> (7 - x) & 1:
                            pic[row + y, x + i * 8 + 8] = 1
    return np.array([[rgb4(c) for c in pal] for pal in line_colours(layout)])[np.arange(160)[:, None], pic] * 17


if __name__ == "__main__":
    import sys
    from PIL import Image
    pal = lambda p, c: np.array([[(v >> 8) * 17, (v >> 4 & 15) * 17, (v & 15) * 17] for v in c], np.uint8)[p]
    s = Image.new("RGB", (660, 220))
    s.paste(Image.fromarray(pal(logo(), [0x325, 0x112, 0xfb5, 0xffd, 0x834, 0x4bf, 0x27d, 0xfff])), (0, 0))
    for i in (0, 1):
        s.paste(Image.fromarray(preview(i).astype(np.uint8)), (i * 330, 58))
    s.resize((1980, 660), 0).save(sys.argv[1])
    print(len(tiles()[0]), "tiles,", len(copper(0)), len(copper(1)), "copper words")
