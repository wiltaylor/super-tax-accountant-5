local root = os.getenv("PROJECT_ROOT") or "."
local H = dofile(root .. "/tests/harness.lua")

local frames = tonumber(os.getenv("FRAMES") or "180")
H.wait(frames)
H.screenshot("boot_" .. frames)
emu.exit()
