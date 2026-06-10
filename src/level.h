#ifndef LEVEL_H
#define LEVEL_H

/* metatile property flags */
#define MT_SOLID    0x01
#define MT_PLATFORM 0x02 /* one-way: solid only when landing from above */
#define MT_HAZARD   0x04
#define MT_PICKUP   0x08

/* metatile ids */
#define M_EMPTY   0
#define M_CRATE   1
#define M_BRICK   2
#define M_GIRDER  3
#define M_RECEIPT 4
#define M_SPIKE   5

/* playfield geometry: 13 metatile rows below a 4-tile-row HUD strip */
#define MAP_TOP_PX 32
#define MAP_ROWS 13

/* collision ring buffer: 32 metatile columns x 13 rows, column-major */
extern unsigned char colbuf[32 * MAP_ROWS];

extern unsigned int cam_x;       /* camera world x, pixels, forward-only */
extern unsigned char lvl_width;  /* level width in metatile columns */
extern unsigned char lvl_flags;  /* bit 0: level ends in a boss fight */
extern unsigned int cam_max;     /* rightmost camera position */
extern unsigned char lvl_spawn_col, lvl_spawn_row;

unsigned char prop_at(unsigned int x, unsigned char y);
unsigned char mt_at(unsigned int x, unsigned char y);

/* load level (maps the world's PRG bank; keeps it mapped), draw first
 * screens with PPU off, reset camera */
void level_load(unsigned char world, unsigned char level);

/* per-frame: advance camera toward the player and stream new columns
 * into the vram buffer; call between ppu_wait_nmi and scroll() */
void camera_update(void);

/* reset the per-frame vram buffer; call right after ppu_wait_nmi */
void vbuf_reset(void);
void vbuf_enable(void);

/* collect the pickup metatile at world pixel (x, y): clears it from the
 * map + screen, bumps the refund counter, plays the sfx */
void level_collect(unsigned int x, unsigned char y);

/* queue the HUD refund display if it changed (skips on busy frames) */
void hud_update(void);
void hud_queue_text(unsigned char x, unsigned char y, const char *str);

extern unsigned int g_refund; /* receipts collected */

#endif
