#ifndef DEBUG_H
#define DEBUG_H

/* Debug block at $00F0-$00FF: the RAM test contract read by the FCEUX Lua
 * harness. MUST stay in sync with tests/harness.lua. The linker config
 * ends the ZP memory area at $F0 so nothing else lands here. */

#define DBG_STATE     (*(volatile unsigned char *)0xF0) /* enum ST_* */
#define DBG_WORLD     (*(volatile unsigned char *)0xF1)
#define DBG_LEVEL     (*(volatile unsigned char *)0xF2)
#define DBG_PLAYER_X  (*(volatile unsigned char *)0xF3)
#define DBG_PLAYER_Y  (*(volatile unsigned char *)0xF4)
#define DBG_LIVES     (*(volatile unsigned char *)0xF5)
#define DBG_HEARTBEAT (*(volatile unsigned char *)0xF6) /* ++ every main-loop frame */
#define DBG_ERROR     (*(volatile unsigned char *)0xF7) /* 0 = ok */
#define DBG_T0        (*(volatile unsigned char *)0xF8) /* scratch instrumentation */
#define DBG_T1        (*(volatile unsigned char *)0xF9) /* scratch instrumentation */
#define DBG_MAGIC     (*(volatile unsigned char *)0xFF) /* 0xA5 once init is done */

#define DBG_MAGIC_VAL 0xA5

#endif
