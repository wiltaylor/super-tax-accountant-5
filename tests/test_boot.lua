local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")

H.wait(120) -- power-on + init

H.assert_eq(H.DBG.magic, H.MAGIC, "debug block initialized")
H.assert_eq(H.DBG.state, H.STATE.TITLE, "boots to title screen")
H.assert_eq(H.DBG.last_error, 0, "no in-game error on title")
H.assert_alive(10, "main loop alive on title")
-- famitone2 FT_SONG_SPEED lives at $014A; nonzero while a song plays
H.assert_true(H.rd(0x014A) ~= 0, "title music is playing")
H.screenshot("title")

H.press("start", 3)
H.wait_until(H.DBG.state, H.STATE.GAME, 300, "Start begins gameplay")
H.wait(30)
H.assert_eq(H.DBG.world, 1, "starts in world 1")
H.assert_eq(H.DBG.level, 1, "starts in level 1")
H.assert_alive(10, "main loop alive in game")
H.assert_true(H.rd(0x014A) ~= 0, "level music playing after Start")
H.screenshot("gameplay_start")

H.finish("test_boot")
