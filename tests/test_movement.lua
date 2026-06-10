local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")

-- boot to gameplay
H.wait(120)
H.press("start", 3)
H.wait_until(H.DBG.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(60) -- spawn lands on the crate at (40,152); fine, we just need rest

-- run right onto the open floor
local x0 = H.rd(H.DBG.px)
H.hold({ right = true }, 50)
H.hold({}, 10)
local x1 = H.rd(H.DBG.px)
H.assert_true(x1 > x0 + 30, "holding right moves player right",
  string.format("px %d -> %d", x0, x1))

-- run left a little (stay clear of the crate overhang at x<64)
H.hold({ left = true }, 25)
H.hold({}, 10)
local x2 = H.rd(H.DBG.px)
H.assert_true(x2 < x1 - 15, "holding left moves player left",
  string.format("px %d -> %d", x1, x2))

-- settled on the main floor in open air (x ~90-110)
H.wait(30)
local ystand = H.rd(H.DBG.py)
H.assert_true(ystand == 200, "player standing on the floor",
  "py = " .. ystand)

-- jump: y should rise at least 24px, then settle back to the floor
local ymin = 255
for i = 1, 40 do
  joypad.set(1, { A = true })
  emu.frameadvance()
  local y = H.rd(H.DBG.py)
  if y < ymin then ymin = y end
end
H.assert_true(ymin < ystand - 24, "jump lifts the player",
  string.format("stand y=%d, peak y=%d", ystand, ymin))
H.hold({}, 90)
local yland = H.rd(H.DBG.py)
H.assert_true(yland == ystand, "player lands back on the floor",
  string.format("stand y=%d, landed y=%d", ystand, yland))

-- variable jump: a 3-frame tap must peak measurably lower than a full hold
local ymin2 = 255
joypad.set(1, { A = true })
emu.frameadvance()
joypad.set(1, { A = true })
emu.frameadvance()
joypad.set(1, { A = true })
for i = 1, 40 do
  emu.frameadvance()
  joypad.set(1, {})
  local y = H.rd(H.DBG.py)
  if y < ymin2 then ymin2 = y end
end
H.assert_true(ymin2 > ymin + 8, "short tap jumps lower than full hold",
  string.format("hold peak y=%d, tap peak y=%d", ymin, ymin2))
H.hold({}, 60)

-- wall: hold right; the crate stack at x=144 (floor level) must stop us
H.hold({ right = true }, 240)
local xwall = H.rd(H.DBG.px)
H.assert_true(xwall > 110 and xwall < 140, "blocked by the crate wall",
  "px = " .. xwall)

H.assert_eq(H.DBG.last_error, 0, "no in-game error")
H.screenshot("movement_end")
H.finish("test_movement")
