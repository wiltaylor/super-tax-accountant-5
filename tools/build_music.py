#!/usr/bin/env python3
"""Compile text music notation into famitone2 music data (ca65 source).

All song files in the input directory become ONE famitone2 music blob
(the format shares a single instrument table across songs).

File format (assets/music/*.txt):

    song title id=0 tempo=720            # tempo = rows per minute
    inst lead duty=2 vol=12,10,8,7,6,6   # envelopes; last value sustains
    inst bass duty=0 vol=10,8,6 arp=0
    sq1: inst=lead c4:2 e4:2 g4:2 r:2 c5:4
    sq2: inst=lead r:8
    tri: inst=bass c2:4 g2:4
    noi: n12:1 r:3 n12:1 r:3             # nN = noise pitch N (1..15)
    # channel lines may repeat; tokens append. 'noloop' attr = jingle
    # (ends silent instead of looping to the start).

Instruments may be defined in any file; names are global. Output song
order follows id= (0-based, contiguous).

Usage: build_music.py <music_dir> <out.s>
"""

import glob
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import die, note_code, parse_attrs, emit_bytes

CHANNELS = ["sq1", "sq2", "tri", "noi"]


class Inst:
    def __init__(self, name, idx, duty, vol, arp, pitch):
        self.name, self.idx, self.duty = name, idx, duty
        self.vol, self.arp, self.pitch = vol, arp, pitch


class Song:
    def __init__(self, name, sid, tempo, loop):
        self.name, self.id, self.tempo, self.loop = name, sid, tempo, loop
        self.events = {ch: [] for ch in CHANNELS}  # (kind, value, rows)


def parse_env(spec, path, n, signed=False):
    try:
        vals = [int(v) for v in spec.split(",")]
    except ValueError:
        die(f"{path}:{n}: bad envelope {spec!r}")
    for v in vals:
        lo, hi = (-63, 63) if signed else (0, 15)
        if not lo <= v <= hi:
            die(f"{path}:{n}: envelope value {v} out of range")
    return vals


def parse_dir(music_dir):
    insts, songs = {}, {}
    paths = sorted(glob.glob(os.path.join(music_dir, "*.txt")))
    # pass 1: instruments are global, collect them from every file first
    for path in paths:
        with open(path) as f:
            for n, raw in enumerate(f, 1):
                line = raw.strip()
                if not line or line.startswith("#"):
                    continue
                parts = line.split()
                if parts[0] != "inst":
                    continue
                name = parts[1]
                if name in insts:
                    die(f"{path}:{n}: instrument {name!r} redefined")
                a = parse_attrs(parts[2:])
                insts[name] = Inst(
                    name,
                    len(insts),
                    int(a.get("duty", "0")),
                    parse_env(a.get("vol", "15"), path, n),
                    parse_env(a["arp"], path, n, True) if "arp" in a else None,
                    parse_env(a["pitch"], path, n, True) if "pitch" in a else None,
                )
    # pass 2: songs and channel streams
    for path in paths:
        cur_song = None
        with open(path) as f:
            for n, raw in enumerate(f, 1):
                line = raw.strip()
                if not line or line.startswith("#"):
                    continue
                parts = line.split()
                if parts[0] == "inst":
                    continue  # handled in pass 1
                elif parts[0] == "song":
                    name = parts[1]
                    flags = [p for p in parts[2:] if "=" not in p]
                    a = parse_attrs([p for p in parts[2:] if "=" in p])
                    if "id" not in a or "tempo" not in a:
                        die(f"{path}:{n}: song needs id= and tempo=")
                    cur_song = Song(name, int(a["id"]), int(a["tempo"]), "noloop" not in flags)
                    if cur_song.id in songs:
                        die(f"{path}:{n}: song id {cur_song.id} used twice")
                    songs[cur_song.id] = cur_song
                elif parts[0].rstrip(":") in CHANNELS:
                    if cur_song is None:
                        die(f"{path}:{n}: channel line before any song")
                    ch = parts[0].rstrip(":")
                    for tok in parts[1:]:
                        parse_token(cur_song.events[ch], tok, ch, insts, path, n)
                else:
                    die(f"{path}:{n}: unrecognized line {line!r}")
    if not songs:
        die(f"no songs found in {music_dir}")
    ids = sorted(songs)
    if ids != list(range(len(ids))):
        die(f"song ids must be contiguous from 0, got {ids}")
    return insts, [songs[i] for i in ids]


def parse_token(events, tok, ch, insts, path, n):
    if tok.startswith("inst="):
        name = tok[5:]
        if name not in insts:
            die(f"{path}:{n}: unknown instrument {name!r}")
        events.append(("inst", insts[name].idx, 0))
        return
    if ":" not in tok:
        die(f"{path}:{n}: bad token {tok!r} (want note:rows)")
    note, rows = tok.rsplit(":", 1)
    try:
        rows = int(rows)
    except ValueError:
        die(f"{path}:{n}: bad row count in {tok!r}")
    if rows < 1:
        die(f"{path}:{n}: row count must be >= 1 in {tok!r}")
    if note == "r":
        events.append(("note", 0, rows))  # note code 0 = cut/silence
    elif ch == "noi":
        if not note.startswith("n"):
            die(f"{path}:{n}: noise tokens are nN:rows or r:rows, got {tok!r}")
        v = int(note[1:])
        if not 1 <= v <= 15:
            die(f"{path}:{n}: noise pitch {v} out of range 1..15")
        events.append(("note", v, rows))
    else:
        events.append(("note", note_code(note, path, n), rows))


