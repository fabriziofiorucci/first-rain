"""The planet: height map, painted ground, caves, and the backdrop."""
import numpy as np

from pix import BAYER, Pic, dither

SURFACE = 4096          # pixels round the planet
CAVE = 1024             # pixels of cave, stored right after the surface
FIELD_H = 208           # visible playfield height
HORIZON = 124
BG_LOOP = 512           # the backdrop repeats after this many pixels
BG_W = BG_LOOP + 352
CLOUD_H = 56
rng = np.random.default_rng(1977)

# (width of the flat part, its height as a screen line, width of the slope after it)
LAND = [
    (288, 160, 48), (128, 182, 40), (144, 164, 30), (112, 148, 2), (96, 124, 40),
    (112, 158, 40), (208, 184, 36), (128, 168, 26), (112, 150, 30), (80, 132, 36),
    (160, 160, 2), (128, 92, 2), (144, 166, 30), (192, 184, 40), (144, 166, 4),
    (96, 142, 30), (128, 156, 30), (96, 172, 30), (112, 150, 2), (96, 122, 4),
    (128, 152, 40), (176, 184, 40), (112, 164, 24), (96, 150, 2),
]
CAVE_FLOOR = [(160, 172, 30), (96, 156, 30), (128, 180, 30), (80, 160, 2),
              (96, 136, 4), (128, 176, 40), (300, 160, 10)]


def profile(segments, width):
    h = []
    for i, (flat, y, slope) in enumerate(segments):
        nxt = segments[(i + 1) % len(segments)][1]
        h += [y] * flat
        for s in range(slope):
            t = (s + 1) / (slope + 1)
            h.append(y + (nxt - y) * t * t * (3 - 2 * t))
    if len(h) < width:                      # stretch the last flat to fit
        h += [h[-1] if len(segments) < 10 else segments[0][1]] * (width - len(h))
    return np.round(h[:width]).astype(int)


def noise(w, h, cell, seed, wrap):
    """Smooth value noise, periodic in x with period `wrap`."""
    r = np.random.default_rng(seed)
    gw, gh = wrap // cell, h // cell + 2
    g = r.random((gh, gw))
    y, x = np.mgrid[0:h, 0:w] / cell
    xi, yi = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = x - xi, y - yi
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a = g[yi, xi % gw] * (1 - fx) + g[yi, (xi + 1) % gw] * fx
    b = g[yi + 1, xi % gw] * (1 - fx) + g[yi + 1, (xi + 1) % gw] * fx
    return a * (1 - fy) + b * fy


