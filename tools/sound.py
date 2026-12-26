"""Paula's ammunition: every sample and the tune are computed here."""
import struct

import numpy as np

PAULA = 3546895                 # PAL colour clock
rng = np.random.default_rng(42)


def norm(x, peak=.98):
    return x / np.abs(x).max() * peak


def pad(semis, n=8192, rate=8287):
    """One-second chord that loops without a seam: only whole-cycle partials."""
    t = np.arange(n) / n
    out = np.zeros(n)
    for k, s in enumerate(semis):
        f = 110 * 2 ** (s / 12)
        for h in range(1, 9):
            for det in (-1, 0, 1):
                cyc = round(f * h * n / rate) + det * (1 if h < 4 else 2)
                if cyc < n * .42:
                    out += np.sin(2 * np.pi * (cyc * t + rng.random())) / h ** 1.7 * (.55 if det else 1) / (1 + .12 * k)
    return norm(np.tanh(out * .35))


def env(n, a, d):
    t = np.arange(n)
    return np.minimum(t / max(a, 1), 1) * np.exp(-t / d) * np.minimum((n - t) / 64, 1)


def pluck(n=5200, rate=16574, f=880.0):
    t = np.arange(n) / rate
    mod = np.sin(2 * np.pi * f * 2.0 * t) * 2.2 * np.exp(-t * 16)
    x = np.sin(2 * np.pi * f * t + mod) + .35 * np.sin(2 * np.pi * f * .5 * t) + .2 * np.sin(2 * np.pi * f * 3.01 * t) * np.exp(-t * 20)
    return norm(x * env(n, 12, 1300))


def bass(n=3600, rate=8287, f=110.0):
    t = np.arange(n) / rate
    x = sum(np.sin(2 * np.pi * f * h * t) / h * np.exp(-t * h * 1.6) for h in range(1, 10))
    return norm(np.tanh(x * 1.3) * env(n, 20, 1500))


def arp(n=1800, rate=16574, f=880.0):
    t = np.arange(n) / rate
    x = np.sign(np.sin(2 * np.pi * f * t) + .4) * .6 + np.sin(2 * np.pi * f * t)
    x = np.convolve(x, np.ones(5) / 5, "same")
    return norm(x * env(n, 6, 420))


def flute(n=2048, rate=16574, f=880.0):
    """A soft held tone. Like the pads it loops on whole cycles, without a seam."""
    t = np.arange(n) / n
    c = round(f * n / rate)
    x = sum(a * np.sin(2 * np.pi * (c * h + d) * t + p)
            for h, a in ((1, 1), (2, .28), (3, .16), (4, .05)) for d, p in ((0, 0), (1, 1.1 * h)))
    return norm(x)


def noise(n, smooth=1):
    x = rng.uniform(-1, 1, n + smooth)
    return np.convolve(x, np.ones(smooth) / smooth, "valid")[:n]


def sweep(n, rate, f0, f1, shape=1.0):
    k = (np.arange(n) / n) ** shape
    return np.cumsum(f0 + (f1 - f0) * k) / rate * 2 * np.pi


def loopnoise(n, smooth):
    x = noise(n + 512, smooth)
    ramp = np.linspace(0, 1, 512)
    y = x[:n].copy()
    y[:512] = x[:512] * ramp + x[n:n + 512] * (1 - ramp)
    return norm(y)


R = 8287


