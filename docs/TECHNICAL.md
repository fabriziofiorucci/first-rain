# How First Rain works

This is for people who want to read or change the code. It assumes you know
what a bitplane is. File names refer to `src/` unless they start with `tools/`.

- [The machine we target](#the-machine-we-target)
- [Boot and memory](#boot-and-memory)
- [One frame](#one-frame)
- [The picture](#the-picture)
- [Copper](#copper)
- [Blitter](#blitter)
- [Sprites](#sprites)
- [Paula](#paula)
- [Saving to the floppy](#saving-to-the-floppy)
- [Game rules in numbers](#game-rules-in-numbers)
- [The asset pipeline](#the-asset-pipeline)
- [Changing things](#changing-things)
- [Pitfalls we met](#pitfalls-we-met)

## The machine we target

A PAL Amiga 500: 7.09 MHz 68000, OCS chips, 512 KB of chip RAM. No fast RAM,
no hard disk, no operating system once the game runs. All timing is counted in
raster lines: a PAL frame has 313, and 1 line is about 454 CPU cycles.

The game logic is C, compiled with GCC for the plain 68000. The parts where
cycles or hardware order matter are assembler: `boot.S`, `start.S`, `column.S`.

## Boot and memory

`boot.S` is the 1024-byte boot block. Kickstart loads it and calls it with an
open `trackdisk.device` request. It:

1. allocates one block of chip memory for the game image,
2. shows a Copper-only sunrise that climbs with the progress of the load,
3. reads the image from sector 2 on, one cylinder at a time, through the ROM,
4. disables the system, enters supervisor mode, copies a tiny mover to
   `$7F000` and lets it move the image down to `$1000`.

The image is linked for `$1000` (`link.ld`), so nothing needs relocating.
`start.S` clears the BSS, installs interrupt vectors and calls `main()`.

| Address | What | Size |
|---|---|---|
| `$000000` | exception vectors | 1 KB |
| `$001000` | code, constants and tables | 47,674 bytes |
| after it | graphics, samples, tunes, maps | 341,280 bytes |
| after it | BSS: 125,828 bytes in all, of which | |
| | scroll ring (3 planes, 704 x 208) | 54.9 KB |
| | panel (4 planes, 320 x 160) | 25.6 KB |
| | MFM track buffer | 13.6 KB |
| | decoded save track | 5.6 KB |
| | Copper lists | 13.7 KB |
| | object list | 4.1 KB |
| `$07F000` | stack, growing down from `$080000` | 4 KB |

`link.ld` refuses to link if the BSS would run into the stack.

## One frame

`frame()` in `main.c` and `game_frame()` in `game.c`:

```
vertical blank ── interrupt: count the frame, run the audio player
                  video_frame(): write scroll, pointers and sprites into the
                                 Copper list, which waits until line 20
                  game_frame():  input, walking, weather, vitals, planet
                  field_step():  compose at most 2 terrain columns
                  panel_refresh(): draw changed letters while there is time
                  sky_idle():    recolour Copper blocks while there is time
                  wait for the next vertical blank
```

Measured with `make PROFILE=1` in FS-UAE, a frame with machines, plants and
weather on screen uses about 160 of its 313 lines before `sky_idle()` takes the
rest, and no more than 280. Work that would not fit is spread out: the object list is walked in 43
slices per second, text and sky colours only get the time that scrolling
leaves over.

## The picture

```
 line 0  ┌──────────────────────────────┐
         │ clouds, stars   (or the logo)│  scroll: 1/8 speed + wind
 line 56 ├──────────────────────────────┤
         │ mountains                    │  scroll: 1/4 speed
line 124 ├──────────────────────────────┤
         │ desert, or the lake          │  1/4 speed, rippling
         │    ▄▄▄ terrain in front ▄▄▄  │  full speed
line 208 ├──────────────────────────────┤  <- moves up for the build menu
         │ panel, 16 colours            │
line 256 └──────────────────────────────┘
```

The playfield is **dual playfield** mode: two independent 3-plane pictures.
The back one holds the backdrop, the front one the terrain and everything on
it. Each has seven colours plus transparent, but the Copper changes the back
palette on every line pair, so a single screen shows far more than 16.

Terrain is not built from a small tile set. `tools/world.py` paints the whole
planet, 4096 pixels round, as one picture, then cuts it into 16x16 tiles and
keeps the unique ones. Deep rock repeats every 128 pixels and so folds up;
the surface does not repeat at all.

## Copper

`build()` in `video.c` writes the list once. Afterwards only the values inside
its MOVE instructions change; the code keeps pointers to them.

**All of it or nothing.** Scrolling to a new word needs new bitplane pointers
and a new `BPLCON1` in the same frame. The Copper starts at raster line 0, just
when the CPU does, and would take half of the old values and half of the new.
So the list opens with a WAIT for line 20. By then the CPU has written
everything, and the sprites, which start on line 25, are still in time.

**One block for every two lines.** A block waits for the end of the previous
line and then rewrites 6 to 9 colours in the horizontal blank.

**Gradients.** `sky_keys()` blends key colours for the four times of day and
four ages of the planet. `sky_group()` derives a block from them: sky colour
for that height, clouds mixed by how cloudy it is, mountains mixed with the
horizon colour the lower they are (that is the mist), rock darker with depth.
The hardware has 16 steps per channel, so the two lines of a block are rounded
differently, which dithers the gradient vertically.

**Three scroll speeds in one playfield.** At lines 56 and 124 the Copper loads
new bitplane pointers and a new `BPLCON1`. The bands do not overlap, so each
can move at its own speed.

**The lake.** From line 124 on, `BPL1MOD` is set to `-(stride + fetch)`. After
each line the bitplane DMA steps *back* one row, and the mountains appear
upside down. No pixel is copied. `BPLCON1` is rewritten on every line from a
sine table, which makes the reflection ripple. The colours are the mountain
colours mixed with water. When the rain comes, the desert picture first fades to
plain water colour; at that moment the pointers switch unseen, and then the
reflection fades in.

**Fading.** When you enter the cave, leave it, die or load a game,
`scene_fade()` copies the list into the memory of the disk's track buffer and
scales every colour MOVE from there, in 16 steps. Sky, ground and sprites all
get their colours from this list, so they fade as one. The next scene, the
astronaut included, is put in place while everything is black. Its colours are
first worked out in the copy, unseen.

**The sliding panel.** The panel has its own Copper list. To place it, the
first MOVE after the WAIT of line *n* is replaced by a write to `COPJMP2`.
Moving the panel is moving that one instruction, and the WAITs of the list it
jumps to. The menu is simply the lower part of the same panel picture, and the
HUD rides up with it.

**The console.** `tools/panel.py` paints the metal, the glass displays and the
slots as one picture and cuts it into 8x8 tiles. It also computes a palette for
each of the panel's 160 lines and stores only the differences. The Copper plays
them back: brushed metal that continues into the border, displays that glow
like a tube, and letters and gauges that go from bright to dark, all with the
same 16 colour registers. The letters themselves have one colour and a shadow.

## Blitter

Everything standing on the ground is on a 16-pixel grid. That makes the unit
of drawing a **column**: one word wide, 208 lines, three planes (`column.S`).

1. The CPU copies the 13 tiles of the column to an off-screen buffer.
2. For each object that covers the column, the Blitter cookie-cuts one word
   column of it over the tiles: `D = A·B + /A·C`, once per plane, all modulos
   zero, because objects are stored column by column with their mask first.
3. Two blits, one word wide and 624 lines high, push the finished column to
   the ring. All three planes go in one blit since they lie end to end.

**The ring.** The front playfield bitmap is 44 columns wide and holds the same
22 columns twice. The screen shows 21 of them starting at any position, so the
view can move for ever in both directions without copying the screen; the
planet is a real circle. A column is only ever replaced as a whole, so there is
no flicker and no second buffer.

**Animation** goes the same way: `anim_step()` marks one machine on screen as
changed and the normal path redraws its columns when nothing more urgent is
waiting. Growing grass, mined ore and new machines are also just "changed
columns". That is why growth sweeps over the screen in a wave.

## Sprites

| Channels | Use |
|---|---|
| 0-1 | the astronaut: attached pair, 15 colours, 26 pictures |
| 2-3 | rain, dust, birds, fireflies, meteors, the cutter's beam |
| 4-5 | the ringed giant, *behind* the clouds, tinted by the Copper |
| 6-7 | unused: fetching the extra word for smooth scrolling takes their DMA |

Weather costs no blits. A sprite's DMA list may hold several pictures below
each other; `fx.c` puts fourteen into each channel and moves them by rewriting
their control words.

The astronaut's colours 9 to 11 share registers with the giant. The Copper
restores them right below the giant, and the jetpack has a ceiling below that
line.

## Paula

`audio.c` runs in the vertical blank interrupt. Its four voices are a chord pad,
the melody, bass and arpeggio. The pads are one-second loops made only of
whole-cycle partials, so they have no seam, and slightly detuned ones, so they
shimmer.

- **Four tunes, four and a half minutes.** Stored as notes for every voice they
  would take 31 KB. Instead `sound.py` holds a list of chords and a melody for
  each; the player works out bass and arpeggio from the chords, row by row.
  That takes 1.3 KB in all.

  | Tune | Metre | Lead | Length |
  |---|---|---|---|
  | Kessa, the title theme | 4/4 | bell with echo | 73 s |
  | Dust Road | 4/4, brisk | flute | 63 s |
  | Slow Rain | 4/4, slow | bell with echo | 72 s |
  | Round Planet | a waltz | flute | 68 s |

- **Random order.** The theme comes first. After that every tune is played once,
  in random order, before any comes again, and never one twice in a row. The
  timing of the player's own actions feeds the random numbers.
- **The music grows with the planet.** A dead world has pads and a few bells.
  The bass joins with the blue sky, the arpeggio with the first moss.
- **No busy waiting.** A voice needs its DMA off for a moment before it can
  restart. The player spreads that over three interrupts: off; pointers and
  on; loop pointers. Everything is 20 ms late, evenly.
- **No clicks.** Cutting a voice while its wave is away from zero clicks. Before
  the next note, and at the end of a looping effect, the volume goes down over
  two interrupts first. Footsteps have no hard edge and never cut another sound.
- Sound effects borrow voice 3 from the arpeggio.

## Saving to the floppy

There is no operating system left to write a file, so `disk.c` drives the disk
hardware itself. The saved game is the `Game` struct followed by the object
list, 4,164 bytes, on track 158 (cylinder 79, lower head) as eleven standard
AmigaDOS sectors. Saving encodes the track in MFM, writes it in one turn, reads
it back and checks the checksums; it tries three times before giving up.

`tools/mkadf.py` makes sure the game image never reaches that cylinder.

## Game rules in numbers

All of these are tables at the top of `game.c`.

| Stage | Life needed | Also needs |
|---|---|---|
| Thin haze | 400 | |
| Blue sky | 1,500 | |
| Clouds | 4,000 | an algae tank |
| First rain | 9,000 | a deep tap |
| Lakes | 18,000 | |
| Moss | 34,000 | a spore tower |
| Meadows | 60,000 | a sun forge |
| Forest | 100,000 | an arboretum |
| Living world | 160,000 | |

| Machine | Energy | Life per second |
|---|---|---|
| Landing pod | +6 | |
| Solar panel / wind turbine / reactor | +4 / +12 / +80 | |
| Drill / heater / algae tank | -2 / -3 / -3 | 3 / 4 / 9 |
| Deep tap / sun forge | -20 / -24 | 40 / 65 |
| Spore tower / arboretum | -8 / -20 | 70 / 160 |
| Habitat / condenser / greenhouse / robot miner | -1 / -2 / -3 / -4 | |

When demand exceeds supply, output drops in proportion. Every rock gives three
pieces and grows back after two to three minutes. A day lasts about 4 minutes
47 seconds.

## The asset pipeline

No picture or sound file is stored in this repository. `tools/assets.py` draws
and synthesises everything with numpy and writes `build/assets.S`:

| Script | Makes |
|---|---|
| `tools/pix.py` | the drawing kit: shaded shapes, ordered dithering, bitplanes |
| `tools/world.py` | terrain, cave, clouds, mountains, desert |
| `tools/things.py` | machines, ore, plants, the astronaut, the giant |
| `tools/panel.py` | font, console, line colours, icons, logo |
| `tools/sound.py` | instruments, the tunes, sound effects |

`world.py`, `things.py` and `panel.py` can be run on their own with a file name
to get a contact sheet; for that they also need Pillow.

## Changing things

- **Balance**: `stage_at`, `stage_need`, `blueprints` and the `case` lines in
  `machines_work()`, all in `game.c`.
- **A new machine**: draw it in `things.py`, add it to `MACHINES`, add a
  blueprint. If it does something new, add a `case` in `machines_work()`.
- **The land**: the `LAND` list in `world.py`. Lakes appear wherever the ground
  is at line 176 or lower.
- **The tune**: `TUNE` and `CHORDS` in `sound.py`.
- **The sky**: the `k_...` tables in `video.c`.

A saved game holds raw structs. Change `Game` or `Obj` and old saves no longer
fit, so change `MAGIC` in `disk.c` too.

## Pitfalls we met

- GCC turns `(short)(x >> 8)` on a 32-bit variable in memory into a word read
  at an odd address. A 68000 stops dead. Use `whole()` from `types.h`;
  `tools/oddcheck.py` fails the build if one slips through.
- `%` and `/` on 32-bit values call a library loop that costs about two raster
  lines. `DIV16`, `MOD16` and `MUL16` compile to single instructions.
- If the screen turns solid red, the CPU took an unexpected exception. The
  stack pointer at that moment is stored at address `$100`.
