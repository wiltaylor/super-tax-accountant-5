#ifndef BOSS_H
#define BOSS_H

extern unsigned char boss_active; /* fight in progress */
extern unsigned char boss_done;   /* defeated this level */
extern unsigned char boss_hp;

void boss_reset(void);  /* call at level load */
void boss_start(void);  /* spawn the boss, start the fight */
void boss_update(void); /* AI + player/projectile collision */
unsigned char boss_draw(unsigned char sprid);

#endif