def fx():
    """name -> (samples, loops, period, volume)"""
    s = {}
    n = 1024
    zap = np.sign(np.sin(sweep(n, R, 520, 520) + 2.4 * np.sin(np.arange(n) / n * 2 * np.pi * 16)))
    s["laser"] = (norm(zap * .5 + noise(n, 3) * .5), 1, 428, 26)
    n = 2200
    s["pick"] = (norm((np.sin(sweep(n, R, 660, 660)) * (np.arange(n) < 700) + np.sin(sweep(n, R, 990, 990)) * (np.arange(n) >= 700)) * env(n, 10, 1100)), 0, 428, 44)
    n = 4200
    x = np.sin(sweep(n, R, 160, 60, .4)) * env(n, 4, 500) + noise(n, 2) * env(n, 2, 160)
    y = np.sign(np.sin(sweep(n, R, 220, 880))) * .3 * env(n, 1500, 1600)
    s["build"] = (norm(x + y), 0, 400, 60)
    n = 1500
    s["error"] = (norm(np.sign(np.sin(sweep(n, R, 130, 110))) * env(n, 4, 900)), 0, 428, 36)
    n = 900                                 # a boot in sand: no hard edge
    s["step"] = (norm(noise(n, 9) * np.sin(np.linspace(0, np.pi, n)) ** 2), 0, 480, 7)
    s["jet"] = (loopnoise(2048, 4), 1, 330, 30)
    s["wind"] = (loopnoise(4096, 14), 1, 700, 34)
    s["rain"] = (loopnoise(2048, 1), 1, 260, 7)
    n = 6000
    s["boom"] = (norm(np.tanh(3 * noise(n, 10) * env(n, 6, 1500)) + np.sin(sweep(n, R, 90, 30, .5)) * env(n, 6, 1800)), 0, 520, 64)
    n = 300
    s["tick"] = (norm(np.sin(sweep(n, R, 1300, 1300)) * env(n, 3, 70)), 0, 428, 30)
    n = 2400
    s["drink"] = (norm(sum(np.roll(np.sin(sweep(n, R, 300, 900, .7)) * (np.arange(n) < 600) * env(n, 40, 260), k * 760) for k in range(3))), 0, 428, 44)
    n = 1600
    s["alarm"] = (norm(np.sign(np.sin(sweep(n, R, 880, 880))) * ((np.arange(n) // 400) % 2 == 0) * .6), 0, 428, 30)
    n = 9000
    x = 0
    for k, f in enumerate([440, 554.4, 659.3, 880, 1108.7]):
        e = np.roll(env(n, 20, 2600), k * 750) * (np.arange(n) >= k * 750)
        x = x + (np.sin(sweep(n, R, f, f)) + .3 * np.sin(sweep(n, R, 2 * f, 2 * f))) * e
    s["stage"] = (norm(x * np.minimum((n - np.arange(n)) / 1500, 1)), 0, 428, 60)
    return s


# instrument: samples, loops, period at reference note, reference midi note,
#             volume, attack per tick, decay per tick (volume in 1/16)
A2, A4 = 45, 69
INSTR = [
    (pad([0, 7, 12, 15, 19]), 1, 428, A2, 30, 24, 5),           # 0 minor chord
    (pad([0, 7, 12, 16, 19]), 1, 428, A2, 30, 24, 5),           # 1 major chord
    (pluck(), 0, 214, 81, 40, 1024, 0),                         # 2 bell
    (bass(), 0, 428, A2, 48, 1024, 0),                          # 3 bass
    (arp(), 0, 214, 81, 17, 1024, 0),                           # 4 arpeggio
    (flute(), 1, 214, 81, 26, 110, 3),                          # 5 flute
]
FIRST_NOTE = 40
STEP = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
BELL, FLUTE = 2, 5

# Four tunes. The player works out bass and arpeggio from the chords, so a tune
# is only a list of chords and a melody in eighth notes: '-' holds, '.' stops.
# bass, per row: 0 nothing, 1 root, 2 root softly, 3 octave, 4 fifth.
# arp, per row: 0 nothing, 1 root, 2 third, 3 fifth, 4 octave.
TUNES = [
    dict(name="KESSA", ticks=7, lead=BELL, echo=1,
         bass="1000002000300000", arp="1234323412343234",
         chords="""Am F C G Am F C Em Dm F Am G F G Am Am
                   F G Em Am F G C C Dm Em F Am Dm F E Am -""",
         melody="""
E5 - - C5 - - A4 - | C5 - A4 - F4 - - - | G4 - - E5 - D5 - C5 | D5 - - B4 - - - - |
E5 - - G5 - - A5 - | A5 - G5 - - F5 - C5 | E5 - - D5 - C5 - G4 | B4 - - - - - E5 - |
F5 - E5 - D5 - - A4 | C5 - - F5 - - E5 - | E5 - C5 - - - A4 - | B4 - D5 - - G5 - - |
A5 - - G5 - F5 - - | G5 - - D5 - B4 - - | C5 - B4 - A4 - - - | - - - - E5 - - - |
A5 - - - F5 - C5 - | B4 - - D5 - - G5 - | E5 - - B4 - - G4 - | A4 - C5 - E5 - - - |
F5 - - A5 - - C6 - | B5 - G5 - D5 - - - | E5 - - G5 - - E5 - | C5 - - - - - D5 - |
F5 - - D5 - - A4 - | G5 - - E5 - - B4 - | A5 - - F5 - - C5 - | E5 - - - C5 - A4 - |
D5 - F5 - A5 - - F5 | C5 - F5 - A5 - G5 - | G#5 - - E5 - - B4 - | A4 - - - - - - - | - - - - - - - -"""),

    dict(name="DUST ROAD", ticks=6, lead=FLUTE, echo=0,
         bass="1020102010301040", arp="1030402010304020",
         chords="""Dm Dm C C Bb Bb C C Dm Dm C C Bb C Dm Dm
                   F C Gm Dm Bb F C C F C Gm Dm Bb C Dm Dm -""",
         melody="""
A4 - - D5 - - E5 - | F5 - E5 - D5 - - . | E5 - - C5 - - G4 - | C5 - - - - . G4 - |
Bb4 - - D5 - - F5 - | F5 - D5 - Bb4 - - . | C5 - D5 - E5 - G5 - | E5 - - - - . - - |
A5 - - F5 - - D5 - | F5 - E5 - D5 - - . | G5 - - E5 - - C5 - | E5 - - - - . C5 - |
D5 - - F5 - - Bb4 - | E5 - D5 - C5 - - - | D5 - - - - - - - | - - . - - - - - |
C5 - F5 - A5 - - - | G5 - E5 - C5 - - . | Bb4 - D5 - G5 - - - | F5 - - - D5 - - . |
D5 - F5 - Bb5 - - - | A5 - F5 - C5 - - . | E5 - - G5 - - E5 - | C5 - - - - . - - |
A5 - - C6 - - A5 - | G5 - - - E5 - C5 - | D5 - - G5 - - Bb5 - | A5 - - - F5 - - . |
F5 - - D5 - - Bb4 - | C5 - - E5 - - G5 - | F5 - E5 - D5 - - - | - - - - . - - - | - - - - - - - -"""),

    dict(name="SLOW RAIN", ticks=9, lead=BELL, echo=1,
         bass="1000000000200000", arp="4000300020003000",
         chords="""C Em F C Am Em F G C Em F Fm C G C C
                   Am F C G F Fm C C -""",
         melody="""
G5 - - - - - E5 - | B4 - - - - - - - | A4 - - C5 - - F5 - | E5 - - - - - - - |
C5 - - - E5 - A5 - | G5 - - - - - E5 - | F5 - - C5 - - A4 - | D5 - - - - - - - |
E5 - - - - - G5 - | B5 - - - G5 - - - | A5 - - - F5 - C5 - | G#5 - - - F5 - C5 - |
E5 - - - G5 - - - | D5 - - - - - B4 - | C5 - - - - - - - | - - - - G5 - C6 - |
A5 - - - E5 - - - | F5 - - - C5 - - - | G5 - - E5 - - C5 - | D5 - - - B4 - - - |
A4 - - C5 - - F5 - | G#4 - - C5 - - F5 - | E5 - - - G5 - - - | C5 - - - - - - - | - - - - - - - -"""),

    dict(name="ROUND PLANET", ticks=7, lead=FLUTE, echo=0,       # a waltz
         bass="100020002000", arp="102030403020",
         chords="""G D Em C G D C D G D Em C Am D G G
                   Em Bm C G Em Bm Am D C D Bm Em Am D G G
                   C G Am Em C D G G -""",
         melody="""
B4 - - - D5 - | A4 - - - - . | G4 - B4 - E5 - | E5 - - - D5 - |
B4 - - - G5 - | F#5 - - - D5 - | E5 - - - C5 - | D5 - - - - . |
G5 - - - D5 - | F#5 - - - A5 - | G5 - E5 - B4 - | C5 - - - E5 - |
A5 - G5 - E5 - | F#5 - D5 - A4 - | G4 - - - - - | - - - . - - |
G5 - - - B5 - | F#5 - - - D5 - | E5 - - - G5 - | D5 - - - - . |
B4 - E5 - G5 - | F#5 - - - B4 - | C5 - - - E5 - | D5 - - - - . |
E5 - G5 - C6 - | A5 - - - F#5 - | B5 - - - F#5 - | G5 - - - E5 - |
C5 - E5 - A5 - | A5 - F#5 - D5 - | G5 - - - - - | - - - . - - |
E5 - - - C5 - | D5 - - - B4 - | C5 - E5 - A5 - | G5 - - - - . |
E5 - - - G5 - | F#5 - E5 - D5 - | G4 - - - - - | - - - . - - | - - - - - -"""),
]


def note(name):
    """C4 is 60; # and b as usual."""
    return 12 * (int(name[-1]) + 1) + STEP[name[0]] + name.count("#") - name[1:].count("b")


def chord(name):
    """The root, E2 to D#3, plus 128 for minor. '-' is silence."""
    if name == "-":
        return 0
    return (note(name.rstrip("m") + "2") - 40) % 12 + 40 + (128 if name.endswith("m") else 0)


def tunes():
    """For each tune: (ticks, rows a bar, bars, lead, echo, chords, melody, bass, arp)."""
    out = []
    for t in TUNES:
        bars = [b.split() for b in t["melody"].split("|")]
        rows = len(t["bass"])
        ch = [chord(c) for c in t["chords"].split()]
        assert len(bars) == len(ch) and all(len(b) * 2 == rows for b in bars), t["name"]
        mel = bytes({"-": 0, ".": 1}.get(n) if n in "-." else note(n) for b in bars for n in b)
        assert max(mel) <= 90 and len(t["arp"]) == rows
        out.append((t["ticks"], rows, len(ch), t["lead"], t["echo"], bytes(ch), mel,
                    bytes(map(int, t["bass"])), bytes(map(int, t["arp"]))))
    return out


def periods():
    """Paula periods for a sample that plays A2 at 428, from E2 up."""
    return [int(round(428 * 2 ** ((A2 - n) / 12))) for n in range(FIRST_NOTE, 67)]


def pcm(x):
    b = np.clip(np.round(x * 127), -128, 127).astype(np.int8).tobytes()
    return b + b"\0" * (len(b) & 1)


if __name__ == "__main__":
    f = fx()
    for t in tunes():
        print("tune: %d bars, %d seconds" % (t[2], t[0] * t[1] * t[2] / 50))
    print("instruments", sum(len(i[0]) for i in INSTR), "fx", sum(len(v[0]) for v in f.values()))
