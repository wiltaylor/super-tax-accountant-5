"""Shared helpers for the asset build tools."""

import sys


def die(msg):
    print(f"error: {msg}", file=sys.stderr)
    sys.exit(1)


def parse_attrs(tokens):
    """Parse key=value tokens into a dict; values stay strings."""
    attrs = {}
    for tok in tokens:
        if "=" not in tok:
            die(f"expected key=value, got {tok!r}")
        k, v = tok.split("=", 1)
        attrs[k] = v
    return attrs


def read_lines(path):
    """Yield (lineno, stripped_line) skipping blanks and # comments."""
    with open(path) as f:
        for n, raw in enumerate(f, 1):
            line = raw.split("#", 1)[0].rstrip()
            if line.strip():
                yield n, line


NOTE_SEMI = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


def note_code(token, path, lineno):
    """'c4' / 'c#4' / 'eb3' -> famitone2 note code (1..63, base c2=1)."""
    t = token.lower()
    if len(t) < 2:
        die(f"{path}:{lineno}: bad note {token!r}")
    name, rest = t[0], t[1:]
    if name not in NOTE_SEMI:
        die(f"{path}:{lineno}: bad note name {token!r}")
    semi = NOTE_SEMI[name]
    if rest.startswith("#"):
        semi += 1
        rest = rest[1:]
    elif rest.startswith("b"):
        semi -= 1
        rest = rest[1:]
    try:
        octave = int(rest)
    except ValueError:
        die(f"{path}:{lineno}: bad octave in {token!r}")
    code = (octave - 2) * 12 + semi + 1
    if not 1 <= code <= 63:
        die(f"{path}:{lineno}: note {token!r} out of famitone2 range (c2..d7)")
    return code


def emit_bytes(out, data, per_line=16):
    for i in range(0, len(data), per_line):
        chunk = ",".join(f"${b:02x}" for b in data[i : i + per_line])
        out.append(f"\t.byte {chunk}")
