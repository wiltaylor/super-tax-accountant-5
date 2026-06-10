local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")

local D = H.DBG
local F = H.FLAG

local function flags() return memory.readbyte(D.flags) end
local function has(bit) return (flags() % (bit + bit)) >= bit end
local function world_x()
  return memory.readbyte(D.cam_lo) + 256 * memory.readbyte(D.cam_hi)
    + memory.readbyte(D.px)
end

local function hold_until(buttons, pred, timeout, label)
  for i = 1, timeout do
    joypad.set(1, buttons)
    emu.frameadvance()
    if pred() then
      H.record(true, label)
      return true
    end
  end
  H.record(false, label, "timeout after " .. timeout .. " frames")
  return false
end

local function advance_shooting(pred, timeout, label)
  local n = 0
  for i = 1, timeout do
    n = n + 1
    joypad.set(1, { right = true, B = (n % 12 == 0) })
    emu.frameadvance()
    if pred() then
      H.record(true, label)
      return true
    end
  end
  H.record(false, label, "timeout after " .. timeout .. " frames")
  return false
end

-- enter the test arena from the title: hold Select while pressing Start
local function enter_arena(label)
  H.wait_until(D.state, H.STATE.TITLE, 1200, label .. ": at title")
  H.wait(30)
  for i = 1, 3 do
    joypad.set(1, { select = true, start = true })
    emu.frameadvance()
  end
  joypad.set(1, {})
  H.wait_until(D.state, H.STATE.GAME, 300, label .. ": gameplay")
  H.wait(40)
end

H.wait(100)
enter_arena("run 1")
H.assert_eq(D.level, 5, "test arena (level 5) loaded")

-- === run 1: pickups, shooting, shield + rocket as hit absorbers ===
hold_until({ right = true }, function()
  return memory.readbyte(D.refund) >= 2
end, 240, "collected two receipts")

hold_until({ right = true }, function() return has(F.ROCKET) end,
  240, "collected receipt rocket")

local e0 = memory.readbyte(D.ents)
local killed = false
for volley = 1, 40 do
  joypad.set(1, { B = true })
  emu.frameadvance()
  for i = 1, 10 do
    joypad.set(1, {})
    emu.frameadvance()
  end
  if memory.readbyte(D.ents) < e0 then killed = true break end
end
H.assert_true(killed, "receipt rocket killed the stapler")
H.assert_eq(D.lives, 3, "no damage taken so far")

hold_until({ right = true }, function() return has(F.SHIELD) end,
  400, "collected deduction shield")
H.screenshot("arena_shield")

hold_until({ right = true }, function() return not has(F.SHIELD) end,
  600, "shield absorbed a stapler hit")
H.assert_eq(D.lives, 3, "still alive after shield hit")
H.assert_true(has(F.IFRAMES), "mercy frames active after the hit")

hold_until({ right = true }, function() return not has(F.ROCKET) end,
  900, "rocket absorbed the next stapler hit")
H.assert_eq(D.lives, 3, "still alive after rocket hit")

hold_until({ right = true }, function()
  return memory.readbyte(D.state) == H.STATE.LEVEL_DONE
end, 900, "run 1 reached the end of the level")

-- === run 2: defenseless walk — stapler 3 kills, lives drop, respawn ===
enter_arena("run 2")
hold_until({ right = true }, function()
  return memory.readbyte(D.lives) == 2
end, 2400, "unprotected hit costs a life")
H.wait_until(D.state, H.STATE.GAME, 600, "respawned into the level")
H.wait(40)

-- === run 3 (after respawn): coffee from the platform, run to the end ===
advance_shooting(function() return world_x() >= 500 end, 1200,
  "fought back to the coffee platform")
H.hold({}, 20)

local got = false
for try = 1, 4 do
  for i = 1, 20 do
    joypad.set(1, { right = true, A = true })
    emu.frameadvance()
  end
  for i = 1, 30 do
    joypad.set(1, { left = true })
    emu.frameadvance()
    if has(F.COFFEE) then got = true break end
  end
  if got then break end
  for i = 1, 30 do
    joypad.set(1, { right = true })
    emu.frameadvance()
    if has(F.COFFEE) then got = true break end
  end
  if got then break end
end
H.assert_true(got, "collected coffee of focus from the platform")
H.screenshot("arena_coffee")

hold_until({ right = true }, function()
  return memory.readbyte(D.state) == H.STATE.LEVEL_DONE
end, 900, "coffee run reached the end of the level")
H.assert_eq(D.lives, 2, "no extra deaths during the coffee run")

H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_entities")
