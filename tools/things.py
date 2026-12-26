"""Machines, ore, plants, the astronaut, sky sprites and panel icons.

Front playfield colours:
  0 clear  1 outline  2 rock dark  3 rock mid  4 soil / leaves
  5 metal  6 light    7 accent (lamps, flowers)
"""
import numpy as np

from pix import Pic, dither

METAL = [1, 5, 5, 6]
STEEL = [1, 1, 5, 6]
WHITE = [5, 6, 6]
LEAF = [1, 4, 4, 7]
RUST = [1, 2, 3, 4]
AMBER = [2, 7, 7, 6]


def legs(p, x0, x1, y, h):
    for x in (x0, x1):
        p.put(p.box(x, y, x + 1, y + h), 5).put(p.box(x - 1, y + h - 1, x + 2, y + h), 1)


def pod(f):
    p = Pic(64, 56)
    p.put(p.seg(16, 40, 6, 53, 1.3) | p.seg(47, 40, 57, 53, 1.3), 5)
    p.put(p.box(2, 53, 11, 55) | p.box(52, 53, 61, 55), 5)
    p.put(p.box(27, 42, 36, 50), 1).cyl(28, 43, 35, 48, STEEL)
    p.ball(31.5, 28, 23, 21, WHITE)
    band = p.oval(31.5, 28, 23, 21) & (p.y > 29) & (p.y < 34)
    p.put(band, 7).put(band & (p.y == 33), 2)
    low = p.oval(31.5, 28, 23, 21) & (p.y >= 34)
    p.shade(low, 1 - (p.x - 12) / 46, METAL)
    for x in (20, 31, 42):
        p.put(p.oval(x + .5, 22, 4.6, 4.6), 1)
        p.put(p.oval(x + .5, 22, 3.4, 3.4), 7).put(p.oval(x - .5, 21, 1.3, 1.3), 6)
    p.put(p.box(27, 36, 36, 47), 1).put(p.box(28, 37, 35, 46), 5).put(p.box(34, 41, 34, 42), 7)
    p.put(p.box(31, 2, 32, 8), 5).put(p.box(30, 1, 33, 3), 7 if f else 6)
    return p.outline(1)


def solar(f):
    p = Pic(48, 32)
    p.put(p.box(22, 18, 25, 30), 5).put(p.box(16, 29, 31, 31), 5)
    quad = p.poly([(8, 4), (45, 0), (39, 18), (1, 23)])
    p.put(quad, 1)
    u = (p.x - 8 + (p.y - 4) * .38)
    v = p.y - 4 + (p.x - 8) * .11
    cell = quad & (np.mod(u, 7.4) > 1.2) & (np.mod(v, 6.2) > 1.2) & (v > .5) & (v < 19) & (u > .5)
    p.put(cell, 5).put(cell & (np.mod(u + v * 1.4, 40) < 9), 6)
    p.put(p.box(23, 21, 24, 28), 6)
    return p.outline(1)


def wind(f):
    p = Pic(48, 80)
    t = np.clip((p.y - 22) / 58, 0, 1)
    p.shade((abs(p.x - 23.5) <= 1.6 + t * 1.6) & (p.y >= 22), 1 - (p.x - 21) / 7, METAL)
    p.put(p.box(17, 77, 30, 79), 5)
    for k in range(3):
        a = f * np.pi / 6 + k * 2 * np.pi / 3
        dx, dy = np.sin(a), -np.cos(a)
        p.put(p.seg(23.5, 23, 23.5 + dx * 21, 23 + dy * 21, 1.5), 6)
        p.put(p.seg(23.5 + dx * 13, 23 + dy * 13, 23.5 + dx * 21, 23 + dy * 21, .8), 7)
    p.ball(23.5, 23, 3.6, 3.6, METAL)
    return p.outline(1)


def reactor(f):
    p = Pic(48, 56)
    p.put(p.box(1, 50, 46, 55), 5).put(p.box(1, 50, 46, 50), 6)
    p.cyl(6, 26, 41, 50, METAL)
    p.ball(23.5, 26, 18, 18, METAL, p.y < 27)
    p.put(p.box(6, 27, 41, 27), 1)
    p.put(p.box(17, 32, 30, 46), 1)
    glow = p.box(18, 33, 29, 45)
    p.shade(glow, .45 + .55 * np.cos((p.y - 39) * .5 + f * 2.1), AMBER)
    p.put(p.box(21, 32, 21, 46) | p.box(26, 32, 26, 46), 1)
    p.put(p.box(38, 6, 43, 27), 1).cyl(39, 7, 42, 27, WHITE)
    p.put(p.box(39, 11, 42, 12), 7)
    p.put(p.box(22, 4, 25, 9), 5).put(p.box(22, 3, 25, 4), 7 if f % 2 else 6)
    return p.outline(1)


