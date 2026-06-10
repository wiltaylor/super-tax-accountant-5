#ifndef PLAYER_H
#define PLAYER_H

/* positions are 12.4 fixed point (pixels * 16), velocities 8.4 */
extern unsigned int p_x;
extern unsigned int p_y;
extern signed int p_vx;
extern signed int p_vy;
extern unsigned char p_on_ground;
extern unsigned char p_facing; /* 0 = right, 1 = left */

void player_init(unsigned int x_px, unsigned char y_px);
void player_update(void);
unsigned char player_draw(unsigned char sprid);

#endif