def paint_ground(height, width, seed):
    """Colours 1..4 of the front playfield: soil on top, layered rock below."""
    y, x = np.mgrid[0:FIELD_H, 0:width]
    d = y - height[None, :width]
    # Deep rock depends only on (x mod 128, y), so its tiles repeat and dedupe.
    deep = .62 * noise(width, FIELD_H, 16, seed, 128) + .38 * noise(width, FIELD_H, 8, seed + 1, 128)
    strata = np.sin((y + 6 * noise(width, FIELD_H, 32, seed + 2, 128)) * .55) * .13
    v = deep + strata
    v = v - np.clip((y - 150) / 160, 0, .3)
    rock = dither(np.clip((v - .22) * 1.5, 0, 1), [1, 2, 2, 3, 3])
    gx = np.roll(v, 1, 1) - v
    rock = np.where((gx < -.035) & (rock > 1), 2, rock)
    # Surface: soil of varying depth, lit where the slope faces left.
    slope = (np.roll(height, -3) - np.roll(height, 3))[None, :width]
    soil = 4 + 5 * noise(width, FIELD_H, 16, seed + 3, width)[0] + (noise(width, 8, 4, seed + 4, width)[0] * 3)
    soil = np.where(abs(slope[0]) > 14, 2, soil)
    out = np.where(d >= 0, rock, 0)
    edge = d < soil[None]
    top = dither(np.clip(1.15 - d / np.maximum(soil[None], 1) * .8 - slope * .03, 0, 1), [3, 4, 4])
    out = np.where((d >= 0) & edge, top, out)
    out = np.where((d >= 0) & (d >= soil[None]) & (d < soil[None] + 2), 2, out)
    out = np.where((d >= 0) & (d >= soil[None] + 2) & (d < soil[None] + 7) & (rock != 1), 3, out)
    # Stones lying in the soil.
    r = np.random.default_rng(seed + 9)
    for _ in range(width // 22):
        cx, dep, rx = int(r.integers(6, width - 6)), int(r.integers(9, 20)), r.uniform(2, 5)
        cy = height[cx] + dep
        m = ((x - cx) / rx) ** 2 + ((y - cy) / (rx * .7)) ** 2
        if cy > FIELD_H - 5:
            continue
        out = np.where((m <= 1.5) & (d > 5), 1, out)
        out = np.where((m <= 1) & (d > 5), np.where((x - cx) + (y - cy) < 0, 4, 3), out)
    return out


def surface():
    h = profile(LAND, SURFACE)
    return h, paint_ground(h, SURFACE, 11)


def cave():
    floor = profile(CAVE_FLOOR, CAVE)
    floor[:40] = 60
    floor[-40:] = 60
    n = noise(CAVE, 8, 64, 5, CAVE)[0] * 46 + noise(CAVE, 8, 16, 6, CAVE)[0] * 14
    ceil = np.round(14 + n).astype(int)
    pic = paint_ground(floor, CAVE, 11)
    y, x = np.mgrid[0:FIELD_H, 0:CAVE]
    # The roof is the same rock, hanging down, with stalactites.
    r = np.random.default_rng(3)
    for _ in range(46):
        cx, ln = int(r.integers(50, CAVE - 50)), int(r.integers(6, 30))
        for i in range(-4, 5):
            ceil[cx + i] = max(ceil[cx + i], ceil[cx] + ln * (1 - abs(i) / 4.6))
    up = ceil[None] - y
    roof = paint_ground(np.full(CAVE, -200), CAVE, 21)
    roof = np.where(up < 2, 1, np.where(up < 5, 3, roof))
    pic = np.where(up >= 0, roof, pic)
    return floor, pic


# --- backdrop ---------------------------------------------------------------

def mountains(pic, base, peaks, lit, mid, dark, seed, line):
    """Faceted peaks: a wandering ridge splits the lit face from the shaded one."""
    r = np.random.default_rng(seed)
    y, x = pic.y, pic.x
    for cx, top, spread in sorted(peaks, key=lambda q: q[1]):
        n = base - top
        ridge, left, right = [], [], []
        c, a, b = float(cx), float(cx), float(cx)
        for i in range(n + 1):
            grow = spread * (0.55 + .9 * i / n)
            c += r.uniform(-1.3, 1.5)
            a -= max(0, r.normal(grow, 1.1))
            b += max(0, r.normal(grow, 1.1))
            ridge.append(c), left.append(a), right.append(b)
        ridge, left, right = map(np.array, (ridge, left, right))
        i = np.clip(y - top, 0, n)
        for shift in (-BG_LOOP, 0, BG_LOOP):
            on = (y >= top) & (y < base)
            xs = x - shift
            face = on & (xs >= left[i]) & (xs <= right[i])
            t = (xs - ridge[i]) / np.maximum(right[i] - ridge[i], 1)
            u = (ridge[i] - xs) / np.maximum(ridge[i] - left[i], 1)
            # gullies run down from the summit: stripes of constant t or u
            fan = np.where(t >= 0, t * 9, u * 11) + .5 * np.sin(i * .45 + cx) + .3 * np.sin(i * 1.1)
            gully = np.sin(fan * 1.9 + cx) + .45 * np.sin(fan * 4.7 + i * .15)
            pic.put(face & (t >= 0), dark)
            pic.put(face & (t >= 0) & (gully > .75), mid)
            pic.put(face & (u > 0), lit)
            pic.put(face & (u > 0) & (gully < -.2), mid)
            pic.put(face & (u > .0) & (gully < -1.05), dark)
            if line:
                pic.put(face & (abs(xs - ridge[i]) < 1), line)


def backdrop():
    """Clouds and stars, mountains, and the desert floor, in colours 0..7."""
    # clouds: 1 light 2 body 3 shade 4 deep shade; 7 stars
    sky = Pic(BG_W, CLOUD_H)
    r = np.random.default_rng(8)
    for _ in range(70):
        sx, sy = int(r.integers(0, BG_LOOP)), int(r.integers(1, CLOUD_H - 4))
        for s in (0, BG_LOOP):
            sky.put((sky.x == sx + s) & (sky.y == sy), 7)
    for cx, cy, size in [(50, 40, 30), (150, 24, 20), (236, 46, 40), (330, 30, 24), (416, 44, 36), (480, 18, 14)]:
        puffs = [(cx + r.normal(0, size * .55), cy - r.uniform(0, size * .28), size * r.uniform(.22, .42))
                 for _ in range(12)]
        body = np.zeros(sky.p.shape, bool)
        light = np.zeros(sky.p.shape) - 1
        for px, py, pr in puffs:
            for s in (-BG_LOOP, 0, BG_LOOP):
                nx, ny = (sky.x - px - s) / pr, (sky.y - py) / (pr * .72)
                m = nx * nx + ny * ny <= 1
                body |= m
                nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1))
                light = np.where(m, np.maximum(light, -.4 * nx - .75 * ny + .4 * nz), light)
        body &= sky.y < cy + size * .12
        light -= np.clip((sky.y - cy + size * .2) / size, 0, 1) * 1.3
        sky.shade(body, np.clip(light * .75 + .3, 0, 1), [4, 3, 2, 1, 1])
    # mountains: far range 1 lit 2 shade, near range 3 lit 4 mid 5 dark 6 ridge light
    mt = Pic(BG_W, HORIZON - CLOUD_H)
    b = mt.h
    mountains(mt, b, [(40, 10, 1.1), (120, 22, 1.4), (205, 4, 1.0), (285, 24, 1.3),
                      (350, 12, 1.1), (430, 20, 1.5), (490, 26, 1.2)], 1, 1, 2, 4, 0)
    mountains(mt, b, [(0, 42, 2.0), (84, 34, 1.7), (160, 46, 2.4), (250, 36, 1.8),
                      (318, 45, 2.2), (392, 32, 1.6), (460, 47, 2.4)], 3, 4, 5, 7, 0)
    # desert floor: long flat dunes, colours 1..4, denser near the horizon
    fl = Pic(BG_W, 60)
    n = 0
    for k, (cell, amp) in enumerate([(64, 1.0), (32, .5)]):
        n = n + amp * noise(BG_W, 60, cell, 60 + k, BG_LOOP)
    depth = (fl.y / 60) ** .6 * 26
    wave = np.sin(depth * 1.9 + n * 5.2)
    fl.p = dither(np.clip(wave * .5 + .5, 0, 1), [1, 2, 3, 4])
    return np.vstack([sky.p, mt.p, fl.p])


