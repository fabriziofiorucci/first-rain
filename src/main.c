/* main.c - title, story, game, ending. */
#include "hw.h"
#include "video.h"
#include "panel.h"
#include "game.h"
#include "audio.h"

static u8 sleeping;
#ifdef PROFILE
volatile u16 prof[16];
#endif

void pad_read(void)
{
    static u8 was_fire, was_up, was_down, was_esc;
    u16 j = REG(JOY1DAT);
    u8 esc = keys[0x45];
    pad.right = (j >> 1 & 1) | keys[0x4e] | keys[0x22];
    pad.left = (j >> 9 & 1) | keys[0x4f] | keys[0x20];
    pad.down = ((j >> 1 ^ j) & 1) | keys[0x4d] | keys[0x21];
    pad.up = ((j >> 9 ^ j >> 8) & 1) | keys[0x4c] | keys[0x11];
    pad.fire = (CIAA_PRA & 0x80 ? 0 : 1) | keys[0x40] | keys[0x44];
    pad.fire_hit = pad.fire && !was_fire;
    pad.up_hit = pad.up && !was_up;
    pad.down_hit = pad.down && !was_down;
    pad.esc_hit = esc && !was_esc;
    was_fire = pad.fire;
    was_up = pad.up;
    was_down = pad.down;
    was_esc = esc;
}

static u16 hit(u8 code)                 /* key pressed since the last look */
{
    if (last_key != code) return 0;
    last_key = 0;
    return 1;
}

static void frame(void)
{
    if (hit(0x37)) music_on ^= 1;               /* M */
    MARK(8);
    field_step();
    MARK(9);
    panel_refresh(0);
    MARK(10);
    sky_idle();
    wait_vbl();
    MARK(0);
    video_frame();
    MARK(1);
}

static void page(const char *const *s, const u8 *colour)
{
    u16 i;
    for (i = 0; s[i]; i++) if (s[i][0]) text_line(i, colour[i], s[i]);
}

static void no_sprites(void)
{
    sprite_man(0, 0, 0, 0);
    sprite_fx(0, 0);
    sprite_fx(1, 0);
}

/* The title is the real engine: the camera flies round the planet while its
 * whole future, from bare rock to forest, goes by. Returns 1 to continue. */
static u16 title(u16 can_load)
{
    static const char *const lines[] = {
        "A DEAD PLANET. A DRILL. PATIENCE.", "", "PRESS FIRE TO LAND ON KESSA", "", 0
    };
    static const u8 cols[] = { C_LIGHT, 0, C_YELLOW, 0 };
    u16 t = 0, i, go = 0;

    last_key = 0;
    sky.dark = 1;
    sky.scene = SCENE_TITLE;
    sky.tod = 60;
    sky.storm = 0;
    split = FIELD_H;
    no_sprites();
    game_new();
    for (i = 0; i < 6; i++) {
        static const u8 show[6][2] = { {T_WIND, 30}, {T_HABITAT, 42}, {T_DRILL, 52}, {T_ARBORETUM, 62}, {T_FORGE, 86}, {T_TAP, 140} };
        u16 ground, col = find_site(show[i][1], show[i][0], &ground);
        if (col != NONE) obj_add(show[i][0], col, ground);
    }
    grown = 0;
    sky_from_stage(0, 0);
    cam = 4096L * 64 + 20;
    panel_layout(LAYOUT_PAGE);
    page(lines, cols);
    if (can_load) text_line(3, C_CYAN, "F9: CONTINUE YOUR SAVED GAME");
    panel_refresh(1000);
    field_reset();
    music_layers(15);
    scene_fade(0);
    pad_read();
    while (!go) {
        pad_read();
        cam++;
        if (++t >= 9 * 256) t = 9 * 256;
        sky_from_stage(t >> 8, t & 255);
        if (grown != t >> 8) { grown = t >> 8; for (i = 0; i < 256; i += 16) field_dirty(i, 16); }
        if (!(t & 31)) sky.tod++;
        anim_step();
        frame();
        if (pad.fire_hit) go = 1;
        if (hit(0x58)) go = 2;
    }
    scene_fade(1);
    return go - 1;
}

static void wait_fire(void)
{
    do { pad_read(); frame(); } while (!pad.fire_hit);
}

