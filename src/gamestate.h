#ifndef GAMESTATE_H
#define GAMESTATE_H

unsigned char title_run(void);
unsigned char game_run(void);
unsigned char level_done_run(void);

unsigned char game_over_run(void);
unsigned char world_clear_run(void);
unsigned char ending_run(void);
unsigned char password_run(void);
void pw_encode(char *out);          /* bank-6 overlay code */
unsigned char pw_decode(const char *in);

/* pads are polled once per frame by the active state's loop */
extern unsigned char g_pad;  /* held buttons */
extern unsigned char g_trig; /* newly pressed this frame */

extern unsigned char g_lives;
extern unsigned char g_world;
extern unsigned char g_level;

void load_bg_chr(void);
void load_spr_chr(void);
void put_str(unsigned int adr, const char *str);

#endif
