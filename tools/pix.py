"""Tiny indexed-colour drawing kit and Amiga bitplane converters."""
import numpy as np

BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0


def dither(value, ramp, ox=0, oy=0):
    """Map a 0..1 brightness array to palette indices with ordered dithering."""
    h, w = value.shape
    yy, xx = np.mgrid[0:h, 0:w]
    threshold = BAYER[(yy + oy) % 4, (xx + ox) % 4]
    level = np.clip(value, 0, 0.9999) * (len(ramp) - 1)
    # Squeeze the dithered zone so flat areas stay flat.
    base = np.floor(level)
    frac = np.clip((level - base - 0.5) * 1.7 + 0.5, 0, 1)
    idx = (base + (frac > threshold)).astype(int)
    return np.array(ramp)[np.clip(idx, 0, len(ramp) - 1)]


class Pic:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.p = np.zeros((h, w), int)
        self.y, self.x = np.mgrid[0:h, 0:w]

    def put(self, mask, colour):
        self.p = np.where(mask, colour, self.p)
        return self

    def shade(self, mask, value, ramp):
        value = np.broadcast_to(value, self.p.shape)
        return self.put(mask, dither(value, ramp))

    def box(self, x0, y0, x1, y1):
        return (self.x >= x0) & (self.x <= x1) & (self.y >= y0) & (self.y <= y1)

    def oval(self, cx, cy, rx, ry):
        return ((self.x - cx) / rx) ** 2 + ((self.y - cy) / ry) ** 2 <= 1

    def seg(self, x0, y0, x1, y1, r):
        """Everything within r pixels of a line segment."""
        dx, dy = x1 - x0, y1 - y0
        t = ((self.x - x0) * dx + (self.y - y0) * dy) / max(dx * dx + dy * dy, 1e-6)
        t = np.clip(t, 0, 1)
        return np.hypot(self.x - x0 - t * dx, self.y - y0 - t * dy) <= r

    def poly(self, pts):
        inside = np.zeros(self.p.shape, bool)
        n = len(pts)
        for i in range(n):
            (xa, ya), (xb, yb) = pts[i], pts[(i + 1) % n]
            if ya == yb:
                continue
            cond = (self.y + .01 > min(ya, yb)) & (self.y + .01 <= max(ya, yb))
            cross = xa + (self.y + .01 - ya) * (xb - xa) / (yb - ya)
            inside ^= cond & (self.x + .01 < cross)
        return inside

    def cyl(self, x0, y0, x1, y1, ramp, light=.3):
        """Upright cylinder lit from the left."""
        t = (self.x - x0) / max(x1 - x0, 1)
        return self.shade(self.box(x0, y0, x1, y1), 1.05 - abs(t - light) * 1.45, ramp)

    def ball(self, cx, cy, rx, ry, ramp, mask=None, gain=1.0):
        nx, ny = (self.x - cx) / rx, (self.y - cy) / ry
        nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0, 1))
        v = (-.55 * nx - .6 * ny + .58 * nz) * gain
        m = self.oval(cx, cy, rx, ry)
        return self.shade(m if mask is None else m & mask, v, ramp)

    def outline(self, colour):
        s = self.p > 0
        o = np.zeros_like(s)
        o[1:] |= s[:-1]
        o[:-1] |= s[1:]
        o[:, 1:] |= s[:, :-1]
        o[:, :-1] |= s[:, 1:]
        return self.put(o & ~s, colour)


def words(bits):
    """(h, w) array of 0/1 -> (h, w/16) big-endian words."""
    h, w = bits.shape
    return np.packbits(bits.astype(np.uint8), axis=1).reshape(h, w // 8).view(">u2")


def plane(p, n):
    return words((p >> n) & 1)


def planar(p, planes):
    """Separate planes, one after another."""
    return b"".join(plane(p, n).tobytes() for n in range(planes))


def columns(p, planes, mask):
    """16-pixel columns; each holds [mask] plane0 plane1 ... as runs of words."""
    parts = ([words(p > 0)] if mask else []) + [plane(p, n) for n in range(planes)]
    return b"".join(q[:, c].tobytes() for c in range(p.shape[1] // 16) for q in parts)


def rgb4(colour):
    """'#rgb' or 0xRGB -> tuple of 0..15"""
    return (colour >> 8 & 15, colour >> 4 & 15, colour & 15)
