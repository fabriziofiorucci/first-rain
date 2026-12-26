#ifndef TYPES_H
#define TYPES_H
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;

/* Whole part of a 24.8 number. The empty asm pins the value in a register:
 * otherwise GCC reads (s16)(x >> 8) straight from memory as a word at an odd
 * address, which a 68000 answers with an address error. */
static inline s32 whole(s32 v)
{
    __asm__("" : "+d"(v));
    return v >> 8;
}

/* One DIVU instruction instead of a library call. The quotient must fit in 16
 * bits. Result: remainder in the high word, quotient in the low word. */
static inline u32 divu(u32 a, u16 b)
{
    __asm__("divu.w %1,%0" : "+d"(a) : "dm"(b) : "cc");
    return a;
}
#define DIV16(a, b) ((u16)divu(a, b))
#define MOD16(a, b) ((u16)(divu(a, b) >> 16))
#define MUL16(a, b) ((u32)(u16)(a) * (u16)(b))

/* make PROFILE=1: note the raster line at which each part of a frame ends. */
#ifdef PROFILE
extern volatile u16 prof[16], frames;
#define MARK(n) (prof[n] = (u16)((*(volatile u32 *)0xdff004 >> 8) & 511) + (frames << 10))
#else
#define MARK(n) ((void)0)
#endif
#endif
