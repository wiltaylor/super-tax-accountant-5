#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"
#include "entities.h"

unsigned char colbuf[32 * MAP_ROWS];
unsigned int cam_x;
unsigned char lvl_width;
unsigned char lvl_spawn_col, lvl_spawn_row;
unsigned char lvl_flags;
unsigned int cam_max;

static const u8 *lvl_pool; /* banked! valid only with the world bank mapped */
static const u8 *lvl_cols;
static unsigned int next_col; /* next world column to decode/stream */

/* per-frame vram update buffer: 2 tile columns + 7 attr writes
 * + up to two pickup clears + EOF */
static unsigned char vbuf[128];
static unsigned char vbuf_pos;
static unsigned int hud_shown;

/* banked level data: world N lives in PRG bank N */
extern const u8 w1_pool[], w1l1[], w1l2[], w1l3[], w1l4[], w1l5[], w1l6[];
extern const u8 w2_pool[], w2l1[], w2l2[], w2l3[], w2l4[], w2l6[];
extern const u8 w3_pool[], w3l1[], w3l2[], w3l3[], w3l4[], w3l6[];
extern const u8 w4_pool[], w4l1[], w4l2[], w4l3[], w4l4[], w4l6[];
extern const u8 w5_pool[], w5l1[], w5l2[], w5l3[], w5l4[], w5l6[];

static const u8 *const w1_levels[] = { w1l1, w1l2, w1l3, w1l4, w1l5, w1l6 };
static const u8 *const w2_levels[] = { w2l1, w2l2, w2l3, w2l4, w2l1, w2l6 };
static const u8 *const w3_levels[] = { w3l1, w3l2, w3l3, w3l4, w3l1, w3l6 };
static const u8 *const w4_levels[] = { w4l1, w4l2, w4l3, w4l4, w4l1, w4l6 };
static const u8 *const w5_levels[] = { w5l1, w5l2, w5l3, w5l4, w5l1, w5l6 };

static const u8 *const *const world_levels[] = {
    w1_levels, w2_levels, w3_levels, w4_levels, w5_levels
};
static const u8 *const world_pools[] = {
    w1_pool, w2_pool, w3_pool, w4_pool, w5_pool
};

unsigned int g_refund;

/* metatile -> 4 CHR tiles (TL, TR, BL, BR) */
static const u8 mt_tiles[][4] = {
    { 0x00, 0x00, 0x00, 0x00 }, /* M_EMPTY */
    { 0x40, 0x41, 0x42, 0x43 }, /* M_CRATE */
    { 0x44, 0x45, 0x46, 0x47 }, /* M_BRICK */
    { 0x48, 0x49, 0x4a, 0x4b }, /* M_GIRDER */
    { 0x4c, 0x4d, 0x4e, 0x4f }, /* M_RECEIPT */
    { 0x50, 0x51, 0x52, 0x53 }, /* M_SPIKE */
};

static const u8 mt_props[] = {
    0,           /* M_EMPTY */
    MT_SOLID,    /* M_CRATE */
    MT_SOLID,    /* M_BRICK */
    MT_PLATFORM, /* M_GIRDER */
    MT_PICKUP,   /* M_RECEIPT */
    MT_HAZARD,   /* M_SPIKE */
};

static const u8 mt_pal[] = {
    0, /* M_EMPTY */
    1, /* M_CRATE: wood */
    1, /* M_BRICK */
    2, /* M_GIRDER: steel */
    3, /* M_RECEIPT: paper */
    2, /* M_SPIKE: steel pencils */
};

unsigned char prop_at(unsigned int x, unsigned char y)
{
    u8 col, row;
    if (y < MAP_TOP_PX) return MT_SOLID; /* HUD strip is a ceiling */
    row = (y - MAP_TOP_PX) >> 4;
    if (row >= MAP_ROWS) return 0; /* below the playfield */
    col = (x >> 4) & 31;
    return mt_props[colbuf[((u16)col * MAP_ROWS) + row]];
}

unsigned char mt_at(unsigned int x, unsigned char y)
{
    u8 col, row;
    if (y < MAP_TOP_PX) return M_EMPTY;
    row = (y - MAP_TOP_PX) >> 4;
    if (row >= MAP_ROWS) return M_EMPTY;
    col = (x >> 4) & 31;
    return colbuf[((u16)col * MAP_ROWS) + row];
}

/* decode world column c from banked level data into the ring buffer */
static void decode_col(unsigned int c)
{
    u8 r;
    u8 *dst = &colbuf[(u16)((u8)c & 31) * MAP_ROWS];
    const u8 *src;
    if (c >= lvl_width) {
        for (r = 0; r < MAP_ROWS; ++r) dst[r] = 0;
        return;
    }
    src = lvl_pool + ((u16)lvl_cols[c] * MAP_ROWS);
    for (r = 0; r < MAP_ROWS; ++r) dst[r] = src[r];
}

