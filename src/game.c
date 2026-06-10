#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"

static const unsigned char game_bg_pal[16] = {
    0x0f, 0x30, 0x28, 0x21, /* pal 0: text (HUD) */
    0x0f, 0x27, 0x17, 0x30, /* pal 1: wood crates / brick */
    0x0f, 0x2d, 0x10, 0x30, /* pal 2: steel */
    0x0f, 0x21, 0x11, 0x30,
};

static const unsigned char game_spr_pal[16] = {
    0x0f, 0x27, 0x30, 0x01, /* pal 0: player — skin, shirt, navy suit */
    0x0f, 0x16, 0x30, 0x27, /* pal 1: enemies */
    0x0f, 0x2a, 0x30, 0x0f, /* pal 2: pickups */
    0x0f, 0x30, 0x10, 0x00,
};

unsigned char g_pad;
unsigned char g_trig;

unsigned char game_run(void)
{
    u8 sprid;

    ppu_off();
    oam_clear();
    load_bg_chr();
    load_spr_chr();
    pal_bg(game_bg_pal);
    pal_spr(game_spr_pal);
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    vram_adr(NAMETABLE_B);
    vram_fill(0, 1024);
    level_init_test();
    put_str(NTADR_A(1, 1), "WORLD 1-1  REFUND 0");

    player_init(40, 100);

    scroll(0, 0);
    ppu_on_all();

    DBG_WORLD = 1;
    DBG_LEVEL = 1;
    DBG_LIVES = 3;

    while (1) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;

        g_trig = pad_trigger(0);
        g_pad = pad_state(0);

        player_update();
        sprid = player_draw(0);
        oam_hide_rest(sprid);

        if (g_trig & PAD_SELECT) {
            return ST_TITLE;
        }
    }
}
