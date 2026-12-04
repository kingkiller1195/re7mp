-- re7mp_probe.lua (12.52, 4 Dec): a READ-ONLY probe for Resident Evil 7, separate from the co-op mod.
-- Put it in reframework\autorun next to (or without) re7mp.lua. It writes reframework\data\re7mp\probe.json.
-- It never changes the game: it only calls getters (get_*, is*, getLayer, getComponent) and reads type information.
-- Best run SOLO (no co-op), so the journal shows what the game itself does.
--
-- What it answers:
--   1. ENEMY SLEEP WATCH: every enemy (Em####) with its updating / drawn switches, place, distance from you and its animation
--      (bank / clip / frame). A journal line whenever one of those switches changes, an enemy appears or goes, or an enemy that is
--      updating stands on the same frame for 3 s. Why: the hand-over freeze was Jack asleep (UpdateSelf off) in the joiner's game.
--   2. OBJECT WATCH: the bathtub's puzzle piece and the tub (and any names you add to WATCH_NAMES): drawn / updating and every part
--      (component) with its on/off state; a journal line for every change. Drain the tub normally and the journal lists what the game
--      switches on, which is what the co-op copy must do.
--   3. METHOD LIST (button): the methods of Jack's order / think types whose names mention target, think, sleep, wake or spawn,
--      with their parameter types. Nothing is called.
--   4. (12.54) GAME-START CALLS: every app.GameManager.newGameRequest* call, setGamemode(mode) and SaveDataManager.newGameInit, with the chapter, the game flow and every
--      GameManager getter that mentions dlc / episode / extra / chapter / mode. Watch-only hooks: each one writes a line and always lets the call through unchanged.
--      Why: pressing Banned Footage opens a menu, but the mod cannot yet tell that call from the start of the episode you then pick.
-- The Mark button writes "MARK n" into the journal: press it right when you do something (open a door, start a scene).

local WATCH_NAMES = {
    "sm9092_ShadowPiece02_DetailSearchItem", -- the bathtub's puzzle piece
    "sm1705_DirtyBathTub01A_ExitWater",      -- the tub's own object (parent of the piece)
}
local METHOD_TYPES = {
    "app.EnemyOrder", "app.Em3000Order", "app.EnemyThinkBase", "app.Em3000Think", "app.AI.ThinkBase",
    "app.EnemyController", "app.Em3000", "app.EnemyManager", "app.EnemySpawnInfo",
}
local METHOD_WORDS = { "target", "think", "sleep", "wake", "spawn", "activ", "update" }

local SCAN_EVERY, READ_EVERY, STILL_S = 2.0, 0.5, 3.0
local JOURNAL_MAX, SAVE_EVERY = 2000, 10.0 -- (12.53) was 400: the first run lost its early marks
local OUT = "re7mp/probe.json"

local P = {
    on = true, enemies = {}, objects = {}, journal = {}, marks = 0, mark_list = {}, methods = nil, errors = 0, last_error = nil,
    scan_at = -100, read_at = -100, save_at = -100, started = os.clock(), roots = {},
}

local function t() return math.floor((os.clock() - P.started) * 10) / 10 end
local function note(text)
    P.journal[#P.journal + 1] = string.format("%8.1f  %s", t(), text)
    while #P.journal > JOURNAL_MAX do table.remove(P.journal, 1) end
end
local function get(o, m, ...)
    if o == nil then return nil end
    local args = { ... }
    local ok, r = pcall(function() return o:call(m, table.unpack(args)) end)
    if ok then return r end
    return nil
end
local function items(arr)
    if arr == nil then return {} end
    local ok, list = pcall(function() return arr:get_elements() end)
    if ok and type(list) == "table" then return list end
    local out = {}
    local okn, n = pcall(function() return arr:call("get_Count") end)
    if okn and type(n) == "number" then
        for i = 0, math.min(n, 300) - 1 do
            local oki, it = pcall(function() return arr:call("get_Item", i) end)
            if oki and it ~= nil then out[#out + 1] = it end
        end
    end
    return out
end
local function type_name(o)
    local ok, n = pcall(function() return o:get_type_definition():get_full_name() end)
    return ok and n or "?"
end
local function scene()
    local ok, s = pcall(function()
        return sdk.call_native_func(sdk.get_native_singleton("via.SceneManager"), sdk.find_type_definition("via.SceneManager"), "get_CurrentScene")
    end)
    return ok and s or nil
end
local function player_pos()
    local ok, v = pcall(function()
        local om = sdk.get_managed_singleton("app.ObjectManager")
        local p = om and om:get_field("PlayerObj")
        local pos = p and p:call("get_Transform"):call("get_Position")
        return pos and { x = pos.x, y = pos.y, z = pos.z }
    end)
    return ok and v or nil
end
local function pos_of(go)
    local ok, v = pcall(function()
        local pos = go:call("get_Transform"):call("get_Position")
        return { x = pos.x, y = pos.y, z = pos.z }
    end)
    return ok and v or nil
end
local function r1(x) return type(x) == "number" and math.floor(x * 10 + 0.5) / 10 or x end

-- 1. ENEMIES ----------------------------------------------------------------------------------------------------
local function scan_enemies()
    local s = scene()
    if not s then return end
    local found, seen = {}, 0
    local xf = get(s, "get_FirstTransform")
    while xf and seen < 6000 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        local name = go and get(go, "get_Name")
        if type(name) == "string" and name:match("^[Ee][Mm]%d%d%d%d$") then -- (12.53) exactly Em + 4 digits: not the zones and points (Em3000WanderZone, Em8000ActionStartPoint)
            local oka, addr = pcall(go.get_address, go)
            local key = name .. "@" .. tostring(oka and addr or seen)
            found[key] = { name = name, go = go }
        end
        xf = get(xf, "get_Next")
    end
    for key, r in pairs(found) do
        if not P.roots[key] then note("enemy appears: " .. r.name) end
    end
    for key, r in pairs(P.roots) do
        if not found[key] then
            note("enemy gone: " .. r.name)
            P.enemies[key] = nil
        end
    end
    P.roots = found
end

local function read_enemies()
    local me = player_pos()
    local now = t()
    for key, r in pairs(P.roots) do
        local go = r.go
        local e = P.enemies[key] or { name = r.name }
        local up, draw = get(go, "get_UpdateSelf"), get(go, "get_DrawSelf")
        local p = pos_of(go)
        local m = get(go, "getComponent(System.Type)", sdk.typeof("via.motion.Motion"))
        local layer = m and get(m, "getLayer", 0)
        local bank, clip, frame = layer and get(layer, "get_MotionBankID"), layer and get(layer, "get_MotionID"), layer and get(layer, "get_Frame")
        local dist = (me and p) and math.sqrt((me.x - p.x) ^ 2 + (me.z - p.z) ^ 2) or nil
        if e.update ~= nil and up ~= nil and up ~= e.update then -- (12.53) nil = unreadable (the scene is changing): not a change
            note(string.format("%s: updating %s -> %s (%.1f m from me, clip %s/%s frame %s)", r.name, tostring(e.update), tostring(up), dist or -1, tostring(bank), tostring(clip), tostring(r1(frame))))
        end
        if e.draw ~= nil and draw ~= nil and draw ~= e.draw then
            note(string.format("%s: drawn %s -> %s (%.1f m from me)", r.name, tostring(e.draw), tostring(draw), dist or -1))
        end
        if e.clip ~= nil and (bank ~= e.bank or clip ~= e.clip) then
            e.clips = (e.clips or 0) + 1
        end
        -- updating but the frame does not move for STILL_S: the 12.49 "frozen" picture, seen here without the mod
        if up == true and frame ~= nil and e.frame ~= nil and math.abs(frame - e.frame) < 0.001 then
            e.still_since = e.still_since or now
            if now - e.still_since >= STILL_S and not e.still_noted then
                e.still_noted = true
                note(string.format("%s: updating but its frame stands at %s (clip %s/%s) for %d s", r.name, tostring(r1(frame)), tostring(bank), tostring(clip), STILL_S))
            end
        else
            e.still_since, e.still_noted = nil, nil
        end
        e.update, e.draw, e.bank, e.clip, e.frame = up, draw, bank, clip, frame
        e.pos = p and { r1(p.x), r1(p.y), r1(p.z) } or nil
        e.dist_m = r1(dist)
        P.enemies[key] = e
    end
end

-- 2. NAMED OBJECTS ----------------------------------------------------------------------------------------------
local function read_objects()
    local s = scene()
    if not s then return end
    for _, want in ipairs(WATCH_NAMES) do
        local go = get(s, "findGameObject(System.String)", want)
        local o = P.objects[want] or { name = want }
        if go == nil then
            if o.found then note(want .. ": no longer in the scene") end
            o.found = false
        else
            if not o.found then note(want .. ": in the scene") end
            o.found = true
            local draw, up = get(go, "get_DrawSelf"), get(go, "get_UpdateSelf")
            if o.draw ~= nil and draw ~= o.draw then note(string.format("%s: drawn %s -> %s", want, tostring(o.draw), tostring(draw))) end
            if o.update ~= nil and up ~= o.update then note(string.format("%s: updating %s -> %s", want, tostring(o.update), tostring(up))) end
            o.draw, o.update = draw, up
            o.parts = o.parts or {}
            local now_parts = {}
            for i, c in ipairs(items(get(go, "get_Components"))) do
                local tn = type_name(c)
                local k = tn .. "#" .. i
                local en = get(c, "get_Enabled")
                if en == nil then en = "n/a" end -- (12.53) a part with no on/off switch (via.Transform): stored, so it is not "new" every half second
                now_parts[k] = en
                if o.parts[k] ~= nil and o.parts[k] ~= en then note(string.format("%s: part %s %s -> %s", want, tn, tostring(o.parts[k]), tostring(en))) end
                if o.parts[k] == nil and o.listed then note(string.format("%s: new part %s (on: %s)", want, tn, tostring(en))) end
            end
            o.parts = now_parts
            o.listed = true
            local pos = pos_of(go)
            o.pos = pos and { r1(pos.x), r1(pos.y), r1(pos.z) } or nil
        end
        P.objects[want] = o
    end
end

-- 3. METHOD LIST (type information only) -------------------------------------------------------------------------
local function list_methods()
    local out = {}
    for _, tn in ipairs(METHOD_TYPES) do
        local td = sdk.find_type_definition(tn)
        local entry = { found = td ~= nil, methods = {}, parents = {} }
        local seen_names = {}
        local depth = 0
        while td ~= nil and depth < 6 do
            depth = depth + 1
            local okn, full = pcall(function() return td:get_full_name() end)
            entry.parents[#entry.parents + 1] = okn and full or "?"
            local okm, ms = pcall(function() return td:get_methods() end)
            for _, m in ipairs(okm and ms or {}) do
                local okmn, mn = pcall(function() return m:get_name() end)
                if okmn and type(mn) == "string" and not seen_names[mn .. "/" .. tostring(full)] then
                    local low = mn:lower()
                    for _, w in ipairs(METHOD_WORDS) do
                        if low:find(w, 1, true) then
                            seen_names[mn .. "/" .. tostring(full)] = true
                            local params = {}
                            pcall(function()
                                for _, pt in ipairs(m:get_param_types() or {}) do params[#params + 1] = pt:get_full_name() end
                            end)
                            local okr, rt = pcall(function() return m:get_return_type():get_full_name() end)
                            entry.methods[#entry.methods + 1] = string.format("%s.%s(%s) -> %s", tostring(full), mn, table.concat(params, ", "), okr and rt or "?")
                            break
                        end
                    end
                end
            end
            local okp, parent = pcall(function() return td:get_parent_type() end)
            td = okp and parent or nil
        end
        out[tn] = entry
    end
    P.methods = out
    note("method list written (" .. #METHOD_TYPES .. " types)")
end

-- 4. GAME-START CALLS (watch-only hooks) -------------------------------------------------------------------------
P.starts = {}
local function game_state_text()
    local parts = {}
    pcall(function()
        local gm = sdk.get_managed_singleton("app.GameManager")
        if gm == nil then parts[#parts + 1] = "no GameManager" return end
        local okc, ch = pcall(function() return gm:get_field("_CurrentChapter") end)
        if okc and ch ~= nil then parts[#parts + 1] = "chapter=" .. tostring(ch) end
        local td = gm:get_type_definition()
        P.start_getters = P.start_getters or (function()
            local list = {}
            for _, m in ipairs(td:get_methods() or {}) do
                local okn, n = pcall(function() return m:get_name() end)
                local okp, np = pcall(function() return m:get_num_params() end)
                if okn and okp and np == 0 and type(n) == "string" and (n:find("^get_") or n:find("^is")) then
                    local low = n:lower()
                    for _, w in ipairs({ "dlc", "episode", "extra", "chapter", "mode" }) do
                        if low:find(w, 1, true) then list[#list + 1] = n break end
                    end
                end
                if #list >= 24 then break end
            end
            return list
        end)()
        for _, n in ipairs(P.start_getters) do
            local okv, v = pcall(function() return gm:call(n) end)
            if okv and (type(v) == "number" or type(v) == "boolean" or type(v) == "string") then parts[#parts + 1] = n .. "=" .. tostring(v) end
        end
    end)
    pcall(function()
        local fm = sdk.get_managed_singleton("app.GameFlowFsmManager")
        local f = fm and fm:call("get_CurrentMainGameFlow")
        if f ~= nil then parts[#parts + 1] = "flow=" .. tostring(f) end
    end)
    return table.concat(parts, ", ")
end
local function watch(type_name, method_name, arg_text)
    pcall(function()
        local td = sdk.find_type_definition(type_name)
        local m = td and td:get_method(method_name)
        if not m then return end
        sdk.hook(m, function(args)
            pcall(function()
                local extra = arg_text and arg_text(args) or ""
                local line = string.format("%s.%s(%s)  [%s]", type_name:gsub("^app%.", ""), method_name, extra, game_state_text())
                note("CALL " .. line)
                P.starts[#P.starts + 1] = string.format("%.1f s: %s", t(), line)
                while #P.starts > 60 do table.remove(P.starts, 1) end
            end)
            return nil -- watch only: the call goes on unchanged
        end, nil)
        P.watched = (P.watched or 0) + 1
    end)
end
pcall(function()
    local td = sdk.find_type_definition("app.GameManager")
    for _, m in ipairs(td and td:get_methods() or {}) do
        local okn, n = pcall(function() return m:get_name() end)
        if okn and type(n) == "string" and n:find("^newGameRequest") then watch("app.GameManager", n) end
    end
end)
watch("app.GameManager", "setGamemode", function(args) local ok, v = pcall(sdk.to_int64, args[3]) return ok and tostring(v and (v % 4294967296)) or "?" end)
watch("app.SaveDataManager", "newGameInit")

-- saving ---------------------------------------------------------------------------------------------------------
local function save()
    local enemies = {}
    for _, e in pairs(P.enemies) do
        enemies[#enemies + 1] = { name = e.name, updating = e.update, drawn = e.draw, clip = e.bank and (tostring(e.bank) .. "/" .. tostring(e.clip)) or nil,
            frame = r1(e.frame), pos = e.pos, dist_m = e.dist_m, clip_changes = e.clips or 0 }
    end
    table.sort(enemies, function(a, b) return (a.dist_m or 1e9) < (b.dist_m or 1e9) end)
    local objects = {}
    for name, o in pairs(P.objects) do
        objects[name] = { found = o.found, drawn = o.draw, updating = o.update, pos = o.pos, parts = o.parts }
    end
    local ok, err = pcall(json.dump_file, OUT, {
        about = "re7mp_probe.lua (read-only): enemies (updating / drawn / clip), watched objects and their parts, a journal of every change, and a method list. Send this file.",
        seconds = t(), marks = P.marks, mark_times = P.mark_list, errors = P.errors, last_error = P.last_error,
        journal = P.journal, enemies_now = enemies, objects_now = objects, methods = P.methods,
        game_start_calls = P.starts, game_start_hooks = P.watched or 0,
    })
    if not ok then P.errors, P.last_error = P.errors + 1, tostring(err) end
end

re.on_frame(function()
    if not P.on then return end
    local now = os.clock()
    local ok, err = pcall(function()
        if now - P.scan_at >= SCAN_EVERY then P.scan_at = now scan_enemies() end
        if now - P.read_at >= READ_EVERY then
            P.read_at = now
            read_enemies()
            read_objects()
        end
        if now - P.save_at >= SAVE_EVERY then P.save_at = now save() end
    end)
    if not ok then
        P.errors, P.last_error = P.errors + 1, tostring(err)
        if P.errors > 50 then P.on = false note("switched itself off after 50 errors: " .. tostring(err)) save() end
    end
end)

re.on_draw_ui(function()
    if not imgui.tree_node("re7mp probe (read-only)") then return end
    local ch, v = imgui.checkbox("Watching", P.on)
    if ch then P.on = v note(v and "watching switched on" or "watching switched off") end
    if imgui.button("Mark (press when you do something)") then
        P.marks = P.marks + 1
        note("MARK " .. P.marks)
        P.mark_list[#P.mark_list + 1] = string.format("MARK %d at %.1f s", P.marks, t()) -- (12.53) kept apart: never pushed out of the journal
        save()
    end
    imgui.same_line()
    if imgui.button("Write probe.json now") then save() end
    if imgui.button("List the order / think methods (type info only)") then pcall(list_methods) save() end
    local n = 0
    for _ in pairs(P.roots) do n = n + 1 end
    imgui.text(string.format("enemies in the scene: %d   journal lines: %d   errors: %d", n, #P.journal, P.errors))
    for i = math.max(1, #P.journal - 8), #P.journal do imgui.text(P.journal[i]) end
    imgui.tree_pop()
end)

note("probe started")