/* nametable base for world column c */
#define COL_NT(c) (((c) & 16) ? NAMETABLE_B : NAMETABLE_A)

/* draw column c directly (PPU off), tiles only */
static void draw_col_off(unsigned int c)
{
    u8 r, mt;
    u16 adr = COL_NT(c) + 4 * 32 + (((u8)c & 15) << 1);
    const u8 *cb = &colbuf[(u16)((u8)c & 31) * MAP_ROWS];

    vram_inc(1); /* +32 per write: walk down a tile column */
    vram_adr(adr);
    for (r = 0; r < MAP_ROWS; ++r) {
        mt = cb[r];
        vram_put(mt_tiles[mt][0]);
        vram_put(mt_tiles[mt][2]);
    }
    vram_adr(adr + 1);
    for (r = 0; r < MAP_ROWS; ++r) {
        mt = cb[r];
        vram_put(mt_tiles[mt][1]);
        vram_put(mt_tiles[mt][3]);
    }
    vram_inc(0);
}

/* attribute byte for the metatile pair (ce, ce+1) at attr row ar (1..7).
 * attr row ar covers metatile rows 2ar-2 and 2ar-1. */
static unsigned char attr_byte(unsigned int ce, unsigned char ar)
{
    u8 mr0 = (ar << 1) - 2;
    u8 mr1 = mr0 + 1;
    const u8 *cl = &colbuf[(u16)((u8)ce & 31) * MAP_ROWS];
    const u8 *cr = &colbuf[(u16)((u8)(ce + 1) & 31) * MAP_ROWS];
    u8 b = mt_pal[cl[mr0]] | (mt_pal[cr[mr0]] << 2);
    if (mr1 < MAP_ROWS) {
        b |= (mt_pal[cl[mr1]] << 4) | (mt_pal[cr[mr1]] << 6);
    }
    return b;
}

/* write attribute bytes for the pair containing column c (PPU off) */
static void draw_attr_off(unsigned int c)
{
    u8 ar;
    u16 ce = c & ~1;
    u16 adr = COL_NT(c) + 0x3c0 + 8 + (((u8)c & 15) >> 1);
    for (ar = 1; ar < 8; ++ar, adr += 8) {
        vram_adr(adr);
        vram_put(attr_byte(ce, ar));
    }
}

void vbuf_reset(void)
{
    vbuf_pos = 0;
    vbuf[0] = NT_UPD_EOF;
}

/* register the buffer with neslib (for states that draw via the vbuf) */
void vbuf_enable(void)
{
    vbuf_reset();
    set_vram_update(vbuf);
}

/* queue column c's tiles (and, on odd columns, the pair's attrs) */
static void queue_col(unsigned int c)
{
    u8 r, mt, ar;
    u16 adr = COL_NT(c) + 4 * 32 + (((u8)c & 15) << 1);
    u16 aadr;
    const u8 *cb = &colbuf[(u16)((u8)c & 31) * MAP_ROWS];
    u8 i = vbuf_pos;

    vbuf[i++] = (adr >> 8) | NT_UPD_VERT;
    vbuf[i++] = adr & 0xff;
    vbuf[i++] = MAP_ROWS * 2;
    for (r = 0; r < MAP_ROWS; ++r) {
        mt = cb[r];
        vbuf[i++] = mt_tiles[mt][0];
        vbuf[i++] = mt_tiles[mt][2];
    }
    ++adr;
    vbuf[i++] = (adr >> 8) | NT_UPD_VERT;
    vbuf[i++] = adr & 0xff;
    vbuf[i++] = MAP_ROWS * 2;
    for (r = 0; r < MAP_ROWS; ++r) {
        mt = cb[r];
        vbuf[i++] = mt_tiles[mt][1];
        vbuf[i++] = mt_tiles[mt][3];
    }

    if (c & 1) {
        aadr = COL_NT(c) + 0x3c0 + 8 + (((u8)c & 15) >> 1);
        for (ar = 1; ar < 8; ++ar, aadr += 8) {
            vbuf[i++] = aadr >> 8;
            vbuf[i++] = aadr & 0xff;
            vbuf[i++] = attr_byte(c - 1, ar);
        }
    }
    vbuf[i] = NT_UPD_EOF;
    vbuf_pos = i;
}