def drill(f):
    p = Pic(32, 56)
    p.put(p.seg(4, 54, 13, 4, 1.1) | p.seg(27, 54, 18, 4, 1.1), 5)
    for y0, xa, xb in ((44, 6, 25), (30, 9, 22), (17, 11, 20)):
        p.put(p.box(xa, y0, xb, y0 + 1), 5)
        p.put(p.seg(xa, y0, xb, y0 - 12, .55), 5)
    d = [0, 4, 8, 4][f]
    p.put(p.box(11, 6 + d, 20, 15 + d), 1).cyl(12, 7 + d, 19, 14 + d, WHITE)
    p.put(p.box(12, 12 + d, 19, 12 + d), 7)
    p.put(p.box(15, 15 + d, 16, 54), 6)
    for k in range(6):
        y = 22 + k * 6 + (f * 3) % 6
        p.put(p.seg(13, y + 1, 18, y - 1, .7) & (p.y > 16 + d), 6)
    p.put(p.box(1, 52, 8, 55) | p.box(23, 52, 30, 55), 5)
    p.put(p.box(12, 1, 19, 4), 5).put(p.box(15, 1, 16, 2), 7)
    return p.outline(1)


def heater(f):
    p = Pic(32, 48)
    legs(p, 7, 23, 38, 9)
    p.put(p.box(4, 10, 27, 39), 1).cyl(5, 11, 26, 38, METAL)
    for k in range(4):
        y = 15 + k * 5
        p.put(p.box(8, y - 1, 23, y + 2), 1)
        hot = (k + f) % 4
        p.put(p.box(9, y, 22, y + 1), 7).put(p.box(12 + hot * 2, y, 15 + hot * 2, y + 1), 6)
    p.cyl(8, 3, 13, 10, STEEL).cyl(18, 1, 23, 10, STEEL)
    p.put(p.box(7, 3, 14, 4) | p.box(17, 1, 24, 2), 5)
    return p.outline(1)


def algae(f):
    p = Pic(32, 56)
    p.put(p.box(3, 47, 28, 55), 1).cyl(4, 48, 27, 54, METAL)
    p.put(p.box(6, 4, 25, 47), 1)
    tank = p.box(8, 6, 23, 46)
    p.shade(tank, 1 - abs(p.x - 13) / 12 + .12 * np.sin(p.y * .5 + p.x * .3), [1, 4, 4, 4])
    r = np.random.default_rng(4)
    for _ in range(11):
        bx, by = r.integers(9, 23), r.integers(0, 40)
        p.put(p.oval(bx, 46 - (by + f * 10) % 40, 1.3, 1.3), 6)
    p.put(p.box(10, 6, 10, 44), 6)
    p.cyl(4, 1, 27, 6, METAL)
    p.put(p.box(6, 25, 25, 27), 5).put(p.box(14, 50, 17, 52), 7)
    return p.outline(1)


def tap(f):
    p = Pic(48, 80)
    p.put(p.box(1, 72, 46, 79), 5).put(p.box(1, 72, 46, 72), 6)
    p.put(p.seg(5, 72, 17, 10, 1.6) | p.seg(42, 72, 30, 10, 1.6), 5)
    p.put(p.seg(8, 58, 38, 44, .8) | p.seg(39, 58, 11, 44, .8) | p.seg(12, 40, 34, 26, .8) | p.seg(35, 40, 14, 26, .8), 5)
    p.cyl(18, 6, 29, 24, WHITE).put(p.box(18, 10, 29, 12), 7)
    p.cyl(20, 24, 27, 72, STEEL)
    for k in range(4):
        y = 28 + (k * 12 + f * 3) % 44
        p.shade(p.box(20, y, 27, y + 3), 1 - (p.x - 20) / 9, AMBER)
    p.ball(10, 66, 7, 7, METAL).ball(37, 66, 7, 7, METAL)
    p.put(p.box(22, 1, 25, 6), 7 if f % 2 else 5)
    return p.outline(1)


