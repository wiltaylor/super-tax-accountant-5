/* End-of-level / end-of-game screens. Bank-6 code overlay: main() maps
 * bank 6 before calling these. Never switch banks from code in this file. */

#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"

#pragma code-name ("BANK6_CODE")
#pragma rodata-name ("BANK6_RODATA")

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
    play_song(SONG_CLEAR);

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
