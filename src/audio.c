/* audio.c - a four-voice player for Paula.
 *
 * Restarting a voice needs its DMA to be off for a moment. Instead of busy
 * waiting, each voice walks through a three-step start, one step per vertical
 * blank: DMA off, then pointers and DMA on, then the loop pointers. All voices
 * are 20 ms late together, which nobody hears, and it costs no raster time.
 *
 * Cutting a sounding voice clicks, so voices are faded for two ticks first:
 * before the next note, and at the end of a looping effect.
 *
 * Sound effects borrow voice 3. While one plays the tune's arpeggio is muted.
 */
#include "hw.h"
#include "audio.h"
#include "assets.h"

extern volatile u16 frames;

#define FXV 3

typedef struct { u16 period; u8 instr, vol, stop; } Cell;    /* stop: fall silent */

typedef struct {
    const Sound *s;
    u16 period;
    u16 peak;                   /* target volume, 1/16 steps */
    s16 vol;
    u8 step;                    /* 0 idle, 1 waiting to start, 2 set loop */
    u8 falling;
    u8 fade;                    /* ticks left of a quick fade-out */
} Voice;

static Voice voice[4];
static const u16 *silence;
static u8 row_tick;
static u16 layers;
static u8 fx_time, fx_looping, fx_id;
volatile u8 music_on = 1;
volatile u8 tune_now;
static u16 dice;                        /* random numbers for next_tune() */

static const Tune *tune;
static u16 bar, row;
static Cell next[4];                    /* the coming row */
static u8 unheard;                      /* a bit for each tune still to play */

static u16 quiet_word[2];

static void trigger(u16 n, const Sound *s, u16 period, u16 vol)
{
    Voice *v = &voice[n];
    REG(DMACON) = 1 << n;
    v->s = s;
    v->period = period;
    v->peak = (s->vol * vol) >> 2;      /* vol 0..64 -> 1/16 steps */
    v->vol = s->attack >= 1024 ? v->peak : 0;
    v->falling = 0;
    v->fade = 0;
    v->step = 1;
}

void audio_init(void)
{
    u16 i;
    silence = quiet_word;
    REG(ADKCON) = 0x00ff;               /* no modulation */
    for (i = 0; i < 4; i++) {
        REG(AUD(i) + 8) = 0;
        voice[i].step = 0;
    }
    tune = &tunes[0];                   /* the theme comes first */
    tune_now = 0;
    unheard = (1 << TUNES) - 2;
    bar = row = row_tick = 0;
}

void music_layers(u16 mask) { layers = mask; }

static void fx_start(u16 id, u8 looping)
{
    const Sound *s = &effects[id];
    dice += REG(VHPOSR) + frames;       /* the player's timing decides the tunes */
    REG(INTENA) = 0x0020;
    trigger(FXV, s, s->period, 64);
    fx_id = id;
    fx_looping = looping;
    /* length in ticks = samples * period / 70938 */
    fx_time = looping ? 1 : (u16)(((u32)s->len * 2 * s->period) / 70938UL) + 2;
    REG(INTENA) = 0x8020;
}

void fx_play(u16 id) { fx_start(id, 0); }

void fx_soft(u16 id)
{
    if (fx_time || fx_looping || (music_on && (layers & 1 << FXV))) return;
    fx_start(id, 0);
}

void fx_loop(u16 id)
{
    if (fx_looping && fx_id == id) return;
    if (!fx_looping && fx_time) return;         /* let a one-shot finish */
    fx_start(id, 1);
}

void fx_stop(void)
{
    if (!fx_looping) return;
    REG(INTENA) = 0x0020;
    fx_looping = 0;
    fx_time = 3;
    voice[FXV].fade = 2;
    REG(INTENA) = 0x8020;
}

/* Every tune is heard once, in random order, before any of them comes again,
 * and never the same one twice in a row. */
static void next_tune(void)
{
    u16 n;
    if (!unheard) unheard = (1 << TUNES) - 1;
    dice += REG(VHPOSR);
    do {
        dice = dice * 25173u + 13849u;
        n = dice >> 14;                 /* 0..3 */
    } while (n >= TUNES || n == tune_now || !(unheard >> n & 1));
    unheard &= ~(1 << n);
    tune_now = n;
    tune = &tunes[n];
    bar = row = 0;
}

