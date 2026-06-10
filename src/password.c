/* Password save system. 8 characters from a 16-symbol alphabet encode
 * world, level, shield, rocket, lives, and refund (32 bits with checksum
 * and salt). The scheme is mirrored in tools/test_password.py — keep in
 * sync. Bank-6 overlay: main() maps bank 6 before calling password_run. */

#include "neslib.h"
#include "defs.h"
#include "debug.h"
#include "gamestate.h"
#include "level.h"
#include "player.h"

#pragma code-name ("BANK6_CODE")
#pragma rodata-name ("BANK6_RODATA")

/* no vowels: no accidental words; no O/I lookalikes */
static const char pw_chars[17] = "BCDGHKLMNPRSTWXZ";

#define PW_SALT 0x35

void pw_encode(char *out)
{
    u16 payload;
    u16 scr;
    u8 b0, b1, chk, i;
    u8 lives = (g_lives > 7) ? 7 : g_lives;
    u16 refund = (g_refund > 63) ? 63 : g_refund;

    payload = (u16)(g_world - 1)
            | ((u16)(g_level - 1) << 3)
            | ((p_has_shield ? 1 : 0) << 5)
            | ((p_has_rocket ? 1 : 0) << 6)
            | ((u16)lives << 7)
            | (refund << 10);

    scr = payload ^ 0xA5C3;
    scr = (scr << 8) | (scr >> 8);
    b0 = scr & 0xff;
    b1 = scr >> 8;
    chk = (u8)((payload & 0xff) + (payload >> 8)) ^ 0x5A;

    out[0] = pw_chars[b0 >> 4];
    out[1] = pw_chars[b0 & 15];
    out[2] = pw_chars[b1 >> 4];
    out[3] = pw_chars[b1 & 15];
    out[4] = pw_chars[chk >> 4];
    out[5] = pw_chars[chk & 15];
    out[6] = pw_chars[PW_SALT >> 4];
    out[7] = pw_chars[PW_SALT & 15];
    out[8] = 0;
    (void)i;
}

static u8 pw_index(char c)
{
    u8 i;
    for (i = 0; i < 16; ++i) {
        if (pw_chars[i] == c) return i;
    }
    return 0xff;
}

/* returns 1 and applies the state on success */
unsigned char pw_decode(const char *in)
{
    u8 n[8], i;
    u8 b0, b1, chk, salt;
    u16 scr, payload;
    u8 w, l;

    for (i = 0; i < 8; ++i) {
        n[i] = pw_index(in[i]);
        if (n[i] == 0xff) return 0;
    }
    b0 = (n[0] << 4) | n[1];
    b1 = (n[2] << 4) | n[3];
    chk = (n[4] << 4) | n[5];
    salt = (n[6] << 4) | n[7];
    if (salt != PW_SALT) return 0;

    scr = b0 | ((u16)b1 << 8);
    scr = (scr << 8) | (scr >> 8);
    payload = scr ^ 0xA5C3;
    if (((u8)((payload & 0xff) + (payload >> 8)) ^ 0x5A) != chk) return 0;

    w = payload & 7;
    l = (payload >> 3) & 3;
    if (w > 4) return 0;

    g_world = w + 1;
    g_level = l + 1;
    p_has_shield = (payload >> 5) & 1;
    p_has_rocket = (payload >> 6) & 1;
    g_lives = (payload >> 7) & 7;
    if (g_lives == 0) g_lives = 1;
    g_refund = (payload >> 10) & 63;
    return 1;
}

unsigned char password_run(void)
{
    static char entry[9];
    u8 len = 0;
    u8 cx = 0, cy = 0;
    u8 i, t;

    ppu_off();
    set_vram_update(NULL);
    oam_clear();
    load_bg_chr();
    load_spr_chr();
    vram_adr(NAMETABLE_A);
    vram_fill(0, 1024);
    put_str(NTADR_A(8, 4), "ENTER AUDIT CODE");
    put_str(NTADR_A(12, 8), "--------");
    for (i = 0; i < 16; ++i) {
        char s[2];
        s[0] = pw_chars[i];
        s[1] = 0;
        put_str(NTADR_A(8 + (i & 7) * 2, 14 + (i >> 3) * 2), s);
    }
    put_str(NTADR_A(3, 22), "A:PICK B:ERASE START:AUDIT");
    scroll(0, 0);
    ppu_on_all();
    vbuf_enable();

    for (i = 0; i < 9; ++i) entry[i] = 0;

    while (1) {
        ppu_wait_nmi();
        ++DBG_HEARTBEAT;
        t = pad_trigger(0);

        if (t & PAD_LEFT) { cx = (cx - 1) & 7; play_sfx(SFX_BLIP, 0); }
        if (t & PAD_RIGHT) { cx = (cx + 1) & 7; play_sfx(SFX_BLIP, 0); }
        if ((t & (PAD_UP | PAD_DOWN))) { cy ^= 1; play_sfx(SFX_BLIP, 0); }

        if ((t & PAD_A) && len < 8) {
            char s[2];
            entry[len] = pw_chars[cy * 8 + cx];
            s[0] = entry[len];
            s[1] = 0;
            /* PPU is on: draw via a one-shot vram buffer entry */
            vbuf_reset();
            hud_queue_text(12 + len, 8, s);
            ++len;
            play_sfx(SFX_COLLECT, 1);
        }
        if ((t & PAD_B)) {
            if (len == 0) return ST_TITLE;
            --len;
            entry[len] = 0;
            vbuf_reset();
            hud_queue_text(12 + len, 8, "-");
            play_sfx(SFX_BLIP, 0);
        }
        if ((t & PAD_START) && len == 8) {
            if (pw_decode(entry)) {
                play_sfx(SFX_START, 0);
                return ST_GAME;
            }
            play_sfx(SFX_HURT, 1);
            vbuf_reset();
            hud_queue_text(12, 8, "--------");
            hud_queue_text(5, 10, "AUDIT FAILED. TRY AGAIN");
            len = 0;
        }
        if (t & PAD_SELECT) return ST_TITLE;

        /* cursor sprite over the letter grid */
        oam_spr((8 + cx * 2) * 8, (14 + cy * 2) * 8 - 1, 0x1e, 2, 0);
    }
}
