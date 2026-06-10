#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"
#include "boss.h"

unsigned char g_pad;
unsigned char g_trig;
unsigned char g_lives;
unsigned char g_world;
unsigned char g_level;

/* per-world background palettes: same tiles, different worlds */
static const unsigned char world_bg_pal[5][16] = {
    { 0x0f, 0x30, 0x28, 0x21,   /* W1 W-2 Warehouse: wood */
      0x0f, 0x27, 0x17, 0x30,
      0x0f, 0x2d, 0x10, 0x16,
      0x0f, 0x30, 0x2a, 0x16 },
    { 0x0f, 0x30, 0x28, 0x21,   /* W2 Deduction Desert: sand */
      0x0f, 0x28, 0x18, 0x30,
      0x0f, 0x37, 0x17, 0x06,
      0x0f, 0x30, 0x2a, 0x16 },
    { 0x0f, 0x30, 0x28, 0x21,   /* W3 Loophole Lagoon: water */
      0x0f, 0x2c, 0x1c, 0x30,
      0x0f, 0x21, 0x11, 0x2b,
      0x0f, 0x30, 0x2a, 0x16 },
    { 0x0f, 0x30, 0x28, 0x21,   /* W4 Capital Gains Castle: stone+gold */
      0x0f, 0x10, 0x00, 0x28,
      0x0f, 0x28, 0x18, 0x16,
      0x0f, 0x30, 0x2a, 0x16 },
    { 0x0f, 0x30, 0x28, 0x21,   /* W5 IRS Headquarters: red tape */
      0x0f, 0x16, 0x06, 0x30,
      0x0f, 0x00, 0x2d, 0x16,
      0x0f, 0x30, 0x2a, 0x16 },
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
    u8 boss_hud = 0xff; /* last boss hp drawn to the HUD */

    ppu_off();
    oam_clear();
    set_vram_update(NULL);
    load_bg_chr();
    load_spr_chr();
    pal_bg(world_bg_pal[g_world - 1]);
    pal_spr(game_spr_pal);
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    vram_adr(NAMETABLE_B);
    vram_fill(0, 1024);

    level_load(g_world, g_level);
    boss_reset();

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

    play_song(g_world >= 3 ? SONG_LEVEL2 : SONG_LEVEL);

    while (1) {
        ppu_wait_nmi();
        vbuf_reset();
        ++DBG_HEARTBEAT;

        g_trig = pad_trigger(0);
        g_pad = pad_state(0);

        player_update();
        ents_update();
        boss_update();
        camera_update();
        hud_update();
        scroll(cam_x & 0x1ff, 0);

        pal_col(0x13, p_has_shield ? 0x2c : 0x01);

        sprid = player_draw(0);
        sprid = ents_draw(sprid);
        sprid = boss_draw(sprid);
        oam_hide_rest(sprid);

        /* boss fight: starts when the camera reaches the arena */
        if ((lvl_flags & 1) && !boss_done) {
            if (!boss_active && cam_x >= cam_max) {
                boss_start();
                {
                    static const char *const boss_names[5] = {
                        "AUDITRON", "TURBO TAXMAN", "AUDITRON MK2",
                        "TURBO TAXMAN", "PENALTY PHANTOM"
                    };
                    hud_queue_text(1, 2, boss_names[g_world - 1]);
                }
                boss_hud = 0xff;
            }
            DBG_STATE = boss_active ? ST_BOSS : ST_GAME;
            if (boss_active && boss_hud != boss_hp) {
                static char hpstr[3] = "00";
                boss_hud = boss_hp;
                hpstr[0] = (boss_hp > 9) ? '1' : ' ';
                hpstr[1] = '0' + (boss_hp > 9 ? boss_hp - 10 : boss_hp);
                hud_queue_text(17, 2, hpstr);
            }
        }
        if (boss_done && boss_hud != 0xfe) {
            boss_hud = 0xfe;
            hud_queue_text(1, 2, "                  ");
        }

        /* death: enemy hit without protection, or fell into a pit */
        if (p_dead || ((p_y >> 4) > 235 && p_vy > 0)) {
            u8 i;
            play_song(SONG_DEATH);
            for (i = 0; i < 90; ++i) {
                ppu_wait_nmi();
                ++DBG_HEARTBEAT;
            }
            --g_lives;
            DBG_LIVES = g_lives;
            if (g_lives == 0) return ST_GAME_OVER;
            return ST_GAME;
        }

        /* reached the end of the level (or debug skip with Select);
         * boss levels end only when the boss is down */
        if (boss_done ||
            (!(lvl_flags & 1) &&
             (p_x >> 4) >= (((u16)lvl_width - 3) << 4)) ||
            (g_trig & PAD_SELECT)) {
            music_stop();
            return ST_LEVEL_DONE;
        }
    }
}
