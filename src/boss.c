/* Boss framework: The Auditron (W1/W3), Turbo Taxman (W2/W4),
 * The Dreaded Penalty Phantom (W5 final). Per-world parameters make the
 * W3/W4 rematches faster and tougher. */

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
static unsigned char btype;  /* 0 auditron, 1 taxman, 2 phantom */
static unsigned char bphase; /* 0 move, 1 pause/taunt, 2 dying */
static unsigned char btimer;
static unsigned char bflash;
static unsigned char bhops;
static unsigned char bspeed; /* horizontal speed (12.4 per frame) */
static unsigned char bpause; /* pause/taunt frames */
static unsigned char bdir;   /* taxman dash direction / phantom teleport side */

#define BOSS_GROUND_Y 192 /* 32x32 boss standing on the floor at 224 */
#define PHANTOM_BASE_Y 144

/* per-world boss setup: type, hp, speed, pause */
static const u8 wb_type[5] = { 0, 1, 0, 1, 2 };
static const u8 wb_hp[5] = { 6, 6, 8, 8, 10 };
static const u8 wb_speed[5] = { 8, 40, 12, 56, 8 };
static const u8 wb_pause[5] = { 70, 70, 50, 45, 80 };

void boss_reset(void)
{
    boss_active = 0;
    boss_done = 0;
    boss_hp = wb_hp[g_world - 1];
    DBG_BOSS = 0;
    DBG_BPHASE = 0;
}

void boss_start(void)
{
    boss_active = 1;
    btype = wb_type[g_world - 1];
    bspeed = wb_speed[g_world - 1];
    bpause = wb_pause[g_world - 1];
    bx = (cam_x + 200) << 4;
    by = (btype == 2 ? (u16)PHANTOM_BASE_Y : (u16)BOSS_GROUND_Y) << 4;
    bvy = 0;
    bphase = 1;
    btimer = 60;
    bflash = 0;
    bhops = 0;
    bdir = 0;
    DBG_BOSS = boss_hp;
    play_song(SONG_BOSS);
}

static void spit_paper(void)
{
    u8 i;
    for (i = 1; i < MAX_ENTS; ++i) {
        if (e_type[i] == ET_NONE) break;
    }
    if (i >= MAX_ENTS) return;
    e_type[i] = ET_PAPER;
    e_x[i] = bx + (8 << 4);
    e_y[i] = by + ((btype == 2 ? 24 : 8) << 4);
    e_vx[i] = ((p_x >> 4) < (bx >> 4)) ? -24 : 24;
    e_timer[i] = 0;
}

static void boss_hit(void)
{
    if (bflash || bphase == 2) return;
    --boss_hp;
    DBG_BOSS = boss_hp;
    bflash = 15;
    play_sfx(SFX_STOMP, 2);
    if (boss_hp == 0) {
        bphase = 2;
        btimer = 90;
        music_stop();
    }
}

static const s8 bob[8] = { -2, -2, -1, 0, 2, 2, 1, 0 };

static void auditron_ai(void)
{
    if (bphase == 1) { /* grounded pause */
        if (--btimer == 0) {
            ++bhops;
            if ((bhops & 3) == 3) {
                spit_paper();
                btimer = 40;
            } else {
                bvy = -64;
                bphase = 0;
            }
        }
    } else { /* airborne hop toward the player */
        bvy += 4;
        if (bvy > 64) bvy = 64;
        by += bvy;
        if ((p_x >> 4) + 8 < (bx >> 4) + 16) {
            bx -= bspeed;
        } else {
            bx += bspeed;
        }
        if (by >= ((u16)BOSS_GROUND_Y << 4) && bvy > 0) {
            by = (u16)BOSS_GROUND_Y << 4;
            bphase = 1;
            btimer = bpause;
        }
    }
}

static void taxman_ai(void)
{
    if (bphase == 1) { /* taunt: stands still, vulnerable */
        if (--btimer == 0) {
            bdir = ((p_x >> 4) + 8 < (bx >> 4) + 16) ? 1 : 0;
            bphase = 0;
            if (bspeed > 48) spit_paper(); /* W4 variant opens fire */
        }
    } else { /* dash across the arena */
        if (bdir) {
            bx -= bspeed;
            if ((bx >> 4) <= cam_x + 8) {
                bphase = 1;
                btimer = bpause;
            }
        } else {
            bx += bspeed;
            if ((bx >> 4) >= cam_x + 216) {
                bphase = 1;
                btimer = bpause;
            }
        }
    }
}

static void phantom_ai(void)
{
    ++btimer;
    by = ((u16)PHANTOM_BASE_Y << 4) + ((s16)bob[(btimer >> 3) & 7] << 2);

    if (boss_hp > 5) { /* phase 1: drift toward the player, throw notices */
        if ((p_x >> 4) + 8 < (bx >> 4) + 16) {
            bx -= bspeed;
        } else {
            bx += bspeed;
        }
        if (btimer >= 90) {
            btimer = 0;
            spit_paper();
        }
    } else { /* phase 2: teleport flicker + faster notices */
        if (btimer >= 120) {
            btimer = 0;
            bdir ^= 1;
            if (bdir) {
                bx = p_x + (88 << 4);
            } else {
                bx = (p_x > (88 << 4)) ? p_x - (88 << 4) : (8 << 4);
            }
            spit_paper();
            play_sfx(SFX_BLIP, 2);
        }
    }
}

void boss_update(void)
{
    u16 px, bxp;
    u8 py, byp;

    if (!boss_active) return;
    if (bflash) --bflash;
    DBG_BPHASE = bphase;

    if (bphase == 2) { /* dying */
        if (--btimer == 0) {
            boss_active = 0;
            boss_done = 1;
            play_sfx(SFX_HURT, 2);
        }
        return;
    }

    switch (btype) {
    case 0: auditron_ai(); break;
    case 1: taxman_ai(); break;
    default: phantom_ai(); break;
    }

    /* keep inside the locked screen */
    if (bx < ((cam_x + 8) << 4)) bx = (cam_x + 8) << 4;
    if ((bx >> 4) > cam_x + 216) bx = (cam_x + 216) << 4;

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
static const unsigned char ms_taxman[] = {
    0,0,48,A3,   8,0,49,A3,   16,0,50,A3,   24,0,51,A3,
    0,8,52,A3,   8,8,53,A3,   16,8,54,A3,   24,8,55,A3,
    0,16,56,A3,  8,16,57,A3,  16,16,58,A3,  24,16,59,A3,
    0,24,60,A3,  8,24,61,A3,  16,24,62,A3,  24,24,63,A3,
    128
};
static const unsigned char ms_phantom[] = {
    0,0,64,A3,   8,0,65,A3,   16,0,66,A3,   24,0,67,A3,
    0,8,68,A3,   8,8,69,A3,   16,8,70,A3,   24,8,71,A3,
    0,16,72,A3,  8,16,73,A3,  16,16,74,A3,  24,16,75,A3,
    0,24,76,A3,  8,24,77,A3,  16,24,78,A3,  24,24,79,A3,
    128
};

unsigned char boss_draw(unsigned char sprid)
{
    u16 sx;
    const unsigned char *ms;
    if (!boss_active) return sprid;
    if (bflash & 2) return sprid;
    if (bphase == 2 && (btimer & 4)) return sprid; /* death flicker */
    sx = (bx >> 4) - cam_x;
    if (sx > 224) return sprid;
    switch (btype) {
    case 0: ms = ms_auditron; break;
    case 1: ms = ms_taxman; break;
    default: ms = ms_phantom; break;
    }
    return oam_meta_spr(sx, by >> 4, sprid, ms);
}
