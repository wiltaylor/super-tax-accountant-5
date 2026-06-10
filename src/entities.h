#ifndef ENTITIES_H
#define ENTITIES_H

#define MAX_ENTS 8

/* entity types — values used in level spawn lists (legend ids 16+) */
enum {
    ET_NONE = 0,
    ET_STAPLER = 16, /* walker enemy */
    ET_PLANE = 17,   /* flying enemy */
    ET_SHIELD = 18,  /* deduction shield pickup */
    ET_ROCKET = 19,  /* receipt rocket pickup */
    ET_COFFEE = 20,  /* coffee of focus pickup */
    ET_PROJ = 21,    /* player's receipt projectile */
    ET_PAPER = 22    /* boss paper projectile */
};

extern unsigned char e_type[MAX_ENTS];
extern unsigned int e_x[MAX_ENTS]; /* 12.4 fixed, world */
extern unsigned int e_y[MAX_ENTS]; /* 12.4 fixed */
extern signed char e_vx[MAX_ENTS]; /* 4.4 fixed */
extern unsigned char e_timer[MAX_ENTS];

void ents_init(const unsigned char *spawn_list);
void ents_update(void); /* spawn/AI/collide-with-player; sets p_* effects */
unsigned char ents_draw(unsigned char sprid);
void player_shoot(void);
void proj_free(void);

#endif
