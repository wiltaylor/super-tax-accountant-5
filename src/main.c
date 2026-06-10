#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"

extern const unsigned char bg_chr[];
extern const unsigned int bg_chr_size;
extern const unsigned char spr_chr[];
extern const unsigned int spr_chr_size;

/* upload BG tiles (font + terrain) to CHR-RAM (PPU must be off) */
void load_bg_chr(void)
{
    vram_adr(0x0000);
    vram_write((unsigned char *)bg_chr, bg_chr_size);
}

/* upload sprite tiles to CHR-RAM (PPU must be off) */
void load_spr_chr(void)
{
    vram_adr(0x1000);
    vram_write((unsigned char *)spr_chr, spr_chr_size);
}

/* draw a string; font tiles are laid out as ASCII - 0x20 */
void put_str(unsigned int adr, const char *str)
{
    vram_adr(adr);
    while (*str) {
        vram_put(*str - 0x20);
        ++str;
    }
}

void main(void)
{
    u8 state = ST_TITLE;

    bank_bg(0);
    bank_spr(1);

    DBG_ERROR = 0;
    DBG_MAGIC = DBG_MAGIC_VAL;

    while (1) {
        DBG_STATE = state;
        switch (state) {
        case ST_TITLE:
            state = title_run();
            break;
        case ST_GAME:
            state = game_run();
            break;
        case ST_LEVEL_DONE:
            state = level_done_run();
            break;
        case ST_GAME_OVER:
            state = game_over_run();
            break;
        case ST_WORLD_CLEAR:
            state = world_clear_run();
            break;
        default:
            state = ST_TITLE;
            break;
        }
    }
}
