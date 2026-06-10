-- Shared FCEUX test harness.
-- Debug block addresses MUST match src/debug.h, state values src/defs.h.

local H = {}

H.DBG = {
  state = 0xF0, world = 0xF1, level = 0xF2, px = 0xF3, py = 0xF4,
  lives = 0xF5, heartbeat = 0xF6, last_error = 0xF7,
  cam_lo = 0xF8, cam_hi = 0xF9, refund = 0xFA, flags = 0xFB, ents = 0xFC,
  boss = 0xFD,
  magic = 0xFF,
}
-- flags bits: 1=shield 2=rocket 4=coffee 8=iframes
H.FLAG = { SHIELD = 1, ROCKET = 2, COFFEE = 4, IFRAMES = 8 }
H.STATE = {
  BOOT = 0, TITLE = 1, GAME = 2, PAUSED = 3, DEATH = 4, GAME_OVER = 5,
  LEVEL_DONE = 6, PASSWORD = 7, LEVEL_INTRO = 8, BOSS = 9,
  WORLD_CLEAR = 10, ENDING = 11,
}
H.MAGIC = 0xA5

local results = {}
local failed = false
local RESULT_FILE = os.getenv("RESULT_FILE") or "build/test-results/result.txt"
local SHOT_DIR = os.getenv("SCREENSHOT_DIR") or "build/screenshots"

local function record(ok, label, detail)
  failed = failed or not ok
  local line = string.format("%s: %s%s", ok and "ok" or "FAIL", label,
    detail and (" -- " .. detail) or "")
  results[#results + 1] = line
  print(line)
end

H.record = record

function H.wait(frames)
  for _ = 1, frames do emu.frameadvance() end
end

-- Tap a button for `frames` frames (default 2), then release for 2.
function H.press(button, frames)
  for _ = 1, (frames or 2) do
    joypad.set(1, { [button] = true })
    emu.frameadvance()
  end
  for _ = 1, 2 do
    joypad.set(1, {})
    emu.frameadvance()
  end
end

-- Hold multiple buttons, e.g. H.hold({right=true, A=true}, 60)
function H.hold(buttons, frames)
  for _ = 1, frames do
    joypad.set(1, buttons)
    emu.frameadvance()
  end
end

function H.rd(addr)
  return memory.readbyte(addr)
end

function H.assert_eq(addr, expected, label)
  local v = memory.readbyte(addr)
  record(v == expected, label,
    string.format("addr $%04X = %d, expected %d", addr, v, expected))
  return v == expected
end

function H.assert_true(cond, label, detail)
  record(cond, label, detail)
  return cond
end

-- Spin until RAM[addr] == value or timeout; records the outcome.
function H.wait_until(addr, value, timeout_frames, label)
  for _ = 1, timeout_frames do
    if memory.readbyte(addr) == value then
      record(true, label)
      return true
    end
    emu.frameadvance()
  end
  record(false, label, string.format(
    "timeout after %d frames; addr $%04X = %d",
    timeout_frames, addr, memory.readbyte(addr)))
  return false
end

-- Assert the main loop is alive: heartbeat must change within `frames`.
function H.assert_alive(frames, label)
  local h0 = memory.readbyte(H.DBG.heartbeat)
  H.wait(frames or 10)
  record(memory.readbyte(H.DBG.heartbeat) ~= h0, label or "heartbeat advancing")
end

-- Deterministic screenshot: dump the framebuffer to <SHOT_DIR>/<name>.ppm
function H.screenshot(name)
  local f = io.open(SHOT_DIR .. "/" .. name .. ".ppm", "wb")
  if not f then
    record(false, "screenshot " .. name, "cannot open output file")
    return
  end
  f:write("P6\n256 240\n255\n")
  local rows = {}
  for y = 0, 239 do
    local row = {}
    for x = 0, 255 do
      local r, g, b = emu.getscreenpixel(x, y, true)
      row[#row + 1] = string.char(r, g, b)
    end
    rows[#rows + 1] = table.concat(row)
  end
  f:write(table.concat(rows))
  f:close()
  print("screenshot: " .. name .. ".ppm")
end

-- Write the result file and quit the emulator. Always call last.
function H.finish(testname)
  local f = io.open(RESULT_FILE, "w")
  if f then
    f:write("TEST: " .. testname .. "\n")
    for _, line in ipairs(results) do f:write(line .. "\n") end
    f:write("RESULT: " .. (failed and "FAIL" or "PASS") .. "\n")
    f:close()
  end
  emu.exit()
end

-- Scan the OAM shadow ($0200) for a sprite using `tile`; returns x, y or nil.
function H.find_sprite(tile)
  for i = 0, 63 do
    local base = 0x0200 + i * 4
    if memory.readbyte(base + 1) == tile then
      return memory.readbyte(base + 3), memory.readbyte(base)
    end
  end
  return nil
end

emu.speedmode("maximum")
return H

