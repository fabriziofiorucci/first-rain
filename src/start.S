// ---------------------------------------------------------------------------
// start.S - first code of the game image (linked at $1000), interrupt
// handlers, and the 32-bit arithmetic a 68000 does not have in hardware.
// ---------------------------------------------------------------------------
        .section .start,"ax"
        .globl  _start
_start: move.w  #0x2700,sr
        lea     0x80000,sp
        lea     _bss_start,a0
        lea     _bss_end,a1
1:      clr.l   (a0)+
        cmp.l   a1,a0
        bcs.s   1b
        lea     crash(pc),a1            // anything unexpected: stop, show red
        lea     8,a0
        moveq   #61,d0
2:      move.l  a1,(a0)+
        dbra    d0,2b
        move.l  #level2,0x68
        move.l  #level3,0x6c
        move.b  #0x7f,0xbfed01          // all CIA interrupts off ...
        move.b  #0x7f,0xbfdd00
        tst.b   0xbfed01
        tst.b   0xbfdd00
        move.b  #0x88,0xbfed01          // ... except the keyboard
        move.b  #0,0xbfee01
        move.w  #0x7fff,0xdff09c
        move.w  #0x2000,sr
        jsr     main
crash:  move.w  #0x2700,sr
        move.l  sp,0x100                // for a debugger: where the frame is
1:      move.w  #0x0f00,0xdff180
        bra.s   1b

        .text
// --- vertical blank: 50 times a second ---
level3: movem.l d0-d7/a0-a6,-(sp)
        move.w  0xdff01e,d0
        and.w   #0x0020,d0
        beq.s   1f
        addq.w  #1,frames
        jsr     audio_tick
1:      move.w  #0x0070,0xdff09c
        move.w  #0x0070,0xdff09c
        movem.l (sp)+,d0-d7/a0-a6
        rte

// --- keyboard ---
level2: movem.l d0-d1/a0,-(sp)
        move.b  0xbfed01,d0
        btst    #3,d0
        beq.s   2f
        move.b  0xbfec01,d0
        or.b    #0x40,0xbfee01          // handshake: hold the line low ...
        not.b   d0
        ror.b   #1,d0
        moveq   #0,d1
        move.b  d0,d1
        lea     keys,a0
        bclr    #7,d1
        bne.s   1f
        move.b  #1,0(a0,d1.w)
        move.b  d1,last_key
        bra.s   3f
1:      clr.b   0(a0,d1.w)
3:      moveq   #2,d1                   // ... for at least 85 microseconds
4:      move.b  0xdff006,d0
5:      cmp.b   0xdff006,d0
        beq.s   5b
        dbra    d1,4b
        and.b   #0xbf,0xbfee01
2:      move.w  #0x0008,0xdff09c
        move.w  #0x0008,0xdff09c
        movem.l (sp)+,d0-d1/a0
        rte

// --- 32-bit multiply and divide, called by compiled C ---
        .globl  __mulsi3, __udivsi3, __umodsi3, __divsi3, __modsi3
__mulsi3:
        move.w  4(sp),d0
        mulu    10(sp),d0
        move.w  6(sp),d1
        mulu    8(sp),d1
        add.w   d1,d0
        swap    d0
        clr.w   d0
        move.w  6(sp),d1
        mulu    10(sp),d1
        add.l   d1,d0
        rts

divide: // d0 / d1 -> d0 quotient, d1 remainder (unsigned)
        movem.l d2-d3,-(sp)
        moveq   #0,d2
        moveq   #31,d3
1:      add.l   d0,d0
        addx.l  d2,d2
        cmp.l   d1,d2
        bcs.s   2f
        sub.l   d1,d2
        addq.l  #1,d0
2:      dbra    d3,1b
        move.l  d2,d1
        movem.l (sp)+,d2-d3
        rts
__udivsi3:
        move.l  4(sp),d0
        move.l  8(sp),d1
        bra.s   divide
__umodsi3:
        move.l  4(sp),d0
        move.l  8(sp),d1
        bsr.s   divide
        move.l  d1,d0
        rts
__divsi3:
        move.l  4(sp),d0
        move.l  8(sp),d1
        move.l  d2,-(sp)
        move.l  d0,d2
        eor.l   d1,d2
        tst.l   d0
        bpl.s   1f
        neg.l   d0
1:      tst.l   d1
        bpl.s   2f
        neg.l   d1
2:      bsr.s   divide
        tst.l   d2
        bpl.s   3f
        neg.l   d0
3:      move.l  (sp)+,d2
        rts
__modsi3:
        move.l  4(sp),d0
        move.l  8(sp),d1
        bpl.s   1f
        neg.l   d1
1:      tst.l   d0
        bpl.s   2f
        neg.l   d0
        bsr     divide
        move.l  d1,d0
        neg.l   d0
        rts
2:      bsr     divide
        move.l  d1,d0
        rts

        .bss
        .globl  frames, keys, last_key
        .balign 2
frames: .skip   2
keys:   .skip   128
last_key: .skip 2
