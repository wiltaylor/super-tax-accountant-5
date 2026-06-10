# Super Tax Accountant 5 — build / run / test (cc65 + neslib + FCEUX)

set shell := ["bash", "-euo", "pipefail", "-c"]

name      := 'game'
build_dir := 'build'
rom_dir   := 'rom'
rom       := rom_dir / name + '.nes'
cfg       := 'cfg/game.cfg'
# FCEUX's Qt window renders blank on native Wayland + NVIDIA; force XWayland
fceux     := 'env QT_QPA_PLATFORM=xcb ' + env('FCEUX', 'fceux')
root      := justfile_directory()
cflags    := '-Oirs --static-locals --target nes --add-source -I vendor/neslib -I src'

# headless wrapper: empty when a display exists, xvfb-run otherwise
_headless := if env('DISPLAY', '') == '' { 'xvfb-run -a' } else { '' }

# List available recipes
default:
    @just --list

# --- build ---------------------------------------------------------------

# Generate CHR, music, and SFX data from text asset definitions
[group('build')]
assets:
    @mkdir -p {{build_dir}}/assets {{build_dir}}/gen/banks
    python3 tools/build_chr.py {{build_dir}}/assets/bg.chr assets/tiles/font.txt assets/tiles/bg_w1.txt
    python3 tools/build_chr.py {{build_dir}}/assets/sprites.chr assets/tiles/sprites.txt
    python3 tools/build_music.py assets/music {{build_dir}}/gen/music_data.s
    python3 tools/build_sfx.py assets/sfx/sfx.txt {{build_dir}}/gen/sfx_data.s
    python3 tools/build_level.py assets/levels 1 {{build_dir}}/gen/banks/levels_w1.s
    python3 tools/build_level.py assets/levels 2 {{build_dir}}/gen/banks/levels_w2.s
    python3 tools/build_level.py assets/levels 3 {{build_dir}}/gen/banks/levels_w3.s
    python3 tools/build_level.py assets/levels 4 {{build_dir}}/gen/banks/levels_w4.s
    python3 tools/build_level.py assets/levels 5 {{build_dir}}/gen/banks/levels_w5.s

# Compile, assemble, and link rom/game.nes; validates the header afterwards
[group('build')]
build: assets && check
    #!/usr/bin/env bash
    set -euo pipefail
    cd {{root}}
    mkdir -p {{build_dir}}/obj {{rom_dir}}
    objs=()
    for c in src/*.c; do
        b=$(basename "${c%.c}")
        cc65 {{cflags}} -o {{build_dir}}/obj/$b.s "$c"
        ca65 {{build_dir}}/obj/$b.s -g -o {{build_dir}}/obj/$b.o
        objs+=({{build_dir}}/obj/$b.o)
    done
    for s in src/asm/*.s {{build_dir}}/gen/banks/*.s; do
        b=$(basename "${s%.s}")
        ca65 "$s" -g -I vendor/neslib -I {{build_dir}}/gen \
            --bin-include-dir {{build_dir}}/assets -o {{build_dir}}/obj/$b.o
        objs+=({{build_dir}}/obj/$b.o)
    done
    ld65 -C {{cfg}} -o {{rom}} \
        --dbgfile {{rom_dir}}/{{name}}.dbg -m {{rom_dir}}/{{name}}.map \
        "${objs[@]}" nes.lib
    echo "built {{rom}} ($(stat -c%s {{rom}}) bytes)"

# Validate the iNES header, mapper, and size of the built ROM
[group('build')]
check:
    python3 tools/check_rom.py {{rom}}

# Refresh the browser-playable copy of the ROM in docs/ (GitHub Pages)
[group('build')]
web: build
    cp {{rom}} docs/game.nes
    @echo "docs/ updated — commit it to publish via GitHub Pages"

# Remove all build outputs
[group('build')]
clean:
    rm -rf {{build_dir}} {{rom_dir}}

# --- run -----------------------------------------------------------------

# Play the game in FCEUX (windowed)
[group('run')]
run: build
    {{fceux}} {{rom}}

# Play with an on-screen overlay of the debug RAM block
[group('run')]
debug: build
    PROJECT_ROOT={{root}} {{fceux}} --loadlua tests/debug_overlay.lua {{rom}}

# Boot the ROM, wait `frames`, save a screenshot to build/screenshots, exit
[group('run')]
screenshot frames='180': build
    @mkdir -p {{build_dir}}/screenshots
    PROJECT_ROOT={{root}} FRAMES={{frames}} \
        SCREENSHOT_DIR={{root}}/{{build_dir}}/screenshots \
        SDL_AUDIODRIVER=dummy \
        {{_headless}} timeout 120 {{fceux}} --loadlua tests/screenshot.lua {{rom}}

# --- test ----------------------------------------------------------------

# Run all tests/test_*.lua under FCEUX; fails if any test fails or hangs
[group('test')]
test: build
    #!/usr/bin/env bash
    set -euo pipefail
    cd {{root}}
    mkdir -p {{build_dir}}/test-results {{build_dir}}/screenshots
    rm -f {{build_dir}}/test-results/*.txt
    python3 tools/test_password.py
    for t in tests/test_*.lua; do
        n=$(basename "$t" .lua)
        echo "== $n =="
        PROJECT_ROOT={{root}} \
        RESULT_FILE={{root}}/{{build_dir}}/test-results/$n.txt \
        SCREENSHOT_DIR={{root}}/{{build_dir}}/screenshots \
        SDL_AUDIODRIVER=dummy \
        {{_headless}} timeout 120 {{fceux}} --loadlua "$t" {{rom}} || true
    done
    python3 tools/check_results.py {{build_dir}}/test-results tests
