/* hw.h - the custom chip registers this game touches. */
#ifndef HW_H
#define HW_H
#include "types.h"

#define REG(o)   (*(volatile u16 *)(0xdff000 + (o)))
#define REGP(o)  (*(const void *volatile *)(0xdff000 + (o)))

/* raster line of the beam, 0 to 312 */
#define raster() ((u16)(*(volatile u32 *)0xdff004 >> 8) & 511)

#define DMACONR 0x002
#define VPOSR   0x004
#define VHPOSR  0x006
#define JOY1DAT 0x00c
#define ADKCONR 0x010
#define DSKBYTR 0x01a
#define INTREQR 0x01e
#define DSKPT   0x020
#define DSKLEN  0x024
#define COPCON  0x02e
#define BLTCON0 0x040
#define BLTSIZE 0x058
#define DSKSYNC 0x07e
#define COP1LC  0x080
#define COP2LC  0x084
#define COPJMP1 0x088
#define COPJMP2 0x08a
#define DIWSTRT 0x08e
#define DIWSTOP 0x090
#define DDFSTRT 0x092
#define DDFSTOP 0x094
#define DMACON  0x096
#define INTENA  0x09a
#define INTREQ  0x09c
#define ADKCON  0x09e
#define AUD(n)  (0x0a0 + (n) * 16)      /* +0 ptr, +4 len, +6 period, +8 volume */
#define BPLPT(n) (0x0e0 + (n) * 4)
#define BPLCON0 0x100
#define BPLCON1 0x102
#define BPLCON2 0x104
#define BPL1MOD 0x108
#define BPL2MOD 0x10a
#define SPRPT(n) (0x120 + (n) * 4)
#define COLOR(n) (0x180 + (n) * 2)

#define CIAA_PRA (*(volatile u8 *)0xbfe001)
#define CIAB_PRB (*(volatile u8 *)0xbfd100)
#endif
