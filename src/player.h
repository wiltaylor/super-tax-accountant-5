#ifndef PLAYER_H
#define PLAYER_H

/* positions are 12.4 fixed point (pixels * 16), velocities 8.4 */
extern unsigned int p_x;
extern unsigned int p_y;
extern signed int p_vx;
extern signed int p_vy;
extern unsigned char p_on_ground;
extern unsigned char p_facing; /* 0 = right, 1 = left */
extern unsigned char p_has_shield;
extern unsigned char p_has_rocket;
extern unsigned char p_coffee;  /* >0: invincible + faster; -1 per 4 frames */
extern unsigned char p_iframes; /* post-hit mercy frames */
extern unsigned char p_dead;    /* set by player_damage; game loop handles */

void player_init(unsigned int x_px, unsigned char y_px);
void player_update(void);
void player_damage(void);
unsigned char player_draw(unsigned char sprid);

#endif
