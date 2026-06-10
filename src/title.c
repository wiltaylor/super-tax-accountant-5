#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "player.h"

static const unsigned char title_pal[16] = {
    0x0f, 0x30, 0x28, 0x21, /* white / yellow / cyan on black */
    0x0f, 0x28, 0x16, 0x30,
    0x0f, 0x21, 0x11, 0x30,
    0x0f, 0x30, 0x10, 0x00
};

unsigned char title_run(void)
{
    u8 blink = 0;

    ppu_off();
    set_prg_bank(0);
    load_bg_chr();
    pal_bg(title_pal);
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);

    put_str(NTADR_A(13, 6), "SUPER");
    put_str(NTADR_A(8, 8), "TAX ACCOUNTANT 5");
    put_str(NTADR_A(6, 13), "SAVE THE DAY.");
    put_str(NTADR_A(6, 15), "SAVE THE DEDUCTIONS.");
    put_str(NTADR_A(10, 20), "PRESS START");
    put_str(NTADR_A(5, 26), "(C) 2026 TASE SOFTWARE");

    scroll(0, 0);
    ppu_on_all();
    music_play(SONG_TITLE);

    while (1) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;

        if (pad_trigger(0) & PAD_START) {
            sfx_play(SFX_START, 0);
            music_stop();
            g_lives = 3;
            g_world = 1;
            /* debug: Select+Start starts the entity test arena (w1l5) */
            g_level = (pad_state(0) & PAD_SELECT) ? 5 : 1;
            p_has_shield = 0;
            p_has_rocket = 0;
            return ST_GAME;
        }

        /* blink PRESS START: hide/show by rewriting via the vram buffer
         * would need a buffer; cheap version: palette emphasis flicker */
        ++blink;
        pal_col(1, (blink & 32) ? 0x30 : 0x2d);
    }
}