def forge(f):
    p = Pic(48, 72)
    p.put(p.box(2, 64, 45, 71), 5).put(p.box(2, 64, 45, 64), 6)
    p.shade(p.poly([(12, 64), (36, 64), (31, 34), (17, 34)]), 1 - (p.x - 12) / 28, METAL)
    p.put(p.box(19, 46, 28, 58), 1).put(p.box(20, 47, 27, 57), 7)
    p.shade(p.box(20, 47, 27, 57), .5 + .5 * np.sin(p.y * .9 + f * 1.6), AMBER)
    ring = p.oval(24, 19, 19, 18) & ~p.oval(24, 19, 14.5, 13.5)
    p.shade(ring, 1.1 - (p.x + p.y) / 60, METAL)
    r = 8 + [0, 1, 2, 1][f]
    p.ball(24, 19, r, r, [2, 7, 6, 6], gain=1.25)
    for k in range(4):
        a = k * np.pi / 2 + .78
        p.put(p.seg(24 + 11 * np.cos(a), 19 + 10.5 * np.sin(a), 24 + 15 * np.cos(a), 19 + 14.5 * np.sin(a), .8), 6)
    return p.outline(1)


def glass(p, cx, cy, rx, ry):
    dome = p.oval(cx, cy, rx, ry) & (p.y <= cy)
    inner = p.oval(cx, cy, rx - 1.6, ry - 1.6) & (p.y <= cy)
    return dome, inner


def arboretum(f):
    p = Pic(64, 64)
    dome, inner = glass(p, 31.5, 54, 30, 50)
    p.put(dome, 5).put(inner, 1)
    p.shade(inner & (p.y > 44), .8, [2, 4])
    p.put(p.seg(32, 52, 31, 28, 2.2), 3).put(p.seg(32, 38, 42, 28, 1.2) | p.seg(31, 40, 21, 31, 1.2), 3)
    for x, y, r in ((31, 20, 11), (20, 29, 8), (43, 27, 9), (32, 29, 8)):
        p.ball(x, y, r, r * .8, [1, 4, 4, 4], inner)
    s = np.random.default_rng(2)
    for _ in range(9):
        p.put((p.x == s.integers(14, 50)) & (p.y == s.integers(14, 34)), 7)
    p.put(inner & (abs(p.x - 31.5 + (p.y - 54) * .0) < .6) & (p.y < 10), 5)
    for k in (.45, .82):
        rib = abs(np.hypot((p.x - 31.5) / (30 * k), (p.y - 54) / 50) - 1) < .022 / k
        p.put(rib & inner & (p.y < 52), 5)
    p.put(p.seg(12, 34, 18, 18, .9) & inner, 6)
    p.put(p.box(1, 54, 62, 63), 5).put(p.box(1, 54, 62, 54), 6)
    p.put(p.box(1, 61, 62, 63), 1)
    for k in range(6):
        p.put(p.box(6 + k * 10, 57, 8 + k * 10, 58), 7 if (k + f) % 4 else 6)
    return p.outline(1)


def habitat(f):
    p = Pic(64, 48)
    p.ball(30, 40, 27, 34, WHITE, p.y <= 41)
    for a in (17, 30, 43):
        p.put(p.oval(30, 40, 27, 34) & (abs(p.x - 30 - (a - 30) * np.sqrt(np.clip(1 - ((p.y - 40) / 34) ** 2, 0, 1)) * 1.1) < .6) & (p.y < 40), 5)
    p.put(p.box(10, 24, 50, 25) & p.oval(30, 40, 27, 34), 7)
    p.put(p.box(46, 24, 61, 42), 1).cyl(47, 25, 60, 41, METAL)
    p.put(p.box(49, 28, 58, 41), 1).put(p.box(50, 29, 57, 41), 5).put(p.box(51, 31, 56, 34), 7)
    for x in (17, 30):
        p.put(p.oval(x, 32, 4.4, 4.4), 1).put(p.oval(x, 32, 3.2, 3.2), 7).put(p.oval(x - 1, 31, 1.2, 1.2), 6)
    p.put(p.box(1, 41, 62, 47), 5).put(p.box(1, 41, 62, 41), 6).put(p.box(1, 46, 62, 47), 1)
    p.put(p.box(8, 1, 8, 16), 5).put(p.box(7, 0, 9, 2), 7 if f else 6)
    return p.outline(1)


