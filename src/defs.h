#ifndef DEFS_H
#define DEFS_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u16;
typedef signed int s16;

/* game states — values are part of the test contract (tests/harness.lua) */
enum {
    ST_BOOT = 0,
    ST_TITLE = 1,
    ST_GAME = 2,
    ST_PAUSED = 3,
    ST_DEATH = 4,
    ST_GAME_OVER = 5,
    ST_LEVEL_DONE = 6,
    ST_PASSWORD = 7,
    ST_LEVEL_INTRO = 8,
    ST_BOSS = 9,
    ST_WORLD_CLEAR = 10,
    ST_ENDING = 11
};

/* sound effects — ids match assets/sfx/sfx.txt */
enum {
    SFX_BLIP = 0,
    SFX_START = 1,
    SFX_JUMP = 2,
    SFX_STOMP = 3,
    SFX_COLLECT = 4,
    SFX_SHOOT = 5,
    SFX_HURT = 6,
    SFX_POWER = 7
};

/* songs — ids match assets/music/ *.txt */
enum {
    SONG_TITLE = 0,
    SONG_LEVEL = 1,
    SONG_CLEAR = 2,
    SONG_DEATH = 3,
    SONG_BOSS = 4,
    SONG_LEVEL2 = 5
};

void __fastcall__ set_prg_bank(unsigned char bank);
unsigned char __fastcall__ get_prg_bank(void);

/* music_play with bank 0 (music data) mapped; restores the caller's bank */
void play_song(unsigned char song);

/* sfx_play with bank 0 (sfx data) mapped; restores the caller's bank */
void play_sfx(unsigned char n, unsigned char ch);

#endif
