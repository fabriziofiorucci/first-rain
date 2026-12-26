#ifndef AUDIO_H
#define AUDIO_H
#include "types.h"
void audio_init(void);
void audio_tick(void);          /* called by the vertical blank interrupt */
void fx_play(u16 id);           /* one-shot, or loop until fx_stop() */
void fx_soft(u16 id);           /* one-shot that never interrupts anything */
void fx_loop(u16 id);           /* start a loop unless it already runs */
void fx_stop(void);             /* end the current loop */
void music_layers(u16 mask);    /* which of the four voices play */
extern volatile u8 music_on;
extern volatile u8 tune_now;            /* 0..TUNES-1 */
#endif
