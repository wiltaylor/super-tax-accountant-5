#!/usr/bin/env python3
"""Compile ASCII-art tile definitions into NES 2bpp CHR data.

Input format (one or more files):

    tile 33 A          # tile <index> [name] — index decimal or 0x hex
    ...11...
    ..1..1..
    .1....1.
    .1....1.
    .111111.
    .1....1.
    .1....1.
    ........

Each tile is 8 lines of 8 chars: . or 0 = color 0, 1/2/3 = color 1-3.
Unspecified tile slots are blank. Output is index_max+1 tiles (16 bytes
each), optionally padded to --pad bytes.

Usage: build_chr.py [--pad N] out.chr in1.txt [in2.txt ...]
"""

import sys

sys.path.insert(0, __import__("os").path.dirname(__file__))
from common import die

PIX = {".": 0, "0": 0, "1": 1, "2": 2, "3": 3}


def encode_tile(rows):
    data = bytearray(16)
    for y, row in enumerate(rows):
        p0 = p1 = 0
        for x, ch in enumerate(row):
            v = PIX[ch]
            p0 = (p0 << 1) | (v & 1)
            p1 = (p1 << 1) | (v >> 1)
        data[y] = p0
        data[y + 8] = p1
    return bytes(data)


def parse_file(path, tiles):
    cur_index = None
    rows = []
    lineno_of_tile = 0

    def flush():
        nonlocal cur_index, rows
        if cur_index is None:
            return
        if len(rows) != 8:
            die(f"{path}:{lineno_of_tile}: tile {cur_index} has {len(rows)} rows, want 8")
        if cur_index in tiles:
            die(f"{path}:{lineno_of_tile}: tile {cur_index} defined twice")
        tiles[cur_index] = encode_tile(rows)
        cur_index, rows = None, []

    with open(path) as f:
        for n, raw in enumerate(f, 1):
            line = raw.split("#", 1)[0].rstrip()
            if not line.strip():
                continue
            if line.startswith("tile "):
                flush()
                parts = line.split()
                try:
                    cur_index = int(parts[1], 0)
                except (IndexError, ValueError):
                    die(f"{path}:{n}: bad tile header {line!r}")
                lineno_of_tile = n
                rows = []
            else:
                row = line.strip()
                if cur_index is None:
                    die(f"{path}:{n}: pixel row outside a tile block")
                if len(row) != 8 or any(c not in PIX for c in row):
                    die(f"{path}:{n}: bad pixel row {row!r} (need 8 chars of .0123)")
                rows.append(row)
    flush()


def main():
    args = sys.argv[1:]
    pad = 0
    if args and args[0] == "--pad":
        pad = int(args[1], 0)
        args = args[2:]
    if len(args) < 2:
        die("usage: build_chr.py [--pad N] out.chr in1.txt [in2.txt ...]")
    out_path, inputs = args[0], args[1:]

    tiles = {}
    for path in inputs:
        parse_file(path, tiles)
    if not tiles:
        die("no tiles defined")

    count = max(tiles) + 1
    blob = b"".join(tiles.get(i, bytes(16)) for i in range(count))
    if pad:
        if len(blob) > pad:
            die(f"{len(blob)} bytes of tiles exceeds pad size {pad}")
        blob += bytes(pad - len(blob))
    with open(out_path, "wb") as f:
        f.write(blob)
    print(f"{out_path}: {count} tiles, {len(blob)} bytes")


if __name__ == "__main__":
    main()
