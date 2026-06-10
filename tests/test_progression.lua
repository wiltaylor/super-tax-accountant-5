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

-- Select = debug level skip; walk the whole game via skips
for world = 1, 5 do
  for lv = 1, 4 do
    H.wait(30)
    local w = memory.readbyte(D.world)
    local l = memory.readbyte(D.level)
    H.assert_true(w == world and l == lv,
      string.format("at world %d-%d", world, lv),
      string.format("got %d-%d", w, l))
    H.assert_alive(8, string.format("alive in %d-%d", world, lv))
    H.press("select", 3)
    H.wait_until(D.state, H.STATE.LEVEL_DONE, 300,
      string.format("%d-%d done", world, lv))
    if lv == 4 then
      H.wait_until(D.state, H.STATE.WORLD_CLEAR, 600,
        "world " .. world .. " clear")
      if world == 5 then break end
      H.wait_until(D.state, H.STATE.GAME, 600, "next world begins")
    else
      H.wait_until(D.state, H.STATE.GAME, 600, "next level begins")
    end
  end
end

-- world 5 clear leads to the ending
H.wait_until(D.state, H.STATE.ENDING, 600, "ending reached")
H.wait(60)
H.screenshot("ending")
H.assert_alive(10, "alive on the ending screen")
H.wait_until(D.state, H.STATE.TITLE, 1200, "back to title after the ending")

H.assert_eq(D.last_error, 0, "no in-game error")
H.finish("test_progression")