def encode_env(vals, loop_to_last=True):
    """Envelope: values stored as v+192; terminated by 0, loop_offset."""
    data = bytearray(v + 192 & 0xFF for v in vals)
    loop_pos = len(data) - 1 if loop_to_last else 0
    data += bytes([0, loop_pos])
    return bytes(data)


def encode_stream(events, song, label, path="?"):
    """Encode one channel's events into famitone2 stream bytes.

    Returns (bytes, loop_fixup_offset) — the two bytes at the fixup offset
    must be patched with the stream's absolute start address (loop) or, for
    noloop songs, the address of the trailing silent loop.
    """
    out = bytearray()
    total_rows = sum(r for _, _, r in events)
    if total_rows == 0:
        events = events + [("note", 0, 1)]
    for kind, val, rows in events:
        if kind == "inst":
            out.append(0x80 | (val << 1))
            continue
        gap = rows - 1
        if gap == 1:
            out.append((val << 1) | 1)
            gap = 0
        else:
            out.append(val << 1)
        while gap > 0:
            chunk = min(gap, 60)
            # famitone repeat: reading the opcode consumes a row, counter
            # adds 'n' further empty rows -> opcode covers n+1 rows
            out.append(0x80 | ((chunk - 1) << 1) | 1)
            gap -= chunk
    if not song.loop:
        # jingle: end on silence and loop a single silent row forever
        out.append(0 << 1)  # note off, this is the silent loop target
        silent_at = len(out) - 1
        out.append(0xFD)
        fixup = len(out)
        out += b"\x00\x00"
        return bytes(out), fixup, silent_at
    out.append(0xFD)
    fixup = len(out)
    out += b"\x00\x00"
    return bytes(out), fixup, 0


def main():
    if len(sys.argv) != 3:
        die("usage: build_music.py <music_dir> <out.s>")
    music_dir, out_path = sys.argv[1], sys.argv[2]
    insts, songs = parse_dir(music_dir)
    if len(insts) > 32:
        die("too many instruments (famitone2 supports up to 32 here)")

    out = []
    out.append("; generated by tools/build_music.py — do not edit")
    out.append(f"\t.byte {len(songs)}")
    out.append("\t.word @instruments")
    out.append("\t.word @samples-3")
    for s in songs:
        step_ntsc = round(s.tempo * 256 * 6 / 3600)
        step_pal = round(s.tempo * 256 * 6 / 3000)
        chs = ",".join(f"@s{s.id}_{ch}" for ch in CHANNELS)
        out.append(f"\t.word {chs},@s{s.id}_sq1,{step_ntsc},{step_pal} ; {s.name}")

    out.append("@instruments:")
    by_idx = sorted(insts.values(), key=lambda i: i.idx)
    for i in by_idx:
        duty = (i.duty << 6) | 0x30
        arp = f"@env_{i.name}_arp" if i.arp else "@env_zero"
        pitch = f"@env_{i.name}_pitch" if i.pitch else "@env_zero"
        out.append(f"\t.byte ${duty:02x} ; {i.name}")
        out.append(f"\t.word @env_{i.name}_vol,{arp},{pitch}")
        out.append("\t.byte $00")

    out.append("@samples:")
    out.append("\t.byte 0")

    out.append("@env_zero:")
    emit_bytes(out, encode_env([0]))
    for i in by_idx:
        out.append(f"@env_{i.name}_vol:")
        emit_bytes(out, encode_env(i.vol))
        if i.arp:
            out.append(f"@env_{i.name}_arp:")
            emit_bytes(out, encode_env(i.arp))
        if i.pitch:
            out.append(f"@env_{i.name}_pitch:")
            emit_bytes(out, encode_env(i.pitch))

    total = 0
    for s in songs:
        for ch in CHANNELS:
            data, fixup, silent_at = encode_stream(s.events[ch], s, f"s{s.id}_{ch}")
            label = f"@s{s.id}_{ch}"
            target = f"{label}+{silent_at}" if not s.loop else label
            out.append(f"{label}:")
            emit_bytes(out, data[:fixup])
            out.append(f"\t.word {target}")
            total += len(data)
    out.append("")

    with open(out_path, "w") as f:
        f.write("\n".join(out) + "\n")
    names = ", ".join(f"{s.id}:{s.name}" for s in songs)
    print(f"{out_path}: {len(songs)} songs ({names}), {len(insts)} instruments, ~{total} stream bytes")


if __name__ == "__main__":
    main()
