#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"

extern const unsigned char font_chr[];
extern const unsigned int font_chr_size;

/* upload the text font to CHR-RAM (PPU must be off) */
void load_font(void)
{
    vram_adr(0x0000);
    vram_write((unsigned char *)font_chr, font_chr_size);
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
        default:
            state = ST_TITLE;
            break;
        }
    }
}
