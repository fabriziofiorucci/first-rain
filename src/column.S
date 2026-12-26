// ---------------------------------------------------------------------------
// column.S - building one 16-pixel column of the front playfield.
//
// A column is composed off screen in `colbuf` (three planes of 208 words, one
// after another), then pushed to the scroll ring with two tall one-word-wide
// blits. The ring never shows a half-drawn column, so there is no flicker and
// no need for a second screen buffer.
// ---------------------------------------------------------------------------
#include "config.h"

        .macro  WAITBLIT
        btst    #6,0xdff002             // read twice: early Agnus bug
9:      btst    #6,0xdff002
        bne.s   9b
        .endm

        .text
        .globl  col_tiles, col_thing, col_push

// void col_tiles(const u16 *map)     13 tiles, top to bottom, by CPU
col_tiles:
        movem.l d2/a2-a4,-(sp)
        move.l  20(sp),a4
        WAITBLIT
        lea     colbuf,a1
        moveq   #12,d2
1:      moveq   #0,d0
        move.w  (a4)+,d0
        beq.s   3f
        mulu    #96,d0
        lea     tile_gfx,a0
        add.l   d0,a0
        lea     FIELD_H*2(a1),a2
        lea     FIELD_H*4(a1),a3
        .rept   8
        move.l  (a0)+,(a1)+
        .endr
        .rept   8
        move.l  (a0)+,(a2)+
        .endr
        .rept   8
        move.l  (a0)+,(a3)+
        .endr
        dbra    d2,1b
        bra.s   4f
3:      lea     FIELD_H*2(a1),a2        // tile 0 is empty sky
        lea     FIELD_H*4(a1),a3
        moveq   #0,d0
        .rept   8
        move.l  d0,(a1)+
        move.l  d0,(a2)+
        move.l  d0,(a3)+
        .endr
        dbra    d2,1b
4:      movem.l (sp)+,d2/a2-a4
        rts

// void col_thing(const u16 *gfx, long stride, long y, long h)
// gfx: h mask words, then h words for each plane, `stride` words apart.
// Cookie-cut into the column: D = A.B + /A.C
col_thing:
        movem.l d2-d3/a2,-(sp)
        move.l  16(sp),a0               // mask
        move.l  20(sp),d0
        add.l   d0,d0                   // bytes between planes
        move.l  24(sp),d1
        add.w   d1,d1
        lea     colbuf,a1
        add.w   d1,a1
        move.l  28(sp),d1
        lsl.w   #6,d1
        addq.w  #1,d1                   // BLTSIZE: h lines, one word
        lea     0xdff000,a2
        move.l  a0,d2
        move.l  d2,d3
        WAITBLIT
        move.l  #0x0fca0000,0x40(a2)
        moveq   #-1,d2
        move.l  d2,0x44(a2)             // no edge masks
        moveq   #0,d2
        move.l  d2,0x60(a2)             // all modulos zero
        move.l  d2,0x64(a2)
        moveq   #2,d2
1:      add.l   d0,d3
        WAITBLIT
        move.l  a1,0x48(a2)             // C
        move.l  d3,0x4c(a2)             // B
        move.l  a0,0x50(a2)             // A
        move.l  a1,0x54(a2)             // D
        move.w  d1,0x58(a2)
        lea     FIELD_H*2(a1),a1
        dbra    d2,1b
        movem.l (sp)+,d2-d3/a2
        rts

// void col_push(long slot)     copy the column to both halves of the ring
col_push:
        move.l  4(sp),d0
        add.w   d0,d0
        lea     ring,a0
        add.w   d0,a0
        lea     0xdff000,a1
        WAITBLIT
        move.l  #0x09f00000,0x40(a1)
        moveq   #-1,d0
        move.l  d0,0x44(a1)
        move.l  #RING_STRIDE-2,d0       // A modulo 0, D modulo stride - 2
        move.l  d0,0x64(a1)
        move.l  #colbuf,0x50(a1)
        move.l  a0,0x54(a1)
        move.w  #(FIELD_H*3)<<6|1,0x58(a1)
        lea     RING_COLS*2(a0),a0
        WAITBLIT
        move.l  #colbuf,0x50(a1)
        move.l  a0,0x54(a1)
        move.w  #(FIELD_H*3)<<6|1,0x58(a1)
        rts

        .bss
        .balign 4
colbuf: .skip   FIELD_H*2*3
