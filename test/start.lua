-- Prints the program counter near the end of the run.
local cpu = manager.machine.devices[":maincpu"]
local done = false
wtss_watch = emu.add_machine_frame_notifier(function()
    if not done and manager.machine.time:as_double() > 22.5 then
        done = true
        print(string.format("harness: pc %04X", cpu.state["PC"].value))
    end
end)
