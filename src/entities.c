#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"

unsigned char e_type[MAX_ENTS];
unsigned int e_x[MAX_ENTS];
unsigned int e_y[MAX_ENTS];
signed char e_vx[MAX_ENTS];
unsigned char e_timer[MAX_ENTS];

static const u8 *spawns; /* banked spawn list: {col,row,type}*, $ff end */
static unsigned char proj_active;

static void ent_free(u8 i)
{
    e_type[i] = ET_NONE;
    if (i == 0) proj_active = 0; /* slot 0 is reserved for the projectile */
}

/* slot 0 = projectile, 1..7 = world entities */
static u8 ent_alloc(void)
{
    u8 i;
    for (i = 1; i < MAX_ENTS; ++i) {
        if (e_type[i] == ET_NONE) return i;
    }
    return 0xff;
}

void ents_init(const unsigned char *spawn_list)
{
    u8 i;
    for (i = 0; i < MAX_ENTS; ++i) e_type[i] = ET_NONE;
    spawns = spawn_list;
    proj_active = 0;
}

static void spawn_pending(void)
{
    u8 slot;
    u16 edge = cam_x + 272; /* spawn just past the right screen edge */
    while (spawns[0] != 0xff && ((u16)spawns[0] << 4) < edge) {
        slot = ent_alloc();
        if (slot != 0xff) {
            e_type[slot] = spawns[2];
            e_x[slot] = (u16)spawns[0] << 8; /* col*16 in 12.4 */
            e_y[slot] = ((u16)(MAP_TOP_PX + ((u16)spawns[1] << 4))) << 4;
            e_vx[slot] = (spawns[2] == ET_PLANE) ? -16 : -8;
            e_timer[slot] = 0;
        }
        spawns += 3;
    }
}

/* free the player projectile (slot 0) — also used by boss.c on impact */
void proj_free(void)
{
    e_type[0] = ET_NONE;
    proj_active = 0;
}

void player_shoot(void)
{
    if (!p_has_rocket || proj_active) return;
    proj_active = 1;
    e_type[0] = ET_PROJ;
    e_x[0] = p_x + (p_facing ? 0 : (12 << 4));
    e_y[0] = p_y + (10 << 4);
    e_vx[0] = p_facing ? -48 : 48;
    play_sfx(SFX_SHOOT, 1);
}

/* AABB overlap with the player (world pixel coords) */
static u8 hits_player(u8 i, u8 h)
{
    u16 ex = e_x[i] >> 4;
    u8 ey = e_y[i] >> 4;
    u16 px = p_x >> 4;
    u8 py = p_y >> 4;
    if (px + 13 < ex + 1 || ex + 14 < px + 2) return 0;
    if (py + 24 < ey + 1 || ey + h < py + 2) return 0;
    return 1;
}

static void walker_ai(u8 i)
{
    u16 ex;
    u8 ey;
    unsigned int nx = e_x[i] + e_vx[i];
    ex = nx >> 4;
    ey = e_y[i] >> 4;
    if (e_vx[i] < 0) {
        /* wall ahead, or no floor under the leading edge */
        if ((prop_at(ex, ey + 8) & MT_SOLID) ||
            !(prop_at(ex + 2, ey + 16) & (MT_SOLID | MT_PLATFORM))) {
            e_vx[i] = -e_vx[i];
            return;
        }
    } else {
        if ((prop_at(ex + 15, ey + 8) & MT_SOLID) ||
            !(prop_at(ex + 13, ey + 16) & (MT_SOLID | MT_PLATFORM))) {
            e_vx[i] = -e_vx[i];
            return;
        }
    }
    e_x[i] = nx;
}

static const s8 bob[8] = { -2, -2, -1, 0, 2, 2, 1, 0 };

