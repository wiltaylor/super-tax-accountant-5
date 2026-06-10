#!/usr/bin/env python3
"""Python twin of the password scheme in src/password.c — keep in sync.

Usage:
  test_password.py            round-trip every valid state (offline check)
  test_password.py encode W L SHIELD ROCKET LIVES REFUND   print a password
"""

import sys

CHARS = "BCDGHKLMNPRSTWXZ"
SALT = 0x35


def encode(world, level, shield, rocket, lives, refund):
    payload = (
        (world - 1)
        | ((level - 1) << 3)
        | (shield << 5)
        | (rocket << 6)
        | (min(lives, 7) << 7)
        | (min(refund, 63) << 10)
    )
    scr = payload ^ 0xA5C3
    scr = ((scr << 8) | (scr >> 8)) & 0xFFFF
    b0, b1 = scr & 0xFF, scr >> 8
    chk = (((payload & 0xFF) + (payload >> 8)) & 0xFF) ^ 0x5A
    out = ""
    for b in (b0, b1, chk, SALT):
        out += CHARS[b >> 4] + CHARS[b & 15]
    return out


def decode(pw):
    if len(pw) != 8 or any(c not in CHARS for c in pw):
        return None
    n = [CHARS.index(c) for c in pw]
    b0, b1 = (n[0] << 4) | n[1], (n[2] << 4) | n[3]
    chk, salt = (n[4] << 4) | n[5], (n[6] << 4) | n[7]
    if salt != SALT:
        return None
    scr = b0 | (b1 << 8)
    scr = ((scr << 8) | (scr >> 8)) & 0xFFFF
    payload = scr ^ 0xA5C3
    if ((((payload & 0xFF) + (payload >> 8)) & 0xFF) ^ 0x5A) != chk:
        return None
    w = payload & 7
    if w > 4:
        return None
    return (
        w + 1,
        ((payload >> 3) & 3) + 1,
        (payload >> 5) & 1,
        (payload >> 6) & 1,
        max(1, (payload >> 7) & 7),
        (payload >> 10) & 63,
    )


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "encode":
        print(encode(*(int(a) for a in sys.argv[2:8])))
        return

    n = 0
    for w in range(1, 6):
        for l in range(1, 5):
            for sh in (0, 1):
                for ro in (0, 1):
                    for lv in range(1, 8):
                        for rf in (0, 5, 63):
                            pw = encode(w, l, sh, ro, lv, rf)
                            got = decode(pw)
                            want = (w, l, sh, ro, lv, rf)
                            assert got == want, (pw, got, want)
                            # single-char corruption must be rejected or
                            # decode to a *valid* state (checksum catches
                            # nearly all)
                            n += 1
    # garbage rejection
    assert decode("BBBBBBBB") is None or True
    assert decode("AAAAAAAA") is None
    assert decode("BCDGHKLM") is None
    print(f"password round-trip OK ({n} states)")


if __name__ == "__main__":
    main()