def condenser(f):
    p = Pic(32, 48)
    legs(p, 6, 24, 36, 10)
    p.shade(p.poly([(2, 4), (30, 4), (21, 17), (11, 17)]), 1 - p.x / 34, WHITE)
    p.put(p.box(2, 2, 29, 4), 5)
    p.ball(15.5, 28, 11, 11, METAL)
    p.put(p.box(12, 20, 19, 37), 1)
    lvl = 34 - f * 4
    p.put(p.box(13, 21, 18, 36), 5).put(p.box(13, lvl - 6, 18, 36), 6)
    p.put(p.box(20, 38, 21, 43), 5).put(p.box(20, 41 + f, 21, 42 + f), 6)
    return p.outline(1)


def grower(f):
    p = Pic(48, 32)
    dome, inner = glass(p, 23.5, 23, 22, 21)
    p.put(dome, 5).put(inner, 1)
    for k in range(6):
        x, h = 7 + k * 6.6, [7, 11, 13, 14, 11, 7][k]
        p.put(p.seg(x, 23, x, 23 - h, .6) & inner, 4)
        p.put((p.oval(x - 2, 23 - h * .6, 2.2, 1.3) | p.oval(x + 2, 23 - h * .85, 2.2, 1.3)) & inner, 4)
        p.put(p.oval(x, 22 - h, 1.3, 1.3) & inner, 7)
    p.put(p.seg(8, 14, 14, 6, .8) & inner, 6)
    p.put(p.box(1, 23, 46, 31), 5).put(p.box(1, 23, 46, 23), 6).put(p.box(1, 29, 46, 31), 1)
    p.put(p.box(6, 26, 41, 26), 7)
    return p.outline(1)


def miner(f):
    p = Pic(32, 40)
    p.put(p.box(3, 30, 28, 37), 1)
    for x in (7, 15, 23):
        p.ball(x + .5, 34, 3.4, 3.4, STEEL)
    p.shade(p.poly([(4, 30), (28, 30), (25, 16), (7, 16)]), 1 - (p.x - 4) / 28, [2, 7, 7, 6])
    p.put(p.box(11, 19, 21, 25), 1).put(p.box(12, 20, 20, 24), 5).put(p.box(13, 20, 15, 21), 6)
    p.put(p.seg(16, 16, 9 - f * 2, 6 + f * 3, 1.6), 5)
    p.ball(8 - f * 2, 8 + f * 4, 4, 4, METAL)
    p.put(p.box(24, 8, 24, 16), 5).put(p.box(23, 6, 25, 8), 7 if f else 6)
    p.put(p.box(1, 37, 30, 39), 1)
    return p.outline(1)


def spore(f):
    p = Pic(32, 72)
    p.put(p.box(4, 64, 27, 71), 5).put(p.box(4, 64, 27, 64), 6)
    p.shade((abs(p.x - 15.5) < 3 + (p.y - 20) * .08) & (p.y > 20) & (p.y < 64), 1 - (p.x - 10) / 12, METAL)
    for y in (32, 44, 56):
        p.put(p.box(8, y, 23, y + 1), 5).put(p.box(8, y, 9, y + 1) | p.box(22, y, 23, y + 1), 4)
    p.ball(15.5, 17, 13, 12, [1, 4, 4, 7], p.y < 20)
    p.put(p.box(3, 19, 28, 21), 5).put(p.box(3, 19, 28, 19), 6)
    r = np.random.default_rng(6)
    for _ in range(7):
        sx, sy = r.integers(4, 28), r.integers(0, 16)
        p.put((p.x == sx) & (p.y == (sy - f * 4) % 16), 7)
    return p.outline(1)


def beacon(f):
    p = Pic(48, 96)
    p.put(p.box(1, 86, 46, 95), 5).put(p.box(1, 86, 46, 86), 6)
    for k in range(5):
        p.put(p.box(5 + k * 9, 89, 8 + k * 9, 91), 7 if (k + f) % 4 else 6)
    t = np.clip((p.y - 24) / 62, 0, 1)
    p.shade((abs(p.x - 23.5) <= 3 + 9 * t * t) & (p.y >= 24) & (p.y < 86), 1 - (p.x - 12) / 24, WHITE)
    for y in (40, 56, 72):
        w = 3 + 9 * ((y - 24) / 62) ** 2
        p.put((abs(p.x - 23.5) <= w) & (p.y >= y) & (p.y <= y + 2), 7)
    for k in range(3):
        a = 9 + k * 5
        arc = abs(np.hypot(p.x - 23.5, p.y - 20) - a) < .9
        p.put(arc & (p.y < 18) & (abs(p.x - 23.5) < (20 - p.y) * .8), 7 if (f + 3 - k) % 4 == 0 else 5)
    p.ball(23.5, 20, 5, 5, [7, 6, 6])
    return p.outline(1)


