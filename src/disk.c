/* disk.c - saving to the game disk with no operating system around.
 *
 * The game image never reaches the last cylinder, so track 158 (cylinder 79,
 * lower head) belongs to the saved game. It is written as eleven ordinary
 * AmigaDOS sectors, MFM encoded here, and read back to verify.
 */
#include "hw.h"
#include "game.h"

#define TRACK       158
#define SECTORS     11
#define MFM_SECTOR  544                 /* words */
#define GAP         250                 /* words before the first sector */
#define READ_WORDS  6800                /* a whole turn plus one sector */
#define MAGIC       0x4b455331UL        /* "KES1" */
#define M           0x55555555UL

/* everything must fit on one track */
typedef char fits[sizeof(Game) + sizeof objs <= SECTORS * 512 ? 1 : -1];

u32 track_buffer[READ_WORDS / 2 + 4];     /* scene_fade() borrows it */
#define mfm track_buffer
static u32 data[SECTORS * 128];
static u8 port = 0xff;                  /* shadow of the drive control lines */
static u8 cylinder;

static u16 line(void) { return (u16)(*(volatile u32 *)0xdff004 >> 8) & 511; }

static void wait_ms(u16 ms)
{
    u16 n = ms * 16, l = line();
    while (n--) {
        while (line() == l) ;
        l = line();
    }
}

static void drive(u8 v) { port = v; CIAB_PRB = v; }

static void motor(u16 on)
{
    drive(on ? 0x7f : 0xff);            /* the motor line is latched ... */
    drive(port & ~0x08);                /* ... when drive 0 gets selected */
    if (on) {
        u16 n = 60;
        while (n-- && (CIAA_PRA & 0x20)) wait_ms(10);
    } else drive(0xff);
}

static void step(u16 inward)
{
    drive(inward ? port & ~0x02 : port | 0x02);
    drive(port & ~0x01);
    drive(port | 0x01);
    wait_ms(4);
}

static void seek(void)
{
    u16 n = 90;
    while ((CIAA_PRA & 0x10) && n--) step(0);           /* out to track 0 */
    wait_ms(16);
    for (cylinder = 0; cylinder < TRACK / 2; cylinder++) step(1);
    drive(port | 0x04);                                 /* lower head */
    wait_ms(20);
}

/* Move one track between memory and disk. Returns 0 on timeout. */
static u16 transfer(void *mem, u16 words, u16 write)
{
    u16 n = 1000;
    REG(DSKLEN) = 0x4000;
    REG(ADKCON) = 0x7f00;
    REG(ADKCON) = write ? 0xb100 : 0x9500;      /* precompensation / word sync */
    REG(DSKSYNC) = 0x4489;
    REGP(DSKPT) = mem;
    REG(INTREQ) = 0x0002;
    REG(DMACON) = 0x8210;
    words |= write ? 0xc000 : 0x8000;
    REG(DSKLEN) = words;
    REG(DSKLEN) = words;                        /* twice, or it does not start */
    while (!(REG(INTREQR) & 2) && --n) wait_ms(1);
    REG(DSKLEN) = 0x4000;
    REG(DMACON) = 0x0010;
    if (write) wait_ms(3);                      /* let the erase head finish */
    return n;
}

/* Data bits of v, spread out, with the clock bits MFM wants between them. */
static u32 *put(u32 *d, u32 bits)
{
    u32 prev = ((u16 *)d)[-1];
    bits &= M;
    bits |= ~((bits << 1) | (bits >> 1) | (prev << 31)) & ~M;
    *d = bits;
    return d + 1;
}

static u32 *put2(u32 *d, u32 v)                 /* odd bits, then even bits */
{
    d = put(d, v >> 1);
    return put(d, v);
}

static u16 encode(void)
{
    u32 *d = mfm;
    u16 s, i;
    for (i = 0; i < GAP / 2; i++) *d++ = 0xaaaaaaaaUL;
    for (s = 0; s < SECTORS; s++) {
        const u32 *src = data + s * 128;
        u32 info = 0xff000000UL | (u32)TRACK << 16 | s << 8 | (SECTORS - s), sum;
        d = put(d, 0);
        *d++ = 0x44894489UL;
        d = put2(d, info);
        for (i = 0; i < 8; i++) d = put(d, 0);  /* sector label, unused */
        d = put2(d, ((info >> 1) ^ info) & M);
        for (sum = 0, i = 0; i < 128; i++) sum ^= src[i] ^ (src[i] >> 1);
        d = put2(d, sum & M);
        for (i = 0; i < 128; i++) d = put(d, src[i] >> 1);
        for (i = 0; i < 128; i++) d = put(d, src[i]);
    }
    d = put(d, 0);
    d = put(d, 0);
    return (u16)((u16 *)d - (u16 *)mfm);
}

static u32 get2(const u16 *p, u16 gap)          /* gap: longs between halves */
{
    u32 odd = (u32)p[0] << 16 | p[1], even = (u32)p[gap * 2] << 16 | p[gap * 2 + 1];
    return (odd & M) << 1 | (even & M);
}

static u16 decode(void)                         /* 1 when all sectors are good */
{
    const u16 *p = (const u16 *)mfm, *end = p + READ_WORDS - MFM_SECTOR;
    u16 have = 0, i;
    while (p < end) {
        u32 info, sum, want, v;
        u16 s;
        if (*p != 0x4489 && p != (const u16 *)mfm) { p++; continue; }
        while (*p == 0x4489) p++;
        info = get2(p, 1);
        s = info >> 8 & 0xff;
        if (info >> 24 != 0xff || (info >> 16 & 0xff) != TRACK || s >= SECTORS) { p++; continue; }
        want = get2(p + 24, 1);
        for (sum = 0, i = 0; i < 128; i++) {
            v = get2(p + 28 + i * 2, 128);
            data[s * 128 + i] = v;
            sum ^= v ^ (v >> 1);
        }
        if ((sum & M) == (want & M)) have |= 1 << s;
        p += 28 + 512;
    }
    return have == (1 << SECTORS) - 1;
}

static u16 read_track(void)
{
    u16 tries;
    for (tries = 0; tries < 4; tries++)
        if (transfer(mfm, READ_WORDS, 0) && decode()) return 1;
    return 0;
}

/* The saved game is `g` followed by the whole object list. */
static void copy(void *to, const void *from, u16 bytes)
{
    u16 *d = to;
    const u16 *s = from;
    bytes >>= 1;
    while (bytes--) *d++ = *s++;
}

u16 disk_save(void)
{
    u16 ok = 0, tries, words;
    g.magic = MAGIC;
    *(volatile u8 *)0xbfd300 = 0xff;
    motor(1);
    seek();
    if (CIAA_PRA & 0x08) {                      /* not write protected */
        for (tries = 0; tries < 3 && !ok; tries++) {
            copy(data, &g, sizeof g);
            copy((u8 *)data + sizeof g, objs, sizeof objs);
            words = encode();
            ok = transfer(mfm, words, 1) && read_track() && data[0] == MAGIC;
        }
    }
    motor(0);
    return ok;
}

u16 disk_load(void)
{
    u16 ok;
    *(volatile u8 *)0xbfd300 = 0xff;
    motor(1);
    seek();
    ok = read_track() && data[0] == MAGIC;
    motor(0);
    if (ok) {
        copy(&g, data, sizeof g);
        copy(objs, (u8 *)data + sizeof g, sizeof objs);
    }
    return ok;
}