def tiles(pic):
    """Cut the painted world into unique 16x16 tiles. Returns (tiles, map)."""
    seen, out, tmap = {}, [], []
    blank = np.zeros((16, 16), int)
    for t in [blank]:
        seen[t.tobytes()] = 0
        out.append(t)
    for c in range(pic.shape[1] // 16):
        for r in range(FIELD_H // 16):
            t = pic[r * 16:r * 16 + 16, c * 16:c * 16 + 16]
            k = t.tobytes()
            if k not in seen:
                seen[k] = len(out)
                out.append(t)
            tmap.append(seen[k])
    return out, tmap


if __name__ == "__main__":              # contact sheet for eyeballing
    import sys
    from PIL import Image
    PF = [0x9ce, 0x112, 0x422, 0x743, 0xc85, 0x789, 0xeef, 0xfa2]
    BG = [0xfa8, 0xd97, 0xb76, 0xa64, 0x853, 0x642, 0xfb8, 0xfff]
    pal = lambda p, c: np.array([[(v >> 8) * 17, (v >> 4 & 15) * 17, (v & 15) * 17] for v in c], np.uint8)[p]
    h, s = surface()
    fh, c = cave()
    t, m = tiles(np.hstack([s, c]))
    print("tiles", len(t), "bytes", len(t) * 96)
    bg = backdrop()
    rows = [pal(bg, BG)] + [pal(s[:, i * 1024:i * 1024 + 864], PF) for i in range(4)] + [pal(c[:, :864], PF)]
    Image.fromarray(np.vstack(rows)).save(sys.argv[1])
