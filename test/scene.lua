-- play.lua, and changes to the state at set times, from WTSS_SCENE: "T what a b c; T what ..."
--   person N DX DY   puts number N of the 46 beside the leader, DX and DY units of 4 away
--   hour H           the clock
--   say TEXT WHO     a message
--   level N V        a byte of the levels: 3:0xD5C3 + N
--   does V           what the leader does
--   pointer X Y      the pointer of the menu
--   go COLS ROWS     the window and all who are near go there, in cells of 8 pixels
--   joy WAY V        the joystick at the left: Up, Down, Left, Right or Fire, 1 or 0
--   hz60             the screen at 60 Hz
--   won LOST         the last page. LOST: a bit for each of the four who is not there
--   gift N           a thing lies at a special place
local here = os.getenv("WTSS_MAP"):match("^(.*)/build/")
loadfile(here .. "/test/play.lua")(...)
local addr = {}
for line in io.lines(os.getenv("WTSS_MAP")) do
    local name, a = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then addr[name] = tonumber(a, 16) end
end
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local function b3(a) return a - 0xC000 end          -- bank 3 of the original stays in MMU0 and MMU1
local todo = {}
for t, what in (os.getenv("WTSS_SCENE") or ""):gmatch("([%d.]+) ([^;]+)") do
    local w = {}
    for v in what:gmatch("%S+") do table.insert(w, tonumber(v) or v) end
    table.insert(todo, { tonumber(t), w })
end
local recs, v8d = addr.recs_mem, addr.vars8d
local acts = {
    person = function(n, dx, dy)
        local p = b3(0xEB05 + 8 * n)
        mem:write_u8(p + 1, 0)
        mem:write_u8(p + 2, mem:read_u8(v8d + 0x1F))
        mem:write_u8(p + 3, (mem:read_u16(recs + 14) // 4 + dx) & 255)
        mem:write_u8(p + 4, (mem:read_u16(recs + 16) // 4 + dy) & 255)
        mem:write_u8(p + 5, 0)
        mem:write_u8(p + 6, 0)
    end,
    hour = function(h) mem:write_u8(addr.varsbf + 2, h * 2 - 1); mem:write_u8(addr.varsbf + 1, 0xF0) end,
    say = function(n, who)
        local p = mem:read_u8(v8d + 0x39)
        mem:write_u8(v8d + p, n); mem:write_u8(v8d + p + 1, who); mem:write_u8(v8d + 0x39, p + 2)
    end,
    level = function(n, v) mem:write_u8(b3(0xD5C3 + n), v) end,
    does = function(v) mem:write_u8(recs + 1, v) end,
    pointer = function(x, y) mem:write_u8(v8d + 0x23, x); mem:write_u8(v8d + 0x24, y) end,
    go = function(cols, rows)
        for p = recs, recs + 7 * 32, 32 do
            if mem:read_u8(p + 1) ~= 255 then
                mem:write_u16(p + 14, mem:read_u16(p + 14) - 2 * cols - 4 * rows & 0xFFFF)
                mem:write_u16(p + 16, mem:read_u16(p + 16) + 2 * cols - 4 * rows & 0xFFFF)
            end
        end
        local v = addr.vars96
        mem:write_u8(v + 3, mem:read_u8(v + 3) + cols & 255)
        mem:write_u8(v + 4, mem:read_u8(v + 4) + rows & 255)
    end,
    joy = function(way, v)
        for tag, name in pairs({ [":JOY1"] = "P1 ", [":JOY_LEFT"] = "Joystick (L) " }) do
            local port = manager.machine.ioport.ports[tag]
            local field = port and port.fields[name .. (way == "Fire" and (tag == ":JOY1" and "Button 1" or "B") or way)]
            if field then field:set_value(v) end
        end
    end,
    hz60 = function()
        local ports = manager.machine.devices[":maincpu"].spaces["io"]
        ports:write_u8(0x243B, 5)
        ports:write_u8(0x253B, ports:read_u8(0x253B) | 4)
    end,
    won = function(lost)
        mem:write_u8(v8d + 0x10, 0xFF); mem:write_u8(v8d + 0x22, 0x0A)
        mem:write_u8(b3(0xC89C), 9); mem:write_u8(b3(0xC89D), 4); mem:write_u8(b3(0xC899), 3); mem:write_u8(b3(0xC89A), 1)
        for i = 0, 3 do mem:write_u8(b3(0xE4BE + i), lost >> i & 1) end
    end,
    gift = function(n) mem:write_u8(b3(0xFB5E), n) end,
}
wtss_scene = emu.add_machine_frame_notifier(function()
    local t = manager.machine.time:as_double()
    for i = #todo, 1, -1 do
        if t >= todo[i][1] then
            local w = todo[i][2]
            acts[w[1]](w[2], w[3], w[4])
            print("wtss: scene " .. table.concat(w, " "))
            table.remove(todo, i)
        end
    end
end)
