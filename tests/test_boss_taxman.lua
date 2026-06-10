local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")
local D = H.DBG
local F = H.FLAG

local function flags() return memory.readbyte(D.flags) end
local function has(bit) return (flags() % (bit + bit)) >= bit end

-- B+Up+Start: boss arena of world 2 (Turbo Taxman)
H.wait(120)
for i = 1, 3 do
  joypad.set(1, { B = true, up = true, start = true })
  emu.frameadvance()
end
joypad.set(1, {})
H.wait_until(D.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(30)
H.assert_eq(D.world, 2, "world 2 boss arena")

for i = 1, 240 do
  joypad.set(1, { right = true })
  emu.frameadvance()
  if memory.readbyte(D.boss) > 0 then break end
end
H.assert_eq(D.boss, 6, "Turbo Taxman spawned at full hp")
H.assert_true(has(F.ROCKET), "have the rocket")
H.screenshot("taxman")

-- fight: read boss x from OAM (tile 48 = taxman top-left).
-- taunt (phase 1): face the boss and shoot. dash (phase 0): jump it.
local frames = 0
local n = 0
while memory.readbyte(D.boss) > 0 and frames < 5400 do
  local phase = memory.readbyte(0xFE)
  local bx = H.find_sprite(48)
  local px = memory.readbyte(D.px)
  local btns = {}
  n = n + 1
  if bx then
    local toward_right = bx > px
    if phase == 0 then
      local dist = math.abs(bx - px)
      if dist < 64 then
        btns.A = true -- dash close: get airborne
      end
    else
      -- face the boss, keep ~70px distance, fire
      if toward_right then btns.right = (px < bx - 70) end
      if not toward_right then btns.left = (px > bx + 70) end
      if n % 4 == 0 then
        -- 1-frame facing tap toward boss before the shot lands next frame
        btns.right = toward_right
        btns.left = not toward_right
      end
      btns.B = (n % 8 == 0)
    end
  end
  joypad.set(1, btns)
  emu.frameadvance()
  frames = frames + 1
  if memory.readbyte(D.lives) < 2 then break end
end
H.assert_eq(D.boss, 0, "Turbo Taxman defeated")
H.wait_until(D.state, H.STATE.LEVEL_DONE, 600, "fight ends the level")
H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_boss_taxman")