static void cell(u16 voice, u16 note, u16 instr, u16 vol)
{
    Cell *c = &next[voice];
    if (instr != 0 && instr != 1 && instr != 3) note -= 24;     /* sampled two octaves up */
    c->period = note_period[note - FIRST_NOTE];
    c->instr = instr;
    c->vol = vol;
}

/* Work out the four voices of the coming row from chords and melody. */
static void arrange(void)
{
    static const u8 bass_vol[5] = { 0, 64, 44, 56, 48 }, bass_add[5] = { 0, 0, 0, 12, 7 };
    const u8 *m = tune->melody + (bar * tune->rows >> 1);
    u16 chord, root, minor, i, at = bar * tune->rows + row, n;

    for (i = 0; i < 4; i++) next[i].period = next[i].stop = 0;
    chord = tune->chords[bar];
    root = chord & 127;
    minor = chord >> 7;
    if (chord) {
        if (!row) cell(0, root, minor ? 0 : 1, 64);
        if ((n = tune->bass[row])) cell(2, root + bass_add[n], 3, bass_vol[n]);
        if ((n = tune->arp[row]))
            cell(3, root + (root < 43 ? 36 : 24) + (n == 1 ? 0 : n == 2 ? 4 - minor : n == 3 ? 7 : 12), 4, row & 3 ? 38 : 64);
    } else if (!row) for (i = 0; i < 4; i++) next[i].stop = 1;

    n = row & 1 ? 0 : m[row >> 1];
    if (n > 1) cell(1, n, tune->lead, 64);
    else if (n) next[1].stop = 1;
    else if (tune->echo && row & 1) {   /* echoes in the gaps, 3 and 6 rows late */
        if (at >= 3 && (n = tune->melody[(at - 3) >> 1]) > 1) cell(1, n, tune->lead, 26);
    } else if (tune->echo && at >= 6 && (n = tune->melody[(at - 6) >> 1]) > 1) cell(1, n, tune->lead, 12);
}

static void hush(u16 n)
{
    REG(AUD(n) + 8) = 0;
    REG(DMACON) = 1 << n;
    voice[n].step = 0;
    voice[n].s = 0;
}

void audio_tick(void)
{
    u16 i;

    for (i = 0; i < 4; i++) {           /* finish starts begun last tick */
        Voice *v = &voice[i];
        const Sound *s = v->s;
        if (v->step == 2) {
            if (s->loop) {
                REGP(AUD(i)) = s->data;
                REG(AUD(i) + 4) = s->len;
            } else {
                REGP(AUD(i)) = silence;
                REG(AUD(i) + 4) = 1;
            }
            v->step = 0;
        } else if (v->step == 1) {
            REGP(AUD(i)) = s->data;
            REG(AUD(i) + 4) = s->len;
            REG(AUD(i) + 6) = v->period;
            REG(AUD(i) + 8) = v->vol >> 4;
            REG(DMACON) = 0x8200 | (1 << i);
            v->step = 2;
        }
        if (s && v->step != 1) {        /* envelope */
            if (!v->falling) {
                v->vol += s->attack;
                if (v->vol >= (s16)v->peak) { v->vol = v->peak; v->falling = 1; }
            } else if (s->decay && v->vol > (s16)(v->peak >> 1)) {
                v->vol -= s->decay;
            }
            REG(AUD(i) + 8) = v->fade == 2 ? v->vol >> 5 : v->fade ? 0 : v->vol >> 4;
            if (v->fade > 1) v->fade--;
        }
    }

    if (fx_time && !fx_looping && !--fx_time) hush(FXV);

    if (++row_tick == tune->ticks - 2) {        /* make room for the next notes */
        arrange();
        for (i = 0; i < 4; i++)
            if ((next[i].period || next[i].stop) && !(i == FXV && (fx_time || fx_looping))) voice[i].fade = 2;
    }
    if (row_tick < tune->ticks) return;
    row_tick = 0;
    for (i = 0; i < 4; i++) {
        const Cell *c = &next[i];
        if (!c->period && !c->stop) continue;
        if (i == FXV && (fx_time || fx_looping)) continue;
        if (c->stop || !music_on || !(layers >> i & 1)) {
            if (voice[i].s) hush(i);
            continue;
        }
        trigger(i, &instruments[c->instr], c->period, c->vol);
    }
    if (++row == tune->rows) {
        row = 0;
        if (++bar == tune->bars) next_tune();
    }
}
