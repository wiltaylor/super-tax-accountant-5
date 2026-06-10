#!/usr/bin/env python3
"""One-shot generator for world 2-5 level text files.

Levels are built by concatenating pre-validated patterns (each enters and
exits at floor level and respects the player's jump: max 2-row climbs,
gaps <= 4 columns). Output files are committed and hand-editable; this
script is NOT part of the build.

Usage: gen_world_levels.py  (run from the repo root)
"""

import random

ROWS = 13
FLOOR = 12


class Level:
    def __init__(self):
        self.cols = []  # list of 13-char column strings (row 0 at index 0)

    def width(self):
        return len(self.cols)

    def add(self, grid):
        """grid: list of 13 strings, all same width — append columns."""
        w = len(grid[0])
        assert all(len(r) == w for r in grid), grid
        for c in range(w):
            self.cols.append("".join(grid[r][c] for r in range(ROWS)))

    def rows(self):
        return ["".join(col[r] for col in self.cols) for r in range(ROWS)]


def G(*rows):
    """Pattern helper: pad rows of equal width into a 13-row grid."""
    w = len(rows[0])
    pad = ["." * w] * (ROWS - len(rows))
    return pad + list(rows)


def flat(w, deco=""):
    g = G("C" * w)
    return g


def receipts_flat(w=8):
    top = ["." * w for _ in range(ROWS - 1)]
    r = list("." * w)
    for i in range(2, w - 2, 2):
        r[i] = "r"
    top[11] = "".join(r)
    return top[:ROWS - 1] + ["C" * w]


def steps_receipt():
    return G(
        "....rr..",
        "...CCC..",
        "........",
        "..C.....",
        "CCCCCCCC",
    )


def gap(width, bridge=False):
    w = width + 6
    rows = ["." * w for _ in range(ROWS)]
    if bridge:
        rows[9] = "." * 2 + "=" * (width + 2) + "." * 2
        rows[8] = "." * 3 + "r" * width + "." * (w - 3 - width)
    rows[12] = "CCC" + "." * width + "C" * (w - 3 - width)
    return rows


def spikes(n, over_girder=True):
    w = n + 6
    rows = ["." * w for _ in range(ROWS)]
    if over_girder:
        rows[9] = ".." + "=" * (n + 2) + "." * (w - 4 - n)
        rows[8] = "..." + "r" * n + "." * (w - 3 - n)
    rows[11] = "..." + "x" * n + "." * (w - 3 - n)
    rows[12] = "C" * w
    return rows


def patrol(enemy="s", w=10):
    rows = ["." * w for _ in range(ROWS)]
    mid = w // 2
    if enemy == "p":
        r = list(rows[6])
        r[mid] = "p"
        rows[6] = "".join(r)
    else:
        r = list(rows[11])
        r[mid] = "s"
        rows[11] = "".join(r)
    rows[12] = "C" * w
    return rows


def powerup(ch):
    rows = ["." * 6 for _ in range(ROWS)]
    r = list(rows[11])
    r[3] = ch
    rows[11] = "".join(r)
    rows[12] = "C" * 6
    return rows


def wall():
    return G(
        "....BB....",
        "....BB....",
        "CCCCCCCCCC",
    )


def stairs():
    return G(
        "......rrr.....",
        ".....=====....",
        "..............",
        "..rr..........",
        ".====.........",
        "..............",
        "..............",
        "CCCCCCCCCCCCCC",
    )


def start_pad():
    g = ["." * 6 for _ in range(ROWS)]
    r = list(g[11])
    r[3] = "@"
    g[11] = "".join(r)
    g[12] = "C" * 6
    return g


def arena():
    return G("C" * 16)


def build_level(world, lnum, rng):
    lvl = Level()
    lvl.add(start_pad())
    diff = (world - 2) * 2 + lnum  # 1..11 rough difficulty
    boss = lnum == 4

    pool = [
        lambda: receipts_flat(8),
        lambda: steps_receipt(),
        lambda: gap(2 + min(2, diff // 4), bridge=rng.random() < 0.6),
        lambda: spikes(2 + min(3, diff // 3)),
        lambda: patrol("s"),
        lambda: patrol("p" if diff >= 3 else "s"),
        lambda: stairs(),
        lambda: wall(),
    ]
    n_patterns = 6 + min(4, diff // 2)
    # one powerup per level, type varies
    pu = ["R", "S", "K", "R"][lnum - 1]
    inject_at = rng.randrange(1, n_patterns - 1)

    for i in range(n_patterns):
        if i == inject_at:
            lvl.add(powerup(pu))
        lvl.add(rng.choice(pool)())
        if lvl.width() > 130:
            break

    if boss:
        lvl.add(flat(4))
        lvl.add(arena())
    else:
        lvl.add(receipts_flat(8))
        lvl.add(flat(6))
    return lvl


NAMES = {
    2: "Deduction Desert",
    3: "Loophole Lagoon",
    4: "Capital Gains Castle",
    5: "I.R.S. Headquarters",
}


def main():
    for world in range(2, 6):
        for lnum in range(1, 5):
            rng = random.Random(world * 10 + lnum)
            lvl = build_level(world, lnum, rng)
            path = f"assets/levels/w{world}l{lnum}.txt"
            with open(path, "w") as f:
                f.write(f"# W{world}-{lnum}: {NAMES[world]}\n")
                if lnum == 4:
                    f.write("!boss\n")
                for row in lvl.rows():
                    f.write(row + "\n")
            print(f"{path}: {lvl.width()} cols")
        # boss test arena (slot 6)
        with open(f"assets/levels/w{world}l6.txt", "w") as f:
            f.write(f"# W{world}-6: boss test arena\n!boss\n")
            rows = ["." * 32 for _ in range(ROWS)]
            r = list(rows[11]); r[2] = "@"; r[5] = "R"; rows[11] = "".join(r)
            rows[12] = "C" * 32
            for row in rows:
                f.write(row + "\n")
        # legend: same metatiles in every world
        with open(f"assets/levels/legend_w{world}.txt", "w") as f:
            f.write(open("assets/levels/legend_w1.txt").read())


if __name__ == "__main__":
    main()
