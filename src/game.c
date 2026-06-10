#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"

unsigned char g_pad;
unsigned char g_trig;
unsigned char g_lives;
unsigned char g_world;
unsigned char g_level;

static const unsigned char game_bg_pal[16] = {
    0x0f, 0x30, 0x28, 0x21, /* pal 0: text (HUD) */
    0x0f, 0x27, 0x17, 0x30, /* pal 1: wood crates / brick */
    0x0f, 0x2d, 0x10, 0x16, /* pal 2: steel girders */
    0x0f, 0x30, 0x2a, 0x16, /* pal 3: receipt paper */
};

static const unsigned char game_spr_pal[16] = {
    0x0f, 0x27, 0x30, 0x01, /* pal 0: player — skin, shirt, navy suit */
    0x0f, 0x16, 0x30, 0x27, /* pal 1: enemies */
    0x0f, 0x2a, 0x30, 0x0f, /* pal 2: pickups */
    0x0f, 0x30, 0x10, 0x00,
};

unsigned char game_run(void)
{
    u8 sprid;

    ppu_off();
    oam_clear();
    set_vram_update(NULL);
    load_bg_chr();
    load_spr_chr();
    pal_bg(game_bg_pal);
    pal_spr(game_spr_pal);
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    vram_adr(NAMETABLE_B);
    vram_fill(0, 1024);

    level_load(g_world, g_level);

    /* HUD in both nametables so it survives horizontal scrolling */
    {
        static char hud[27] = "WORLD 1-1  REFUND $000000";
        hud[6] = '0' + g_world;
        hud[8] = '0' + g_level;
        put_str(NTADR_A(1, 1), hud);
        put_str(NTADR_B(1, 1), hud);
    }

    player_init((u16)lvl_spawn_col << 4,
                ((lvl_spawn_row + 1) << 4) + MAP_TOP_PX - 24);

    /* shield glow: suit turns teal while the deduction shield is held */
    pal_col(0x13, p_has_shield ? 0x2c : 0x01);

    scroll(0, 0);
    ppu_on_all();

    DBG_WORLD = g_world;
    DBG_LEVEL = g_level;
    DBG_LIVES = g_lives;

    music_play(SONG_LEVEL);

    while (1) {
        ppu_wait_nmi();
        vbuf_reset();
        ++DBG_HEARTBEAT;

        g_trig = pad_trigger(0);
        g_pad = pad_state(0);

        player_update();
        ents_update();
        camera_update();
        hud_update();
        scroll(cam_x & 0x1ff, 0);

        pal_col(0x13, p_has_shield ? 0x2c : 0x01);

        sprid = player_draw(0);
        sprid = ents_draw(sprid);
        oam_hide_rest(sprid);

        /* death: enemy hit without protection, or fell into a pit */
        if (p_dead || ((p_y >> 4) > 235 && p_vy > 0)) {
            u8 i;
            music_play(SONG_DEATH);
            for (i = 0; i < 90; ++i) {
                ppu_wait_nmi();
                ++DBG_HEARTBEAT;
            }
            --g_lives;
            DBG_LIVES = g_lives;
            if (g_lives == 0) return ST_GAME_OVER;
            return ST_GAME;
        }

        /* reached the end of the level (or debug skip with Select) */
        if ((p_x >> 4) >= (((u16)lvl_width - 3) << 4) ||
            (g_trig & PAD_SELECT)) {
            music_stop();
            return ST_LEVEL_DONE;
        }
    }
}

unsigned char level_done_run(void)
{
    u8 i;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(10, 13), "AUDIT PASSED!");
    put_str(NTADR_A(8, 16), "DEDUCTIONS SECURED");
    scroll(0, 0);
    ppu_on_all();
    music_play(SONG_CLEAR);

    for (i = 0; i < 180; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
    }

    if (g_level >= 5) return ST_TITLE; /* test arena exits to title */
    ++g_level;
    if (g_level > 4) return ST_WORLD_CLEAR;
    return ST_GAME;
}

unsigned char world_clear_run(void)
{
    u8 i;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(8, 12), "W-2 WAREHOUSE CLEAR!");
    put_str(NTADR_A(6, 15), "THE AUDIT CONTINUES...");
    scroll(0, 0);
    ppu_on_all();

    for (i = 0; i < 240; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
    }
    /* next world arrives in M7; loop back to the title for now */
    return ST_TITLE;
}

unsigned char game_over_run(void)
{
    u8 i;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(11, 13), "GAME OVER");
    put_str(NTADR_A(7, 16), "THE IRS ALWAYS WINS");
    scroll(0, 0);
    ppu_on_all();

    for (i = 0; i < 240; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
    }
    return ST_TITLE;
}
