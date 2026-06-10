#include "neslib.h"
#include "defs.h"
#include "level.h"
#include "gamestate.h"

unsigned char colbuf[32 * MAP_ROWS];

/* metatile -> 4 CHR tiles (TL, TR, BL, BR) */
static const u8 mt_tiles[][4] = {
    { 0x00, 0x00, 0x00, 0x00 }, /* M_EMPTY */
    { 0x40, 0x41, 0x42, 0x43 }, /* M_CRATE */
    { 0x44, 0x45, 0x46, 0x47 }, /* M_BRICK */
    { 0x48, 0x49, 0x4a, 0x4b }, /* M_GIRDER */
};

static const u8 mt_props[] = {
    0,           /* M_EMPTY */
    MT_SOLID,    /* M_CRATE */
    MT_SOLID,    /* M_BRICK */
    MT_PLATFORM, /* M_GIRDER */
};

/* M2 test map: one screen, 16x13 metatiles. Floor, some crates, a girder. */
static const u8 test_map[MAP_ROWS][16] = {
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,3,3,3,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0 },
    { 0,0,1,1,0,0,0,0,0,0,0,2,2,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 },
    { 0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0 },
    { 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
};

/* collision probe at world pixel (x, y) */
unsigned char prop_at(unsigned int x, unsigned char y)
{
    u8 col, row;
    if (y < MAP_TOP_PX) return MT_SOLID; /* HUD strip is a ceiling */
    row = (y - MAP_TOP_PX) >> 4;
    if (row >= MAP_ROWS) return 0; /* below the playfield: fall out */
    col = (x >> 4) & 31;
    return mt_props[colbuf[((u16)col * MAP_ROWS) + row]];
}

/* metatile id under (x, y) — used later for pickups */
unsigned char mt_at(unsigned int x, unsigned char y)
{
    u8 col, row;
    if (y < MAP_TOP_PX) return M_EMPTY;
    row = (y - MAP_TOP_PX) >> 4;
    if (row >= MAP_ROWS) return M_EMPTY;
    col = (x >> 4) & 31;
    return colbuf[((u16)col * MAP_ROWS) + row];
}

/* fill colbuf from the test map and draw it to nametable A (PPU off) */
void level_init_test(void)
{
    u8 col, row, trow, mt;
    const u8 *tiles;

    for (col = 0; col < 32; ++col) {
        for (row = 0; row < MAP_ROWS; ++row) {
            colbuf[((u16)col * MAP_ROWS) + row] =
                (col < 16) ? test_map[row][col] : 0;
        }
    }

    /* draw map tiles: metatile row r occupies tile rows 4+2r, 5+2r */
    for (trow = 0; trow < MAP_ROWS * 2; ++trow) {
        vram_adr(NTADR_A(0, 4 + trow));
        row = trow >> 1;
        for (col = 0; col < 16; ++col) {
            mt = test_map[row][col];
            tiles = mt_tiles[mt];
            if (trow & 1) {
                vram_put(tiles[2]);
                vram_put(tiles[3]);
            } else {
                vram_put(tiles[0]);
                vram_put(tiles[1]);
            }
        }
    }

    /* attribute table: palette 1 for the whole playfield */
    vram_adr(NAMETABLE_A + 0x3c0);
    vram_fill(0x55, 64);
}
