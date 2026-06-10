local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")
local D = H.DBG
local F = H.FLAG

local function flags() return memory.readbyte(D.flags) end
local function has(bit) return (flags() % (bit + bit)) >= bit end

-- enter the boss arena: hold B while pressing Start
H.wait(120)
for i = 1, 3 do
  joypad.set(1, { B = true, start = true })
  emu.frameadvance()
end
joypad.set(1, {})
H.wait_until(D.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(30)
H.assert_eq(D.level, 6, "boss arena (level 6) loaded")

-- grab the rocket, then walk right until the fight starts
local okr = false
for i = 1, 240 do
  joypad.set(1, { right = true })
  emu.frameadvance()
  if not okr and has(F.ROCKET) then okr = true end
  if memory.readbyte(D.boss) > 0 then break end
end
H.assert_true(okr, "collected the rocket on the way in")
H.assert_eq(D.boss, 6, "Auditron spawned at full hp")
H.wait(5)
H.assert_eq(D.state, H.STATE.BOSS, "boss state active")
H.screenshot("boss_start")

-- retreat to the left edge, face right again, then shoot until it's down
for i = 1, 60 do
  joypad.set(1, { left = true })
  emu.frameadvance()
end
for i = 1, 2 do
  joypad.set(1, { right = true })
  emu.frameadvance()
end
local frames = 0
local died = false
while memory.readbyte(D.boss) > 0 and frames < 1800 do
  joypad.set(1, { B = true })
  emu.frameadvance()
  frames = frames + 1
  for i = 1, 5 do
    joypad.set(1, {})
    emu.frameadvance()
    frames = frames + 1
  end
  if memory.readbyte(D.lives) < 3 then died = true break end
end
H.assert_true(not died, "took no deaths during the fight")
H.assert_eq(D.boss, 0, "Auditron defeated")
H.screenshot("boss_dead")

H.wait_until(D.state, H.STATE.LEVEL_DONE, 600, "boss defeat ends the level")
H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_boss")
