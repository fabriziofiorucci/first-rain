// ---------------------------------------------------------------------------
// boot.S - the 1024 byte boot block.
//
// Kickstart loads these two sectors, checks the checksum and calls us with
//   a1 = an open trackdisk.device IORequest,  a6 = ExecBase.
// We borrow the ROM's disk driver to pull the game image off the floppy, one
// cylinder at a time, while a Copper-only sunrise climbs up the screen. After
// that the operating system is switched off for good, the image is moved to
// its fixed home at $1000 and started.
//
// Position independent: Kickstart may put this code anywhere.
// IMAGE_SIZE is passed in by the Makefile (bytes, rounded up to a sector).
// ---------------------------------------------------------------------------
        .equ    DoIO,-456
        .equ    AllocMem,-198
        .equ    Disable,-120
        .equ    SuperState,-150
        .equ    CHUNK,11264             // one cylinder: 2 * 11 * 512
        .equ    CLSIZE,1024
        .equ    HOME,0x1000
        .equ    STUB,0x7f000

        .text
        .ascii  "DOS\0"
        .long   0                       // checksum, filled in by mkadf.py
        .long   880

boot:   move.l  4.w,a6                  // ExecBase, whatever a6 held
        move.l  a1,a4                   // a4 = IORequest
        move.l  #IMAGE_SIZE+CLSIZE,d0
        move.l  #0x10002,d1             // MEMF_CHIP | MEMF_CLEAR
        jsr     AllocMem(a6)
        tst.l   d0
        beq     fail
        move.l  d0,a3                   // a3 = copper list
        lea     CLSIZE(a3),a5           // a5 = image

        moveq   #0,d6                   // bytes loaded so far
        bsr     sunrise
        lea     0xdff000,a0
        move.w  #0x0020,0x96(a0)        // sprites off
        move.l  a3,0x80(a0)
        move.w  d0,0x88(a0)
        move.w  #0x8280,0x96(a0)        // copper on

load:   move.l  a4,a1
        move.w  #2,28(a1)               // CMD_READ
        move.l  #CHUNK,36(a1)
        move.l  #IMAGE_SIZE,d0
        sub.l   d6,d0
        cmp.l   #CHUNK,d0
        bcc.s   1f
        move.l  d0,36(a1)               // last, shorter piece
1:      lea     0(a5,d6.l),a0
        move.l  a0,40(a1)
        move.l  d6,d0
        add.l   #1024,d0                // the image follows the boot block
        move.l  d0,44(a1)
        jsr     DoIO(a6)
        tst.b   d0
        bne     fail
        add.l   #CHUNK,d6
        bsr     sunrise
        cmp.l   #IMAGE_SIZE,d6
        bcs.s   load

        move.l  a4,a1                   // motor off
        move.w  #9,28(a1)
        clr.l   36(a1)
        jsr     DoIO(a6)

        jsr     Disable(a6)             // goodbye, operating system
        jsr     SuperState(a6)
        move.w  #0x2700,sr
        lea     0xdff000,a0
        move.w  #0x7fff,0x9a(a0)
        move.w  #0x7fff,0x9c(a0)
        move.w  #0x7fff,0x96(a0)
        lea     0x80000,sp

        lea     mover(pc),a0            // the image may overlap us: finish
        lea     STUB,a1                 // the job from the top of memory
        moveq   #(mover_end-mover)/2-1,d0
2:      move.w  (a0)+,(a1)+
        dbra    d0,2b
        jmp     STUB

mover:  move.l  a5,a0                   // always moves downwards, so a plain
        lea     HOME,a1                 // ascending copy is safe
        move.l  #IMAGE_SIZE/4,d0
3:      move.l  (a0)+,(a1)+
        subq.l  #1,d0
        bne.s   3b
        jmp     HOME
mover_end:

fail:   move.w  #0x0f00,0xdff180
        bra.s   fail

// Build the copper list: 64 bands of 3 lines. The further the load, the higher
// the glow has climbed.
sunrise:
        movem.l d0-d5/a0-a1,-(sp)
        move.l  a3,a0
        move.l  #0x01000200,(a0)+       // no bitplanes
        move.l  #0x01800001,(a0)+
        moveq   #0x34,d0                // first raster line
        moveq   #0,d1                   // band
        move.l  d6,d2
        lsr.l   #8,d2
        mulu    #64,d2
        divu    #IMAGE_SIZE/256,d2      // 0..64
4:      move.w  d1,d3
        sub.w   #64,d3
        add.w   d2,d3                   // <0: still night
        bpl.s   5f
        moveq   #0,d3
5:      lsr.w   #1,d3
        cmp.w   #31,d3
        ble.s   6f
        moveq   #31,d3
6:      add.w   d3,d3
        move.b  d0,(a0)+                // WAIT line d0
        move.b  #0x07,(a0)+
        move.w  #0xfffe,(a0)+
        move.w  #0x0180,(a0)+
        lea     glow(pc),a1
        move.w  0(a1,d3.w),(a0)+
        addq.w  #3,d0
        addq.w  #1,d1
        cmp.w   #64,d1
        bne.s   4b
        move.l  #0xf407fffe,(a0)+
        move.l  #0x01800100,(a0)+       // the ground
        moveq   #-2,d0
        move.l  d0,(a0)+
        movem.l (sp)+,d0-d5/a0-a1
        rts

glow:   .word   0x001,0x001,0x002,0x102,0x102,0x103,0x203,0x203
        .word   0x213,0x303,0x313,0x413,0x413,0x513,0x523,0x623
        .word   0x623,0x723,0x732,0x832,0x832,0x942,0xa42,0xa52
        .word   0xb52,0xc62,0xc63,0xd73,0xe84,0xe95,0xfb6,0xfd8