static void story(void)
{
    static const char *const lines[] = {
        "KESSA, YEAR ZERO", "",
        "YOUR POD IS DOWN ON A DEAD PLANET.",
        "NO AIR. NO WATER. NO WAY HOME.", "",
        "MINE ORE. BUILD MACHINES. MAKE A SKY.",
        "WHEN KESSA LIVES, CALL THE ARK.", "",
        "LEFT, RIGHT  WALK       UP  JUMP, FLY   ",
        "HOLD FIRE    MINE, USE  DOWN  BUILD     ",
        "F5 SAVE   F9 LOAD   P PAUSE   M MUSIC   ", "",
        "THE POD REFILLS YOUR AIR AND STOWS ORE.", "",
        "PRESS FIRE", 0
    };
    static const u8 cols[] = { C_YELLOW, 0, C_WHITE, C_WHITE, 0, C_LIGHT, C_LIGHT, 0, C_CYAN, C_CYAN, C_CYAN, 0, C_ORANGE, 0, C_YELLOW };
    sky.scene = SCENE_PLANET;
    no_sprites();
    split = 96;
    panel_layout(LAYOUT_PAGE);
    page(lines, cols);
    panel_refresh(1000);
    scene_fade(0);
    wait_fire();
    scene_fade(1);
}

static void ending(void)
{
    static const char *const lines[] = {
        "THE ARK HAS HEARD YOU", "",
        "NINE THOUSAND SLEEPERS TURN TOWARDS",
        "A SMALL BLUE LIGHT.", "",
        "THERE IS RAIN ON THE WINDOWS OF THE POD.",
        "YOU LEAVE THE DOOR OPEN.", "",
        "MINUTES ON KESSA", "", "", "",
        "PRESS FIRE TO STAY A WHILE", 0
    };
    static const u8 cols[] = { C_YELLOW, 0, C_WHITE, C_WHITE, 0, C_CYAN, C_CYAN, 0, C_GREY, 0, 0, 0, C_YELLOW };
    u16 t = 0;
    fx_stop();
    fx_play(FX_STAGE);
    scene_fade(1);
    no_sprites();
    split = 96;
    sky.scene = SCENE_TITLE;
    sky.tod = 100;
    sky.storm = 0;
    panel_layout(LAYOUT_PAGE);
    page(lines, cols);
    number(9, 17, C_WHITE, g.seconds / 60, 4);
    panel_refresh(1000);
    scene_fade(0);
    do {
        pad_read();
        if (++t & 1) cam++;
        anim_step();
        frame();
    } while (!pad.fire_hit || t < 100);
    scene_fade(1);
    game_enter();
    sky_all();
    scene_fade(0);
}

static void notice(const char *s, u16 colour)
{
    text_line(R_MSG, colour, s);
    panel_refresh(100);
}

int main(void)
{
    u16 can_load = 1;
    audio_init();
    REG(INTENA) = 0xc028;               /* vertical blank and keyboard */
    video_init();
    for (;;) {
        u16 load = title(can_load);
        if (load && !disk_load()) load = 0;
        if (load) {
            world_relink();
        } else {
            game_new();
            game_enter();
            story();
        }
        game_enter();
        scene_fade(0);
        for (;;) {
            if (hit(0x19)) {                    /* P */
                sleeping = 1;
                notice("PAUSED", C_YELLOW);
                fx_stop();
                while (!hit(0x19)) frame();
                sleeping = 0;
                notice("", C_YELLOW);
            }
            if (hit(0x54)) {                    /* F5 */
                fx_stop();
                notice("SAVING...", C_YELLOW);
                notice(disk_save() ? "SAVED" : "THE DISK IS WRITE PROTECTED OR DAMAGED", C_YELLOW);
            }
            if (hit(0x58)) {                    /* F9 */
                fx_stop();
                notice("LOADING...", C_YELLOW);
                if (disk_load()) {
                    scene_fade(1);
                    world_relink();
                    game_enter();
                    scene_fade(0);
                } else notice("NO SAVED GAME ON THIS DISK", C_ORANGE);
            }
            if (hit(0x59)) break;               /* F10: back to the title */
            if (game_frame()) ending();
            frame();
        }
        fx_stop();
        scene_fade(1);
    }
}