void ents_update(void)
{
    u8 i, t;

    spawn_pending();

    for (i = 0; i < MAX_ENTS; ++i) {
        t = e_type[i];
        if (t == ET_NONE) continue;

        /* despawn when scrolled off the left edge (not the projectile) */
        if (t != ET_PROJ && (e_x[i] >> 4) + 16 < cam_x) {
            ent_free(i);
            continue;
        }

        switch (t) {
        case ET_STAPLER:
            walker_ai(i);
            ++e_timer[i];
            if (hits_player(i, 15)) {
                if (p_vy > 0 && (p_y >> 4) + 24 < (e_y[i] >> 4) + 10) {
                    ent_free(i); /* stomped! */
                    p_vy = -60;
                    play_sfx(SFX_STOMP, 1);
                } else {
                    player_damage();
                }
            }
            break;

        case ET_PLANE:
            e_x[i] += e_vx[i];
            ++e_timer[i];
            e_y[i] += bob[(e_timer[i] >> 3) & 7];
            if ((e_x[i] >> 4) + 16 < cam_x) {
                ent_free(i);
                break;
            }
            if (hits_player(i, 8)) {
                player_damage();
            }
            break;

        case ET_SHIELD:
            if (hits_player(i, 15)) {
                p_has_shield = 1;
                ent_free(i);
                play_sfx(SFX_POWER, 1);
            }
            break;
        case ET_ROCKET:
            if (hits_player(i, 15)) {
                p_has_rocket = 1;
                ent_free(i);
                play_sfx(SFX_POWER, 1);
            }
            break;
        case ET_COFFEE:
            if (hits_player(i, 15)) {
                p_coffee = 150; /* ticks down every 4 frames: ~10s */
                ent_free(i);
                play_sfx(SFX_POWER, 1);
            }
            break;

        case ET_PAPER:
            e_x[i] += e_vx[i];
            ++e_timer[i];
            if ((e_x[i] >> 4) + 16 < cam_x || (e_x[i] >> 4) > cam_x + 256) {
                ent_free(i);
                break;
            }
            if (hits_player(i, 8)) {
                player_damage();
                ent_free(i);
            }
            break;

        case ET_PROJ: {
            u8 j;
            u16 ex;
            e_x[i] += e_vx[i];
            e_x[i] += e_vx[i]; /* 6 px/frame */
            ex = e_x[i] >> 4;
            if (ex + 8 < cam_x + 8 || ex > cam_x + 248) {
                ent_free(i);
                break;
            }
            for (j = 1; j < MAX_ENTS; ++j) {
                if (e_type[j] != ET_STAPLER && e_type[j] != ET_PLANE) continue;
                if (ex + 7 < (e_x[j] >> 4) || (e_x[j] >> 4) + 15 < ex) continue;
                if ((e_y[i] >> 4) + 7 < (e_y[j] >> 4) ||
                    (e_y[j] >> 4) + 15 < (e_y[i] >> 4)) continue;
                ent_free(j);
                ent_free(i);
                play_sfx(SFX_STOMP, 1);
                break;
            }
            break;
        }
        }
    }

    /* debug: active entity count */
    t = 0;
    for (i = 0; i < MAX_ENTS; ++i) {
        if (e_type[i] != ET_NONE) ++t;
    }
    DBG_ENTS = t;
}

#define A1 1 /* sprite palette 1: enemies */
#define A2 2 /* sprite palette 2: pickups */
static const unsigned char ms_stapler[] = { 0,0,12,A1, 8,0,13,A1, 0,8,14,A1, 8,8,15,A1, 128 };
static const unsigned char ms_plane[]   = { 0,0,16,A1, 8,0,17,A1, 128 };
static const unsigned char ms_shield[]  = { 0,0,18,A2, 8,0,19,A2, 128 };
static const unsigned char ms_rocket[]  = { 0,0,22,A2, 8,0,23,A2, 0,8,24,A2, 8,8,25,A2, 128 };
static const unsigned char ms_coffee[]  = { 0,0,26,A2, 8,0,27,A2, 0,8,28,A2, 8,8,29,A2, 128 };
static const unsigned char ms_proj[]    = { 0,0,30,A2, 128 };
static const unsigned char ms_paper[]   = { 0,0,31,A1, 128 };

unsigned char ents_draw(unsigned char sprid)
{
    u8 i, t;
    u16 sx;
    const unsigned char *ms;

    for (i = 0; i < MAX_ENTS; ++i) {
        t = e_type[i];
        if (t == ET_NONE) continue;
        sx = (e_x[i] >> 4) - cam_x;
        if (sx > 248) continue; /* off-screen (unsigned wrap covers left) */
        switch (t) {
        case ET_STAPLER: ms = ms_stapler; break;
        case ET_PLANE:   ms = ms_plane; break;
        case ET_PAPER:   ms = ms_paper; break;
        case ET_SHIELD:  ms = ms_shield; break;
        case ET_ROCKET:  ms = ms_rocket; break;
        case ET_COFFEE:  ms = ms_coffee; break;
        default:         ms = ms_proj; break;
        }
        sprid = oam_meta_spr(sx, e_y[i] >> 4, sprid, ms);
    }
    return sprid;
}