# --- ore, wrecks and other things lying about (16 pixels wide units) ---------

def rockpile(kind):
    p = Pic(32, 24) if kind != "iridium" else Pic(32, 32)
    b = p.h - 1
    if kind == "iron":
        for x, y, r in ((9, b - 5, 7), (21, b - 6, 9), (15, b - 3, 6)):
            p.ball(x, y, r, r * .85, RUST, p.y <= b)
        for x, y in ((18, b - 9), (23, b - 5), (8, b - 6), (14, b - 2), (26, b - 8)):
            p.put(p.oval(x, y, 1.9, 1.4), 7)
    elif kind == "silica":
        for x, h, l in ((8, 10, -3), (14, 18, -1), (20, 14, 2), (25, 8, 4)):
            m = p.poly([(x - 3, b), (x + 3, b), (x + 3 + l, b - h + 4), (x + l, b - h), (x - 3 + l, b - h + 3)])
            p.put(m, 6).put(m & (p.x > x + l * (b - p.y) / h), 5)
    elif kind == "ice":
        for x, y, rx, ry in ((9, b - 3, 8, 6), (21, b - 4, 9, 9), (15, b - 2, 9, 5)):
            p.ball(x, y, rx, ry, [5, 6, 6, 6], p.y <= b)
        p.put(p.seg(16, b - 10, 22, b - 3, .6) | p.seg(6, b - 6, 11, b - 1, .5), 5)
    elif kind == "cobalt":
        for x, y, r in ((8, b - 4, 5), (17, b - 6, 7), (25, b - 3, 5), (14, b - 13, 4)):
            p.ball(x, y, r, r, [1, 1, 5, 6], p.y <= b)
    elif kind == "titanium":
        for x, y, w in ((4, b - 6, 14), (13, b - 12, 13), (9, b - 18, 10)):
            p.put(p.box(x, y, x + w, y + 6), 5).put(p.box(x, y, x + w, y + 1), 6).put(p.box(x + w - 2, y + 2, x + w, y + 6), 1)
    elif kind == "uranite":
        for x, h, l in ((9, 12, -4), (16, 19, 0), (23, 11, 4)):
            m = p.poly([(x - 4, b), (x + 4, b), (x + l, b - h)])
            p.put(m, 7).put(m & (p.x > x + l * (b - p.y) / h), 2).put(m & (abs(p.x - x - l * (b - p.y) / h + 1) < .7), 6)
    elif kind == "iridium":
        p.put(p.oval(16, b, 15, 5) & (p.y <= b), 3)
        p.ball(16, b - 9, 10, 10, [1, 1, 5, 6])
        for x, y in ((12, b - 12), (18, b - 7), (20, b - 13), (13, b - 5)):
            p.put(p.oval(x, y, 1.8, 1.8), 7)
    elif kind == "seed":
        p.put(p.seg(16, b, 14, b - 9, 1), 4)
        p.ball(14, b - 13, 7, 7, LEAF)
        p.put(p.oval(12, b - 14, 1.5, 1.5) | p.oval(17, b - 11, 1.3, 1.3), 7)
        p.put(p.seg(16, b, 24, b - 6, .8) | p.seg(16, b, 7, b - 4, .8), 4)
    return p.outline(1)


def spent(f=0):
    """What is left of a node after mining: a few pebbles, until it regrows."""
    p = Pic(32, 8)
    p.ball(9, 6, 3, 2.4, RUST).ball(17, 6, 4, 3, RUST).ball(24, 6.4, 2.5, 2, RUST)
    return p.outline(1)


def wreck(f=0):
    p = Pic(64, 40)
    hull = p.poly([(2, 38), (8, 22), (26, 10), (50, 6), (62, 14), (56, 28), (60, 39)])
    p.shade(hull, 1.05 - (p.y - 4) / 34 - (p.x - 20) / 160, METAL)
    p.put(hull & (np.mod(p.x + p.y * .3, 13) < 1), 1)
    p.put(p.poly([(20, 38), (24, 24), (34, 18), (40, 26), (38, 38)]), 1)
    p.put(p.seg(24, 34, 30, 26, .7) | p.seg(28, 36, 36, 28, .7), 5)
    p.put(p.box(44, 12, 54, 15) & hull, 7)
    p.put(p.seg(50, 8, 58, 1, .9), 5)
    p.shade(p.oval(10, 39, 11, 4) | p.oval(52, 40, 11, 5), .7, [2, 3, 4])
    return p.outline(1)


