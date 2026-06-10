#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"

/* 12.4 fixed point. Tunables. */
#define ACCEL      3   /* run acceleration per frame */
#define FRICTION   2
#define MAX_RUN    28  /* 1.75 px/frame */
#define GRAVITY    5   /* ~0.3 px/frame^2 */
#define MAX_FALL   72  /* 4.5 px/frame */
#define JUMP_V     (-90) /* -5.6 px/frame: ~50px rise, ~3 metatiles */
#define JUMP_CUT   (-24) /* releasing A caps rise at -1.5 px/frame */

/* hitbox, relative to sprite origin (16x24 metasprite) */
#define BOX_L 2
#define BOX_R 13
#define BOX_T 2
#define BOX_B 24 /* one pixel below the sprite: ground probe stays solid at rest */

unsigned int p_x;
unsigned int p_y;
signed int p_vx;
signed int p_vy;
unsigned char p_on_ground;
unsigned char p_facing;
unsigned char p_has_shield;
unsigned char p_has_rocket;
unsigned char p_coffee;
unsigned char p_iframes;
unsigned char p_dead;
static unsigned char p_anim;

void player_init(unsigned int x_px, unsigned char y_px)
{
    p_x = x_px << 4;
    p_y = (unsigned int)y_px << 4;
    p_vx = 0;
    p_vy = 0;
    p_on_ground = 0;
    p_facing = 0;
    p_anim = 0;
    p_coffee = 0;
    p_iframes = 0;
    p_dead = 0;
    /* shield/rocket persist across levels and deaths */
}

void player_damage(void)
{
    if (p_coffee || p_iframes) return;
    if (p_has_shield) {
        p_has_shield = 0;
        p_iframes = 90;
        sfx_play(SFX_HURT, 1);
        return;
    }
    if (p_has_rocket) {
        p_has_rocket = 0;
        p_iframes = 90;
        sfx_play(SFX_HURT, 1);
        return;
    }
    p_dead = 1;
}

void player_update(void)
{
    u8 pad = g_pad;
    u16 nx, ny;
    u16 px;
    u8 py;

    s8 maxrun = MAX_RUN + (p_coffee ? 10 : 0);

    /* --- horizontal input --- */
    if (pad & PAD_LEFT) {
        p_facing = 1;
        p_vx -= ACCEL;
        if (p_vx < -maxrun) p_vx = -maxrun;
    } else if (pad & PAD_RIGHT) {
        p_facing = 0;
        p_vx += ACCEL;
        if (p_vx > maxrun) p_vx = maxrun;
    } else {
        if (p_vx > FRICTION) p_vx -= FRICTION;
        else if (p_vx < -FRICTION) p_vx += FRICTION;
        else p_vx = 0;
    }

    /* --- jump / shoot --- */
    if ((g_trig & PAD_A) && p_on_ground) {
        p_vy = JUMP_V;
        p_on_ground = 0;
        sfx_play(SFX_JUMP, 0);
    }
    if (g_trig & PAD_B) {
        player_shoot();
    }
    if (!(pad & PAD_A) && p_vy < JUMP_CUT) {
        p_vy = JUMP_CUT; /* variable jump height */
    }

    /* --- gravity --- */
    p_vy += GRAVITY;
    if (p_vy > MAX_FALL) p_vy = MAX_FALL;

    /* --- horizontal move + collide --- */
    nx = p_x + p_vx;
    if ((signed int)nx < 0) nx = 0;
    /* camera never scrolls back: the left screen edge is a wall */
    if ((nx >> 4) < cam_x + 1) {
        nx = (cam_x + 1) << 4;
        if (p_vx < 0) p_vx = 0;
    }
    if ((nx >> 4) > cam_x + 240 - 16) {
        nx = (cam_x + 240 - 16) << 4;
        if (p_vx > 0) p_vx = 0;
    }
    px = nx >> 4;
    py = p_y >> 4;
    if (p_vx > 0) {
        if ((prop_at(px + BOX_R, py + BOX_T) & MT_SOLID) ||
            (prop_at(px + BOX_R, py + BOX_B - 2) & MT_SOLID)) {
            nx = ((((px + BOX_R) >> 4) << 4) - BOX_R - 1) << 4;
            p_vx = 0;
        }
    } else if (p_vx < 0) {
        if ((prop_at(px + BOX_L, py + BOX_T) & MT_SOLID) ||
            (prop_at(px + BOX_L, py + BOX_B - 2) & MT_SOLID)) {
            nx = ((((px + BOX_L) >> 4) << 4) + 16 - BOX_L) << 4;
            p_vx = 0;
        }
    }
    p_x = nx;

    /* --- vertical move + collide --- */
    ny = p_y + p_vy;
    px = p_x >> 4;
    py = ny >> 4;
    if (p_vy >= 0) {
        u8 old_row = (u8)((p_y >> 4) + BOX_B) >> 4;
        u8 new_row = (u8)(py + BOX_B) >> 4;
        u8 was_above = (old_row < new_row) || p_on_ground;
        u8 f1 = prop_at(px + BOX_L, py + BOX_B);
        u8 f2 = prop_at(px + BOX_R, py + BOX_B);
        u8 hit = (f1 | f2) & MT_SOLID;
        if (!hit && ((f1 | f2) & MT_PLATFORM) && was_above) hit = 1;
        if (hit) {
            ny = (u16)((((py + BOX_B) >> 4) << 4) - BOX_B) << 4;
            p_vy = 0;
            p_on_ground = 1;
        } else {
            p_on_ground = 0;
        }
    } else {
        if ((prop_at(px + BOX_L, py + BOX_T) & MT_SOLID) ||
            (prop_at(px + BOX_R, py + BOX_T) & MT_SOLID)) {
            ny = ((((py + BOX_T) >> 4) << 4) + 16 - BOX_T) << 4;
            p_vy = 0;
        }
    }
    p_y = ny;

    /* --- receipt pickup probes (center of body, top and bottom) --- */
    px = p_x >> 4;
    py = p_y >> 4;
    if (prop_at(px + 8, py + 8) & MT_PICKUP) {
        level_collect(px + 8, py + 8);
    }
    if (prop_at(px + 8, py + 22) & MT_PICKUP) {
        level_collect(px + 8, py + 22);
    }

    /* --- hazards (spikes): standing in/on them hurts --- */
    if ((prop_at(px + 4, py + 23) | prop_at(px + 11, py + 23)) & MT_HAZARD) {
        player_damage();
    }

    /* --- timers --- */
    ++p_anim;
    if (p_iframes) --p_iframes;
    if (p_coffee && (p_anim & 3) == 0) --p_coffee;

    DBG_PLAYER_X = (p_x >> 4) - cam_x; /* screen-space x */
    DBG_PLAYER_Y = p_y >> 4;
    DBG_T0 = cam_x & 0xff; /* camera position for the test harness */
    DBG_T1 = cam_x >> 8;
    DBG_FLAGS = (p_has_shield ? 1 : 0) | (p_has_rocket ? 2 : 0) |
                (p_coffee ? 4 : 0) | (p_iframes ? 8 : 0);
}

