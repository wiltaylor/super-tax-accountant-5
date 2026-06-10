local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")

-- cam_x is exposed at DBG_T0/T1 ($F8 lo, $F9 hi) while in gameplay
local function cam()
  return memory.readbyte(0xF8) + 256 * memory.readbyte(0xF9)
end

H.wait(120)
H.press("start", 3)
H.wait_until(H.DBG.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(60)

H.assert_true(cam() == 0, "camera starts at 0", "cam = " .. cam())

-- walk right with periodic jumps; camera must advance monotonically.
-- jump pattern: hold A for 20 frames every ~50 frames while running right.
local last = 0
local mono = true
local frames = 0
local done = false
for cycle = 1, 60 do
  for i = 1, 30 do
    joypad.set(1, { right = true })
    emu.frameadvance()
  end
  for i = 1, 20 do
    joypad.set(1, { right = true, A = true })
    emu.frameadvance()
  end
  frames = frames + 50
  local c = cam()
  if c < last then mono = false end
  last = c
  if cycle == 8 then H.screenshot("scroll_mid") end
  if memory.readbyte(H.DBG.state) ~= H.STATE.GAME then
    done = true
    break
  end
end

H.assert_true(mono, "camera only moves forward")
H.assert_true(last > 600, "camera scrolled well past one screen",
  "cam = " .. last)
H.assert_true(done, "reached the end of the level",
  string.format("state=%d cam=%d px=%d", memory.readbyte(H.DBG.state),
    cam(), memory.readbyte(H.DBG.px)))
H.wait(30)
H.assert_eq(H.DBG.state, H.STATE.LEVEL_DONE, "level-done screen shown")
H.screenshot("level_done")
H.assert_alive(10, "alive on level-done screen")

H.finish("test_scroll")