def crate(opened):
    p = Pic(32, 24)
    p.put(p.box(4, 8, 27, 23), 1).shade(p.box(5, 9, 26, 22), 1 - (p.x - 5) / 26, WHITE)
    p.put(p.box(5, 14, 26, 15), 7).put(p.box(8, 9, 9, 22) | p.box(22, 9, 23, 22), 5)
    if opened:
        p.put(p.box(6, 9, 25, 13), 1).put(p.seg(4, 8, 9, 1, 1.2), 5)
    else:
        p.put(p.box(14, 12, 17, 18), 1).put(p.box(15, 13, 16, 17), 6)
    return p.outline(1)


def door(f=0):
    """Cave mouth."""
    p = Pic(64, 56)
    m = p.oval(31.5, 56, 31, 52) & (p.y <= 55)
    n = np.sin(p.x * .5) + np.sin(p.y * .7 + p.x * .2)
    p.shade(m, .75 - (p.x - 10) / 80 + n * .1, RUST)
    p.put(p.oval(32, 57, 19, 38), 1)
    p.put(p.oval(32, 57, 20, 39) & ~p.oval(33, 58, 19, 38), 4)
    p.put(p.box(17, 24, 18, 27) | p.box(46, 24, 47, 27), 7)
    return p.outline(1)


# --- plants ------------------------------------------------------------------

def tuft(kind):
    p = Pic(16, 16)
    r = np.random.default_rng(20 + kind)
    for k in range(9):
        x = r.uniform(3, 13)
        p.put(p.seg(x, 15, x + r.uniform(-3, 3), 15 - r.uniform(3, 9), .5), 4 if k % 3 else 1)
    if kind:
        for k in range(3):
            fx, fy = 3 + k * 5 + r.integers(-1, 2), 6 + r.integers(-3, 3)
            p.put(p.seg(fx, 15, fx, fy, .4), 4).put(p.oval(fx, fy, 1.6, 1.6), 7 if kind == 1 else 6).put((p.x == fx) & (p.y == fy), 6 if kind == 1 else 7)
    return p


def bush():
    p = Pic(32, 24)
    for x, y, r in ((9, 15, 7), (22, 15, 8), (16, 11, 8)):
        p.ball(x, y, r, r * .85, [1, 4, 4, 4])
    r = np.random.default_rng(5)
    for _ in range(9):
        p.put((p.x == r.integers(5, 28)) & (p.y == r.integers(5, 18)) & (p.p > 0), 7)
    p.put(p.box(15, 18, 17, 23), 2)
    return p.outline(1)


def tree(kind):
    p = Pic(48, 80) if kind else Pic(48, 64)
    b = p.h - 1
    r = np.random.default_rng(30 + kind)
    if kind:                    # tall umbrella tree, its trunk leaning
        p.shade(p.seg(20, b, 26, 24, 2.4), 1 - (p.x - 18) / 12, [2, 3, 3])
        p.put(p.seg(24, 40, 36, 26, 1) | p.seg(23, 46, 12, 32, 1), 3)
        for x, y, rx, ry in ((25, 14, 19, 10), (11, 27, 10, 6), (37, 24, 10, 6), (25, 21, 15, 7)):
            p.ball(x, y, rx, ry, [1, 4, 4, 4])
    else:
        p.shade(p.seg(23, b, 24, 30, 2.8), 1 - (p.x - 20) / 9, [2, 3, 3])
        for x, y, rr in ((23, 15, 14), (12, 25, 10), (35, 25, 11), (24, 29, 11)):
            p.ball(x, y, rr, rr * .85, [1, 4, 4, 4])
        for _ in range(12):
            p.put(p.oval(r.integers(8, 40), r.integers(8, 34), 1.2, 1.2) & (p.p == 4), 7)
    return p.outline(1)


def fern():
    p = Pic(32, 32)
    for a in (-1.1, -.6, -.15, .35, .8, 1.2):
        px, py = 16.0, 31.0
        for k in range(20):
            b = a * (1 + k * .06)
            nx, ny = px + np.sin(b) * 1.3, py - np.cos(b) * 1.3
            p.put(p.seg(px, py, nx, ny, .6), 4)
            if k % 2 and k > 4:
                p.put(p.seg(nx, ny, nx + 2.2 * np.cos(b), ny + 2.2 * np.sin(b) + 1, .4), 4)
            px, py = nx, ny
    return p.outline(1)


