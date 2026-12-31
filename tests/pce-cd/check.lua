-- MAME script for tests/pce-cd/run-tests.sh. After FRAMES frames (default
-- 300), print the 9 result bytes at $3F00 of RAM bank $F8 and stop MAME.
-- Set SNAPSHOT=1 to also save a screenshot.
local frames = 0
local limit = tonumber(os.getenv("FRAMES") or "300")
emu.register_frame_done(function()
  frames = frames + 1
  if frames ~= limit then return end
  -- Bank $F8 is at $1F0000 in the 21-bit physical address space.
  local mem = manager.machine.devices[":maincpu"].spaces["program"]
  local text = ""
  for i = 0, 7 do text = text .. string.char(mem:read_u8(0x1F3F00 + i)) end
  print(string.format("RESULT: %s %02x", text, mem:read_u8(0x1F3F08)))
  if os.getenv("SNAPSHOT") == "1" then manager.machine.video:snapshot() end
  manager.machine:exit()
end)
