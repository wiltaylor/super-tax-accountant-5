-- Live on-screen view of the debug RAM block while playing ("just debug").
-- Addresses must match src/debug.h.

while true do
  local st = memory.readbyte(0xF0)
  local w = memory.readbyte(0xF1)
  local l = memory.readbyte(0xF2)
  local px = memory.readbyte(0xF3)
  local py = memory.readbyte(0xF4)
  local lv = memory.readbyte(0xF5)
  local hb = memory.readbyte(0xF6)
  local er = memory.readbyte(0xF7)
  gui.text(8, 8, string.format("st:%d %d-%d xy:%d,%d lv:%d hb:%d e:%d",
    st, w, l, px, py, lv, hb, er))
  emu.frameadvance()
end
