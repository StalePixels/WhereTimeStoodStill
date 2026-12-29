-- scene.lua, and what the game writes to the sound chip: each two seconds, how many writes, how many
-- different values each register had, and the registers now.
local here = os.getenv("WTSS_MAP"):match("^(.*)/build/")
loadfile(here .. "/test/scene.lua")(...)
local io_space = manager.machine.devices[":maincpu"].spaces["io"]
local reg, regs, seen, writes, last = 0, {}, {}, 0, 0
for i = 0, 15 do regs[i] = 0; seen[i] = {} end
wtss_ay = io_space:install_write_tap(0, 0xFFFF, "ay", function(port, v)
    if port & 0xC002 == 0xC000 then reg = v
    elseif port & 0xC002 == 0x8000 and reg < 16 then regs[reg] = v; seen[reg][v] = true; writes = writes + 1 end
end)
wtss_ay_show = emu.add_machine_frame_notifier(function()
    local t = manager.machine.time:as_double()
    if t - last < 2 then return end
    last = t
    local a, b = {}, {}
    for i = 0, 13 do
        local n = 0
        for _ in pairs(seen[i]) do n = n + 1 end
        a[#a + 1] = n; b[#b + 1] = string.format("%02X", regs[i]); seen[i] = {}
    end
    print(string.format("wtss: sound %.0f writes %d values %s now %s", t, writes, table.concat(a, ","), table.concat(b, " ")))
    writes = 0
end)
