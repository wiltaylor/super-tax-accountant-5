/* Boss framework + The Auditron (robot filing cabinet).
 * One boss implementation so far; per-boss behavior becomes a switch on
 * a boss-type id when Turbo Taxman / Penalty Phantom arrive (M7). */

#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"
#include "boss.h"

unsigned char boss_active;
unsigned char boss_done;
unsigned char boss_hp;

static unsigned int bx, by; /* 12.4 fixed, world coords */
static signed int bvy;
static unsigned char bphase; /* 0 hop, 1 pause, 2 dying */
static unsigned char btimer;
static unsigned char bflash; /* hit flash frames */
static unsigned char bhops;

#define B_WIDTH 32
#define B_HEIGHT 32
#define BOSS_GROUND_Y 192 /* feet on the floor at 224 */
#define BOSS_MAX_HP 6

void boss_reset(void)
{
    boss_active = 0;
    boss_done = 0;
    boss_hp = BOSS_MAX_HP;
    DBG_BOSS = 0;
}

void boss_start(void)
{
    boss_active = 1;
    bx = (cam_x + 200) << 4;
    by = (u16)BOSS_GROUND_Y << 4;
    bvy = 0;
    bphase = 1;
    btimer = 60;
    bflash = 0;
    bhops = 0;
    DBG_BOSS = boss_hp;
    play_song(SONG_BOSS);
}

static void spit_paper(void)
{
    u8 slot, i;
    for (i = 1; i < MAX_ENTS; ++i) {
        if (e_type[i] == ET_NONE) break;
    }
    if (i >= MAX_ENTS) return;
    slot = i;
    e_type[slot] = ET_PAPER;
    e_x[slot] = bx + (4 << 4);
    e_y[slot] = by + (8 << 4);
    e_vx[slot] = ((p_x >> 4) < (bx >> 4)) ? -24 : 24;
    e_timer[slot] = 0;
}

static void boss_hit(void)
{
    if (bflash || bphase == 2) return;
    --boss_hp;
    DBG_BOSS = boss_hp;
    bflash = 15;
    sfx_play(SFX_STOMP, 2);
    if (boss_hp == 0) {
        bphase = 2;
        btimer = 90;
        music_stop();
    }
}

void boss_update(void)
{
    u16 px, bxp;
    u8 py, byp;

    if (!boss_active) return;
    if (bflash) --bflash;

    if (bphase == 2) { /* dying: shake in place, then finish */
        if (--btimer == 0) {
            boss_active = 0;
            boss_done = 1;
            sfx_play(SFX_HURT, 2);
        }
        return;
    }

    if (bphase == 1) { /* pause on the ground */
        if (--btimer == 0) {
            ++bhops;
            if ((bhops & 3) == 3) {
                spit_paper();
                btimer = 40;
            } else {
                /* hop toward the player */
                bvy = -64;
                bphase = 0;
            }
        }
    } else { /* airborne hop */
        bvy += 4;
        if (bvy > 64) bvy = 64;
        by += bvy;
        if ((p_x >> 4) + 8 < (bx >> 4) + 16) {
            bx -= 8;
        } else {
            bx += 8;
        }
        /* keep inside the locked screen */
        if ((bx >> 4) < cam_x + 8) bx = (cam_x + 8) << 4;
        if ((bx >> 4) > cam_x + 216) bx = (cam_x + 216) << 4;
        if (by >= ((u16)BOSS_GROUND_Y << 4) && bvy > 0) {
            by = (u16)BOSS_GROUND_Y << 4;
            bphase = 1;
            btimer = 70;
        }
    }

    /* player contact: stomp damages the boss, anything else hurts */
    px = p_x >> 4;
    py = p_y >> 4;
    bxp = bx >> 4;
    byp = by >> 4;
    if (!(px + 13 < bxp + 2 || bxp + 29 < px + 2 ||
          py + 24 < byp + 2 || byp + 30 < py + 2)) {
        if (p_vy > 0 && py + 24 < byp + 14) {
            boss_hit();
            p_vy = -72;
        } else {
            player_damage();
        }
    }

    /* receipt rocket projectile vs boss */
    if (e_type[0] == ET_PROJ) {
        u16 jx = e_x[0] >> 4;
        u8 jy = e_y[0] >> 4;
        if (!(jx + 7 < bxp || bxp + 31 < jx ||
              jy + 7 < byp || byp + 31 < jy)) {
            proj_free();
            boss_hit();
        }
    }
}

#define A3 3
static const unsigned char ms_auditron[] = {
    0,0,32,A3,   8,0,33,A3,   16,0,34,A3,   24,0,35,A3,
    0,8,36,A3,   8,8,37,A3,   16,8,38,A3,   24,8,39,A3,
    0,16,40,A3,  8,16,41,A3,  16,16,42,A3,  24,16,43,A3,
    0,24,44,A3,  8,24,45,A3,  16,24,46,A3,  24,24,47,A3,
    128
};

unsigned char boss_draw(unsigned char sprid)
{
    u16 sx;
    if (!boss_active) return sprid;
    if (bflash & 2) return sprid;
    if (bphase == 2 && (btimer & 4)) return sprid; /* death flicker */
    sx = (bx >> 4) - cam_x;
    if (sx > 224) return sprid;
    return oam_meta_spr(sx, by >> 4, sprid, ms_auditron);
}