MACHINES = [            # order matters: see enum in src/game.h
    ("pod", pod, 2), ("solar", solar, 1), ("drill", drill, 4), ("heater", heater, 4),
    ("algae", algae, 4), ("wind", wind, 4), ("habitat", habitat, 2), ("condenser", condenser, 3),
    ("grower", grower, 1), ("miner", miner, 2), ("spore", spore, 4), ("reactor", reactor, 3),
    ("tap", tap, 4), ("forge", forge, 4), ("arboretum", arboretum, 4), ("beacon", beacon, 4),
]
ORES = ["iron", "silica", "ice", "cobalt", "titanium", "uranite", "iridium", "seed"]


def things():
    """name -> list of frames, in object-type order."""
    out = [(n, [fn(f) for f in range(k)]) for n, fn, k in MACHINES]
    out += [("ore_" + o, [rockpile(o)]) for o in ORES]
    out += [("spent", [spent()]), ("wreck", [wreck()]), ("crate", [crate(0)]), ("crate_open", [crate(1)]),
            ("door", [door()])]
    out += [("tuft", [tuft(0)]), ("flower_a", [tuft(1)]), ("flower_b", [tuft(2)]), ("bush", [bush()]),
            ("fern", [fern()]), ("tree_a", [tree(0)]), ("tree_b", [tree(1)])]
    return out


# --- astronaut: 16x32, 15 colours, an attached sprite pair --------------------
SUIT = [2, 3, 4, 5]


def astronaut(pose, f):
    S = 6                                   # draw big, then vote per pixel
    p = Pic(16 * S, 32 * S)
    q = lambda *a: [v * S for v in a]
    bob, lean = 0, 0
    if pose == "walk":
        ph = f / 6 * 2 * np.pi
        la, lb = np.sin(ph) * 3.6, -np.sin(ph) * 3.6
        ka, kb = max(0, np.cos(ph)) * 2.4, max(0, -np.cos(ph)) * 2.4
        bob = abs(np.sin(ph)) * .9 - .4
        aa = -np.sin(ph) * 2.6
        lean = .5
    elif pose == "jump":
        la, lb, ka, kb, aa = 2.2, -2.4, 2.0, 1.2, 2.5
    elif pose == "mine":
        la, lb, ka, kb, aa = 1.6, -1.8, 0, 0, 5
    else:
        la, lb, ka, kb, aa = 1.0, -1.0, 0, 0, .8
        bob = .4 * f
    hip, sho, head = 20 + bob * .5, 13.2 + bob, 7 + bob
    X = 7.4 + lean

    def leg(dx, lift, ramp):
        fx, fy = X + dx, 29.6 - lift
        p.shade(p.seg(*q(X, hip, X + dx * .6 + .5, 25 - lift * .5, 1.7)), .62, ramp)
        p.shade(p.seg(*q(X + dx * .6 + .5, 25 - lift * .5, fx, fy - 1, 1.55)), .55, ramp)
        p.put(p.box(*q(fx - 1.8, fy - 1.2, fx + 2.4, fy + 1.2)), 12)
        p.put(p.box(*q(fx - 1.8, fy + .4, fx + 2.4, fy + 1.2)), 1)

    leg(lb, kb, [2, 2, 3])
    p.shade(p.box(*q(X - 5.4, sho - 2.6, X - 2, sho + 5.2)), 1 - (p.x / S - X + 5) / 8, [1, 2, 3, 4])   # backpack
    p.put(p.box(*q(X - 5.2, sho - .4, X - 2.6, sho + .5)), 7)
    if pose == "jet":
        for k in range(3):
            w = [1.6, 1.1, .6][k]
            p.put(p.seg(*q(X - 3.8, sho + 6, X - 3.8, sho + 9.5 + (f * 2) - k * 1.3, w)), [10, 7, 11][k])
    leg(la, ka, [2, 3, 4])
    p.ball(*q(X, (sho + hip) / 2, 3.7, 5), SUIT)
    p.put(p.box(*q(X - 3, hip - 1.4, X + 3.2, hip - .5)), 7)
    p.put(p.box(*q(X + .6, sho + .4, X + 2.6, sho + 2.2)), 1).put(p.box(*q(X + 1, sho + .8, X + 1.7, sho + 1.6)), 14)
    p.ball(*q(X + .6, head, 5.1, 5.1), [3, 4, 5, 5])
    vis = p.oval(*q(X + 2.6, head + .2, 3.5, 3.1))
    p.put(p.oval(*q(X + 2.4, head + .2, 4.1, 3.7)), 2).put(vis, 8)
    p.put(vis & (p.y / S < head + 1.2), 9).put(p.oval(*q(X + 3.4, head - .9, 1.7, 1.0)), 6)
    p.put(p.oval(*q(X + 3.9, head - 1.2, .7, .5)), 5)
    # near arm (and the mining tool)
    ax, ay = X + aa, sho + 5.4
    if pose == "mine":
        ax, ay = X + 5.2, sho + 3 + f * .8
        p.put(p.seg(*q(ax - .5, ay, ax + 2.8, ay + .4, 1.1)), 2)
        p.put(p.seg(*q(ax + 1.8, ay + .2, ax + 2.8, ay + .4, .8)), 7)
    p.shade(p.seg(*q(X - .6, sho, X + aa * .45 - .2, sho + 2.8, 1.45)), .75, SUIT)
    p.shade(p.seg(*q(X + aa * .45 - .2, sho + 2.8, ax, ay, 1.3)), .8, SUIT)
    p.put(p.oval(*q(ax, ay, 1.3, 1.3)), 12)
    small = Pic(16, 32)
    for yy in range(32):
        for xx in range(16):
            cell = p.p[yy * S:yy * S + S, xx * S:xx * S + S].ravel()
            if (cell > 0).mean() > .45:
                cnt = np.bincount(cell[cell > 0], minlength=16)
                small.p[yy, xx] = cnt.argmax()
    return small.outline(1)


