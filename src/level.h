#ifndef LEVEL_H
#define LEVEL_H

/* metatile property flags */
#define MT_SOLID    0x01
#define MT_PLATFORM 0x02 /* one-way: solid only when landing from above */
#define MT_HAZARD   0x04

/* metatile ids */
#define M_EMPTY  0
#define M_CRATE  1
#define M_BRICK  2
#define M_GIRDER 3

/* playfield geometry: 13 metatile rows below a 4-tile-row HUD strip */
#define MAP_TOP_PX 32
#define MAP_ROWS 13

/* collision ring buffer: 32 metatile columns x 13 rows, column-major */
extern unsigned char colbuf[32 * MAP_ROWS];

unsigned char prop_at(unsigned int x, unsigned char y);
void level_init_test(void);

#endif