void level_load(unsigned char world, unsigned char level)
{
    unsigned int c;
    const u8 *hdr;
    u16 spawn_off;

    set_prg_bank(world); /* world N data lives in bank N */
    hdr = world_levels[world - 1][level - 1];
    lvl_pool = world_pools[world - 1];

    lvl_width = hdr[0];
    lvl_spawn_col = hdr[1];
    lvl_spawn_row = hdr[2];
    lvl_flags = hdr[4];
    spawn_off = hdr[5] | ((u16)hdr[6] << 8);
    lvl_cols = hdr + 7;

    cam_x = 0;
    cam_max = ((u16)lvl_width << 4) - 256;
    /* g_refund persists across levels (it is the score); title resets it */
    hud_shown = 0xffff; /* force first HUD digit draw */
    DBG_REFUND = (u8)g_refund;

    for (c = 0; c < 17; ++c) {
        decode_col(c);
        draw_col_off(c);
        draw_attr_off(c);
    }
    next_col = 17;
    vbuf_reset();
    set_vram_update(vbuf);
    ents_init(hdr + spawn_off);
}

void level_collect(unsigned int x, unsigned char y)
{
    u8 i, row;
    u16 col = x >> 4;
    u16 adr;

    row = (y - MAP_TOP_PX) >> 4;
    colbuf[((u16)((u8)col & 31) * MAP_ROWS) + row] = M_EMPTY;
    ++g_refund;
    DBG_REFUND = (u8)g_refund;
    play_sfx(SFX_COLLECT, 1);

    /* queue clearing the 2x2 tile block */
    adr = COL_NT(col) + ((4 + ((u16)row << 1)) << 5) + (((u8)col & 15) << 1);
    i = vbuf_pos;
    vbuf[i++] = (adr >> 8) | NT_UPD_VERT;
    vbuf[i++] = adr & 0xff;
    vbuf[i++] = 2;
    vbuf[i++] = 0;
    vbuf[i++] = 0;
    ++adr;
    vbuf[i++] = (adr >> 8) | NT_UPD_VERT;
    vbuf[i++] = adr & 0xff;
    vbuf[i++] = 2;
    vbuf[i++] = 0;
    vbuf[i++] = 0;
    vbuf[i] = NT_UPD_EOF;
    vbuf_pos = i;
}

/* queue a small text write to both nametables (PPU on) */
void hud_queue_text(unsigned char x, unsigned char y, const char *str)
{
    u8 i = vbuf_pos;
    u16 a = NTADR_A(x, y);
    u16 b = NTADR_B(x, y);
    while (*str) {
        vbuf[i++] = a >> 8;
        vbuf[i++] = a & 0xff;
        vbuf[i++] = *str - 0x20;
        vbuf[i++] = b >> 8;
        vbuf[i++] = b & 0xff;
        vbuf[i++] = *str - 0x20;
        ++a;
        ++b;
        ++str;
    }
    vbuf[i] = NT_UPD_EOF;
    vbuf_pos = i;
}

/* HUD refund digits live at (20,1): "REFUND $NNNN00" */
void hud_update(void)
{
    u16 v;
    u8 i, d;
    u16 adr_a = NTADR_A(20, 1);
    u16 adr_b = NTADR_B(20, 1);

    if (vbuf_pos != 0) return; /* busy frame (column streamed): retry later */
    if (g_refund == hud_shown) return;
    hud_shown = g_refund;

    v = g_refund;
    i = vbuf_pos;
    /* 4 digits, leading zeros, then fixed "00" drawn at init */
    {
        u8 dig[4];
        dig[0] = v / 1000;
        v -= (u16)dig[0] * 1000;
        dig[1] = v / 100;
        v -= (u16)dig[1] * 100;
        dig[2] = v / 10;
        dig[3] = v - dig[2] * 10;
        for (d = 0; d < 4; ++d) {
            vbuf[i++] = adr_a >> 8;
            vbuf[i++] = (adr_a & 0xff) + d;
            vbuf[i++] = 0x10 + dig[d]; /* '0' tile */
            vbuf[i++] = adr_b >> 8;
            vbuf[i++] = (adr_b & 0xff) + d;
            vbuf[i++] = 0x10 + dig[d];
        }
    }
    vbuf[i] = NT_UPD_EOF;
    vbuf_pos = i;
}

void camera_update(void)
{
    u16 px = p_x >> 4;
    u16 want;

    /* camera chases the player past the screen's first third; forward only */
    if (px > cam_x + 112) {
        want = px - 112;
        if (want > cam_max) want = cam_max;
        if (want > cam_x) cam_x = want;
    }

    /* stream the next column once it comes within 16px of the right edge */
    if (next_col < lvl_width && ((u16)next_col << 4) < cam_x + 272) {
        decode_col(next_col);
        queue_col(next_col);
        ++next_col;
    }
}
