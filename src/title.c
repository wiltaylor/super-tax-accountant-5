#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "player.h"
#include "level.h"

/* runs as a bank-6 overlay: main() maps bank 6 before calling title_run.
 * Never switch banks from code in this file. */
#pragma code-name ("BANK6_CODE")
#pragma rodata-name ("BANK6_RODATA")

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
    play_song(SONG_TITLE);

    while (1) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;

        {
        u8 trig = pad_trigger(0);
        /* Select alone opens the password screen; Select+Start is the
         * debug arena combo and falls through to the Start handler */
        if ((trig & PAD_SELECT) && !(pad_state(0) & (PAD_START | PAD_B))) {
            play_sfx(SFX_BLIP, 0);
            music_stop();
            return ST_PASSWORD;
        }
        if (trig & PAD_START) {
            play_sfx(SFX_START, 0);
            music_stop();
            g_lives = 3;
            g_world = 1;
            g_refund = 0;
            /* debug: Select+Start = entity arena (l5); B+Start = boss
             * arena (l6), d-pad picks the world (up=2 left=3 down=4 right=5) */
            g_level = 1;
            if (pad_state(0) & PAD_SELECT) {
                g_level = 5;
            } else if (pad_state(0) & PAD_B) {
                g_level = 6;
                if (pad_state(0) & PAD_UP) g_world = 2;
                else if (pad_state(0) & PAD_LEFT) g_world = 3;
                else if (pad_state(0) & PAD_DOWN) g_world = 4;
                else if (pad_state(0) & PAD_RIGHT) g_world = 5;
            }
            p_has_shield = 0;
            p_has_rocket = 0;
            return ST_GAME;
        }
        }

        /* blink PRESS START: hide/show by rewriting via the vram buffer
         * would need a buffer; cheap version: palette emphasis flicker */
        ++blink;
        pal_col(1, (blink & 32) ? 0x30 : 0x2d);
    }
}
