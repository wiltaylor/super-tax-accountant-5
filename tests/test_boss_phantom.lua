local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")
local D = H.DBG
local F = H.FLAG

local function flags() return memory.readbyte(D.flags) end
local function has(bit) return (flags() % (bit + bit)) >= bit end

-- B+Right+Start: boss arena of world 5 (Penalty Phantom)
H.wait(120)
for i = 1, 3 do
  joypad.set(1, { B = true, right = true, start = true })
  emu.frameadvance()
end
joypad.set(1, {})
H.wait_until(D.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(30)
H.assert_eq(D.world, 5, "world 5 boss arena")

for i = 1, 240 do
  joypad.set(1, { right = true })
  emu.frameadvance()
  if memory.readbyte(D.boss) > 0 then break end
end
H.assert_eq(D.boss, 10, "Penalty Phantom spawned at full hp")
H.assert_true(has(F.ROCKET), "have the rocket")
H.screenshot("phantom")

-- the phantom floats at y~144: jump and fire at the apex from a distance.
-- boss x comes from OAM (tile 64 = phantom top-left).
local frames = 0
while memory.readbyte(D.boss) > 0 and frames < 7200 do
  local bx = H.find_sprite(64)
  local px = memory.readbyte(D.px)
  if bx and math.abs(bx - px) < 50 then
    -- too close: the phantom floats, so the ground is safe — walk through
    -- underneath it toward the open side of the arena
    local through = (px < 120) and { right = true } or { left = true }
    for i = 1, 40 do
      joypad.set(1, through)
      emu.frameadvance()
      frames = frames + 1
    end
  elseif bx then
    -- hold position if a penalty notice (tile 31) is incoming: papers fly
    -- at jump height, standing under them is safe
    local nx = H.find_sprite(31)
    if nx and math.abs(nx - px) < 90 then
      joypad.set(1, {})
      emu.frameadvance()
      frames = frames + 1
    else
    -- face it, then jump and fire near the apex
    local face = (bx > px) and { right = true } or { left = true }
    joypad.set(1, face)
    emu.frameadvance()
    for i = 1, 16 do
      joypad.set(1, { A = true, B = (i == 12) })
      emu.frameadvance()
    end
    for i = 1, 12 do
      joypad.set(1, {})
      emu.frameadvance()
    end
    frames = frames + 29
    end
  else
    joypad.set(1, {})
    emu.frameadvance()
    frames = frames + 1
  end
  if memory.readbyte(D.lives) < 3 then break end
end
H.assert_eq(D.boss, 0, "Penalty Phantom deducted from existence")
H.wait_until(D.state, H.STATE.LEVEL_DONE, 600, "fight ends the level")
H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_boss_phantom")
