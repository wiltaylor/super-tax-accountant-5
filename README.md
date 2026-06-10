# Super Tax Accountant 5

A complete homebrew NES game: a side-scrolling platformer where the world's
last tax accountant battles through 5 worlds of taxing action to defeat The
Dreaded Penalty Phantom. See `cover.png` for the box art that started it all.

| Title | Gameplay | Final boss |
|---|---|---|
| ![Title screen](docs/shot_title.png) | ![Gameplay](docs/shot_gameplay.png) | ![Penalty Phantom](docs/shot_phantom.png) |

- 5 worlds x 4 levels: W-2 Warehouse, Deduction Desert, Loophole Lagoon,
  Capital Gains Castle, I.R.S. Headquarters
- collect receipts to grow your refund; stomp staplers and paper planes
- power-ups: Receipt Rocket (B to fire), Deduction Shield, Coffee of Focus
- three bosses: The Auditron, Turbo Taxman, The Dreaded Penalty Phantom
- password save system ("ENTER AUDIT CODE" — press Select on the title)

## Play in your browser

The `docs/` folder is a self-contained web page that runs the ROM with the
[jsnes](https://github.com/bfirsh/jsnes) emulator.

To publish it: push this repo to GitHub, then in the repository settings
enable **Pages → Deploy from a branch → `main` / `docs`**. The game will be
live at `https://<user>.github.io/<repo>/`.

To try it locally:

    python3 -m http.server -d docs 8080   # then open http://localhost:8080

Browser controls: arrows move, **X** = A (jump), **Z** = B (fire),
**Enter** = Start, **Right Shift** = Select. After changing the game, run
`just web` to refresh the ROM copy in `docs/`.

## Building and running natively

Requires: `cc65` (AUR), `fceux` (+ `xorg-server-xvfb` for headless tests),
`just`, `python3`.

    just build       # assets -> compile -> link -> rom/game.nes (+ validation)
    just run         # play in FCEUX
    just debug       # play with a live RAM-state overlay
    just test        # automated Lua test suite (headless-capable)
    just screenshot  # boot, capture a frame to build/screenshots/
    just web         # refresh docs/game.nes for the web page

## Controls (NES / FCEUX)

- D-pad: move | A: jump (hold for higher) | B: fire receipt rocket
- Title: Start = new game, Select = password entry

Debug combos on the title screen (also used by the test suite):
- Select+Start: entity test arena | B+Start: boss arena
  (with B: Up/Left/Down/Right picks world 2/3/4/5)
- Select during gameplay: skip level

## How it's put together

Everything is generated from text files — no binary assets are committed
(except the built ROM copy in `docs/` for the web page):

- `assets/tiles/*.txt`   ASCII pixel art -> CHR via `tools/build_chr.py`
- `assets/levels/*.txt`  ASCII maps -> banked level data via `tools/build_level.py`
- `assets/music/*.txt`   text notation -> famitone2 data via `tools/build_music.py`
- `assets/sfx/sfx.txt`   parameter specs -> APU register streams via `tools/build_sfx.py`

Mapper 2 (UNROM): 128KB PRG, CHR-RAM. All code lives in the fixed bank
(plus a bank-6 overlay for menu screens); banks 1-5 hold per-world data,
bank 0 holds music. `cfg/game.cfg` is the linker map of all of this.

The game maintains a debug block at $F0-$FF (state, position, lives, boss
hp, heartbeat) which `tests/*.lua` assert against under FCEUX — that RAM
contract is what lets the whole game be developed and regression-tested
without a human watching the screen. `src/debug.h` and `tests/harness.lua`
must stay in sync.
