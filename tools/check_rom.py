#!/usr/bin/env python3
"""Validate the iNES header and size of the built ROM.

Usage: check_rom.py <rom.nes>
"""

import sys


def fail(msg):
    print(f"ROM CHECK FAIL: {msg}", file=sys.stderr)
    sys.exit(1)


def main():
    if len(sys.argv) != 2:
        fail("usage: check_rom.py <rom.nes>")
    path = sys.argv[1]
    try:
        rom = open(path, "rb").read()
    except OSError as e:
        fail(str(e))

    if len(rom) < 16 or rom[:4] != b"NES\x1a":
        fail("missing NES\\x1a magic")
    prg, chrb = rom[4], rom[5]
    mapper = (rom[6] >> 4) | (rom[7] & 0xF0)
    mirroring = "vertical" if rom[6] & 1 else "horizontal"
    if rom[6] & 4:
        fail("unexpected trainer bit set")

    if mapper != 2:
        fail(f"mapper is {mapper}, expected 2 (UNROM)")
    if prg != 8:
        fail(f"PRG banks = {prg}, expected 8 (128K)")
    if chrb != 0:
        fail(f"CHR banks = {chrb}, expected 0 (CHR-RAM)")
    if mirroring != "vertical":
        fail("expected vertical mirroring")

    expect = 16 + prg * 16384 + chrb * 8192
    if len(rom) != expect:
        fail(f"file size {len(rom)}, expected {expect}")

    # reset vector must point into the fixed bank ($c000-$ffff)
    fixed = rom[16 + 7 * 16384 : 16 + 8 * 16384]
    reset = fixed[0x3FFC] | (fixed[0x3FFD] << 8)
    if not 0xC000 <= reset <= 0xFFF9:
        fail(f"reset vector ${reset:04x} not in fixed bank")

    print(
        f"ROM OK: mapper={mapper} PRG={prg * 16}K CHR=RAM "
        f"mirroring={mirroring} size={len(rom)} reset=${reset:04x}"
    )


if __name__ == "__main__":
    main()
