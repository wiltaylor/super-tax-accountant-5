/* End-of-level / end-of-game screens. Bank-6 code overlay: main() maps
 * bank 6 before calling these. Never switch banks from code in this file. */

#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"

#pragma code-name ("BANK6_CODE")
#pragma rodata-name ("BANK6_RODATA")

static char pw_buf[9];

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

static const char *const world_names[5] = {
    "W-2 WAREHOUSE", "DEDUCTION DESERT", "LOOPHOLE LAGOON",
    "CAPITAL GAINS CASTLE", "I.R.S. HEADQUARTERS"
};

unsigned char world_clear_run(void)
{
    u8 i;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(6, 12), world_names[g_world - 1]);
    put_str(NTADR_A(13, 14), "CLEAR!");
    put_str(NTADR_A(6, 17), "THE AUDIT CONTINUES...");
    put_str(NTADR_A(8, 20), "BONUS REFUND LIFE!");
    {
        /* password resumes at the NEXT world */
        u8 w = g_world, l = g_level, v = g_lives;
        g_world = (w < 5) ? w + 1 : 5;
        g_level = 1;
        ++g_lives;
        pw_encode(pw_buf);
        g_world = w;
        g_level = l;
        g_lives = v;
        put_str(NTADR_A(7, 24), "PASSWORD:");
        put_str(NTADR_A(17, 24), pw_buf);
    }
    scroll(0, 0);
    ppu_on_all();
    play_song(SONG_CLEAR);

    for (i = 0; i < 240; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
    }

    ++g_lives; /* finishing a world earns a life */
    ++g_world;
    g_level = 1;
    if (g_world > 5) return ST_ENDING;
    return ST_GAME;
}


unsigned char ending_run(void)
{
    unsigned int i;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(5, 8), "THE PENALTY PHANTOM IS");
    put_str(NTADR_A(5, 10), "DEDUCTED FROM EXISTENCE!");
    put_str(NTADR_A(4, 14), "THE WORLD'S TAXES ARE SAFE");
    put_str(NTADR_A(7, 16), "ONCE MORE. UNTIL...");
    put_str(NTADR_A(9, 20), "SUPER TAX");
    put_str(NTADR_A(8, 22), "ACCOUNTANT 6?");
    put_str(NTADR_A(11, 26), "THE END");
    scroll(0, 0);
    ppu_on_all();
    play_song(SONG_TITLE);

    for (i = 0; i < 900; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
        if (pad_trigger(0) & PAD_START) break;
    }
    music_stop();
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
    {
        u8 v = g_lives;
        g_lives = 3;
        g_level = 1;
        pw_encode(pw_buf);
        g_lives = v;
        put_str(NTADR_A(7, 20), "PASSWORD:");
        put_str(NTADR_A(17, 20), pw_buf);
    }
    scroll(0, 0);
    ppu_on_all();

    for (i = 0; i < 240; ++i) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
    }
    return ST_TITLE;
}