/* metasprites: dx, dy, tile, attr, ... 128 = end. attr 0x40 = hflip */
#define F OAM_FLIP_H
static const unsigned char ms_idle_r[]  = { 0,0,0,0, 8,0,1,0, 0,8,2,0, 8,8,3,0, 0,16,4,0, 8,16,5,0, 128 };
static const unsigned char ms_idle_l[]  = { 8,0,0,F, 0,0,1,F, 8,8,2,F, 0,8,3,F, 8,16,4,F, 0,16,5,F, 128 };
static const unsigned char ms_run1_r[]  = { 0,0,0,0, 8,0,1,0, 0,8,2,0, 8,8,3,0, 0,16,6,0, 8,16,7,0, 128 };
static const unsigned char ms_run1_l[]  = { 8,0,0,F, 0,0,1,F, 8,8,2,F, 0,8,3,F, 8,16,6,F, 0,16,7,F, 128 };
static const unsigned char ms_run2_r[]  = { 0,0,0,0, 8,0,1,0, 0,8,2,0, 8,8,3,0, 0,16,8,0, 8,16,9,0, 128 };
static const unsigned char ms_run2_l[]  = { 8,0,0,F, 0,0,1,F, 8,8,2,F, 0,8,3,F, 8,16,8,F, 0,16,9,F, 128 };
static const unsigned char ms_jump_r[]  = { 0,0,0,0, 8,0,1,0, 0,8,2,0, 8,8,3,0, 0,16,10,0, 8,16,11,0, 128 };
static const unsigned char ms_jump_l[]  = { 8,0,0,F, 0,0,1,F, 8,8,2,F, 0,8,3,F, 8,16,10,F, 0,16,11,F, 128 };
#undef F

unsigned char player_draw(unsigned char sprid)
{
    const unsigned char *ms;

    /* flicker during mercy frames and as coffee runs out */
    if (p_iframes && (p_anim & 2)) return sprid;
    if (p_coffee && p_coffee < 30 && (p_anim & 2)) return sprid;

    if (!p_on_ground) {
        ms = p_facing ? ms_jump_l : ms_jump_r;
    } else if (p_vx == 0) {
        ms = p_facing ? ms_idle_l : ms_idle_r;
    } else if (p_anim & 8) {
        ms = p_facing ? ms_run1_l : ms_run1_r;
    } else {
        ms = p_facing ? ms_run2_l : ms_run2_r;
    }
    return oam_meta_spr((p_x >> 4) - cam_x, p_y >> 4, sprid, ms);
}