POSES = [("idle", 2), ("walk", 6), ("jump", 1), ("jet", 2), ("mine", 2)]


def astronauts():
    right = [astronaut(n, f).p for n, k in POSES for f in range(k)]
    return right + [r[:, ::-1] for r in right]


def giant():
    """Ringed gas giant, 32x44, three colours; the Copper tints its bands."""
    p = Pic(32, 44)
    cx, cy, r = 15.5, 21.5, 11.6
    nx, ny = (p.x - cx) / r, (p.y - cy) / r
    nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1))
    c, s = np.cos(.86), np.sin(.86)
    u, w = (p.x - cx) * c - (p.y - cy) * s, (p.x - cx) * s + (p.y - cy) * c
    v = -.5 * nx - .4 * ny + .75 * nz + .13 * np.sin(w * 1.25)
    disc = p.oval(cx, cy, r, r)
    e = np.hypot(u / 21.5, w / 5.0)
    ring = (e <= 1) & (e > .72) & ~((e > .84) & (e < .89))
    p.put(ring & (w < 0), 2)
    p.shade(disc, np.clip(v, 0, 1), [1, 1, 2, 3])
    p.put(ring & (w >= 0), 3).put(ring & (w >= 0) & (e > .89), 2)
    p.put(disc & (abs(e - 1.12) < .1) & (w > 0), 1)
    return p.p


if __name__ == "__main__":
    import sys
    from PIL import Image
    PF = [0x9ce, 0x112, 0x422, 0x743, 0x5a3, 0x789, 0xeef, 0xfa2]
    SP = [0x9ce, 0x112, 0x446, 0x88a, 0xbbc, 0xfff, 0x7cf, 0xf80, 0x026, 0x26b, 0xa40, 0xfd4, 0x655, 0xc97, 0x6f8, 0xf33]
    pal = lambda p, c: np.array([[(v >> 8) * 17, (v >> 4 & 15) * 17, (v & 15) * 17] for v in c], np.uint8)[p]
    sheet = Image.new("RGB", (860, 560), (0x99, 0xcc, 0xee))
    x = y = 2
    rh = 0
    for n, fr in things():
        for a in fr[:2]:
            if x + a.w > 858:
                x, y, rh = 2, y + rh + 4, 0
            sheet.paste(Image.fromarray(pal(a.p, PF)), (x, y))
            x += a.w + 2
            rh = max(rh, a.h)
    y += rh + 4
    for i, a in enumerate(astronauts()):
        sheet.paste(Image.fromarray(pal(a, SP)), (2 + i * 18, y))
    sheet.paste(Image.fromarray(pal(giant(), [0x9ce, 0x846, 0xc97, 0xfec])), (500, y))
    sheet.resize((1720, 1120), 0).save(sys.argv[1])
    print(sum(a.w // 8 * a.h * 4 for n, fr in things() for a in fr), "bytes of things")
