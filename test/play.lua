-- Prints the state of the game once in a second, by the names in the link map.
local addr = {}
for line in io.lines(os.getenv("WTSS_MAP")) do
    local name, a = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then addr[name] = tonumber(a, 16) end
end
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local function b(name, o) return addr[name] and mem:read_u8(addr[name] + (o or 0)) or -1 end
local function w(name, o) return b(name, o) + 256 * b(name, (o or 0) + 1) end
local last = -1
wtss_watch = emu.add_machine_frame_notifier(function()
    local t = math.floor(manager.machine.time:as_double())
    if t == last then return end
    last = t
    print(string.format("wtss: %d pc %04X sp %04X passes %d pictures %d map %d window %d,%d +%d,%d leader %d,%d,%d does %d menu %d", t,
        cpu.state["PC"].value, cpu.state["SP"].value, w("passes_made"), w("pictures_made"), b("vars8d", 0x1F),
        b("vars96", 3), b("vars96", 4), b("vars96", 1), b("vars96", 2), w("recs_mem", 14), w("recs_mem", 16), w("recs_mem", 18), b("recs_mem", 1), b("vars8d", 0x22)))
end)
