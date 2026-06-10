local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")
local D = H.DBG

-- start a normal game
H.wait(120)
H.press("start", 3)
H.wait_until(D.state, H.STATE.GAME, 300, "reached gameplay")
H.wait(30)
H.assert_eq(D.world, 1, "world 1")
H.assert_eq(D.level, 1, "level 1")

-- Select = debug level skip; walk the whole world via skips
for lv = 2, 4 do
  H.press("select", 3)
  H.wait_until(D.state, H.STATE.LEVEL_DONE, 120, "level " .. (lv - 1) .. " done")
  H.wait_until(D.state, H.STATE.GAME, 400, "advanced to next level")
  H.wait(30)
  H.assert_eq(D.level, lv, "now in level " .. lv)
  H.assert_alive(10, "alive in level " .. lv)
end
H.screenshot("level4")

-- skipping level 4 ends the world
H.press("select", 3)
H.wait_until(D.state, H.STATE.WORLD_CLEAR, 400, "world clear after level 4")
H.screenshot("world_clear")
H.wait_until(D.state, H.STATE.TITLE, 600, "back to title")

H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_progression")
