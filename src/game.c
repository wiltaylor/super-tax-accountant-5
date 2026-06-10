/* M1 placeholder gameplay state: shows the level card and idles.
 * Replaced by the real engine in M2/M3. */

#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"

unsigned char game_run(void)
{
    ppu_off();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(10, 13), "WORLD 1-1");
    put_str(NTADR_A(9, 15), "W-2 WAREHOUSE");
    scroll(0, 0);
    ppu_on_all();

    DBG_WORLD = 1;
    DBG_LEVEL = 1;
    DBG_LIVES = 3;

    while (1) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;

        if (pad_trigger(0) & PAD_SELECT) {
            return ST_TITLE;
        }
    }
}
