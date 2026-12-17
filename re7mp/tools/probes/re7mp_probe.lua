-- re7mp_probe.lua (12.52, 4 Dec; 12.56: the car, story flags, gimmick machines, hitches; 12.57: VR and IK; 12.62: Jack's eyes, the item box, objects near me, the probes moved out of re7mp.lua; 12.63: interaction trace, enemy targets, events, crash tail, 12000-line journal; 12.64: enemy motion banks, Mia leads the way, the eye probe on the boathouse Jack only; 12.65: item box contents, model collection and the car types moved in, the Nightmare Molded; 12.66: the movies and their skip call; 12.67: the choice menus): a READ-ONLY probe for Resident Evil 7, separate from the co-op mod.
-- Put it in reframework\autorun next to (or without) re7mp.lua. It writes reframework\data\re7mp\probe.json.
-- Except for the research tools at its end (12.157) it never changes the game: it only calls getters (get_*, is*, getLayer, getComponent) and reads type information.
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
--   5. (12.56) THE GARAGE CAR (app.CarInGarage, Chapter 3): its fight machine (the "Fsm" field: WaitPlayerGetInto, PlayerDriving, EnemyHijack ...) and its animation machine
--      ("MotionFsm": Loop, HitEnemy, HitSteelFrame ...), a journal line at every change with how long the last state lasted; every plain field (bools and whole numbers:
--      a line when one changes; decimals: lowest / highest / now); its speed and turning per fight state; a 30-a-second track of where it drove; and from that track how far
--      a copy that only gets N positions a second (8, 12, 15, 20) would cut corners. Why: the rider's car felt laggy; this says what send rate the real car needs.
--      When the car is found, the state machines within 40 m of it (the garage's director, the shelf and the beam) are watched too (see 7).
--   6. (12.56) STORY FLAGS: every variable in the game's flag hub (via.userdata.GlobalUserData.get_VariablesHub, the hub the mod reads for the garage), read in slices,
--      a journal line for each one that changes ("flag c03_1_BreakShelfInGarage: false -> true"); a load that changes 30 or more at once is one summary line. The file lists
--      every flag that changed while you played, how often and when: the story gimmicks the co-op has to share or must not touch. Also the game flow number when it changes.
--   7. (12.56) GIMMICK STATE MACHINES: the button "Watch the state machines within 30 m of me" looks at the objects around you, keeps those with a readable state machine
--      (via.fsm.Fsm, via.motion.MotionFsm and the like) and writes a line whenever one changes state. Stand by a gimmick, press it, then use the gimmick.
--   8. (12.56) FRAME HITCHES: any frame that took over 100 ms (a line each, up to 200, with the car's state when it is there), counted by length.
--   9. (12.57) VR AND IK (button): for the "second vrik for the other player" idea. REFramework's VR (src/mods/vr/games/RE8VR.cpp, read 4 Dec) drives the GAME's own IK: the body with a
--      via.motion.IkLeg component it adds to the player (CenterOffset = headset minus the head's T-pose spot), the hands with the solvers in app.PlayerHandTouch.HandIK (right, left; each
--      has a Target transform, Transition, HashJoint0..3 and calc()). The button writes: which IK types the game has (fields and methods, type information only), the player's own
--      components and HandIK solvers (their type, joint hashes, target), whether the VR mod is running (vrmod), and the head / arm / hand joints read twice 2 s apart (wave your
--      controllers in VR between the two: joints that change = the VR pose can be read and streamed). Works without a headset too (then only the types and the solvers say anything).
--  10. (12.62) JACK'S EYES (the boathouse fight; moved here from re7mp.lua, where it was the 12.11 eye probe): while a boathouse Jack (Em8100, or Em8000) is in the scene, once a
--      second: the numbers of every component of his whose type says Damage / Status / Part / Eye / Weak / Health (and the HealthInfo inside them), and of every object under him
--      (4 levels deep) whose name says eye / weak / part / core, with whether each is drawn and updating. The first reading is kept; every change is a journal line ("jack eyes:
--      Em8100 ... R_Eye01 drawn true -> false"). Why: the fight ends by his eyes, not by his main health, and the co-op has to know what an eye is to share it.
--  11. (12.62) THE ITEM BOX (button "Item box: look"): the item boxes in the scene (objects whose name says ItemBox), their components, and the game's item-box types (fields and
--      methods, type information only); from then on, every 0.25 s, whether the game's menus are open (the item box, the inventory, the pause menu and the rest of
--      MenuManager's isOpen... answers): a line when one opens or closes, with how many items the inventory and every box-like list of it hold at that moment, so a box use
--      shows as the counts moving. Why: to share or protect the item box between the two players.
--  12. (12.62) OBJECTS NEAR ME (button; replaces re7mp.lua's crate, prop, crow and actor probes, moved here): every object within 10 m with its components; for 3 minutes, a line
--      when one of them moves more than 0.15 m, is switched on or off (drawn / updating) or is gone. Break a crate, push a chair, watch a crow or a scripted object.
--      (The old prop probe's WRITE test is not here: this file only reads.)
--  17. (12.64) ENEMY MOTION BANKS, DEEP (always, every 2 s, enemies within 40 m): each enemy's .motbank, every bank it holds (static, active, dynamic) with id and .motlist path, and
--      what its first 4 layers play; a journal line when a bank is loaded or gone and when a new clip plays; a catalog per enemy family; app.MotionManager listed once with its values.
--  18. (12.64) MIA LEADS THE WAY (always, during Mia_WalkStart .. Mia_WalkEnd): how far I am from Mia when she sets off and stops (Mia_WalkCancelable), her state machines' states,
--      and her own app.* types listed, to find what makes her walk on.
--  (12.64) Jack's eyes reads Em8100 only (the boathouse Jack): Em8000 is the Jack of the main house (the owner: "going off in the main hallway after the ox statue door").
--  22. (12.67) CHOICES (during cutscenes): objects named like a choice / select / question / answer GUI, their app types listed, their fields watched (the cursor) and watch-only
--      hooks on their decide / select / choice / cursor / index / answer methods: answer once, and the call that chose it is in the journal.
--  21. (12.66) MOVIES (always): the full-screen movies (MenuManager.get_IsPlayInGameFullScreenMovie), the movie objects in the scene with their plain answers at the start and the end,
--      and watch-only hooks on every skip-like method of the menu, game and event managers and of the game's movie types: skip one movie, and the call is in the journal.
--  19. (12.65) ITEM BOX CONTENTS (always): what the box holds when it opens and closes (app.ItemBoxData in the player's Inventory), and what changed.
--  20. (12.65) MODEL COLLECTION (moved from re7mp.lua; F11, the button, or every 20 s): every character model in the scene into re7mp/models.json (the co-op script reads it).
--  (12.65) the garage car's four types are listed in full (moved from re7mp.lua's car probe). Enemies named Em4000_<hex> (the Nightmare Molded) are watched too.
--  13. (12.63) INTERACTION TRACE (button, 60 s): for the interaction lock of 12.62 (which of the game's checks does it ask before it shows a prompt?). Watch-only hooks on every
--      true/false method with at most one parameter of app.InteractObjectBase and the interaction types, and on successInteract: how often each is asked and what it answered, and
--      at each interaction the checks asked in the half second before it. Stand by a door / item / drawer, press it, use the thing. The hooks only look (they return what the game said).
--  14. (12.63) ENEMY TARGETS (always): who each enemy is after (EnemyThinkBase.get_Target and get_lastReasonForChangeTarget), a line when it changes. For the hand-over and a woken Jack.
--  15. (12.63) CUTSCENES AND EVENTS (always): every event controller the game runs (GameManager._GameEventMan.RunningEventControllers), a line when one starts and when it ends with
--      how long it ran, and MenuManager.isPlayingEvent. For the story hold (an event over 130 s no longer holds the other player's story) and the opening black screen.
--  16. (12.63) CRASH TAIL (always): re7mp/probe_tail.json, the last 80 journal lines, the enemies and the running events, rewritten every second when something new happened, so a
--      crash (the ladder scene) still leaves its last moments behind. The journal now keeps 12000 lines (was 2000).
-- The Mark button writes "MARK n" into the journal: press it right when you do something (open a door, start a scene).

local WATCH_NAMES = {
    "sm9092_ShadowPiece02_DetailSearchItem", -- the bathtub's puzzle piece
    "sm1705_DirtyBathTub01A_ExitWater",      -- the tub's own object (parent of the piece)
    -- (12.56) the garage fight (claude/re7-garage-car-analysis.md): the car, and the shelf and beam that the fight's flags drive
    "sm9104_EthanCar_Garage",
    "sm9352_BrokenSteelframe01B_Before",
    "sm9351_BrokenSteelframe01A_After",
    "sm9322_Steelframe01A_GarageGimmick",
}
local METHOD_TYPES = {
    "app.EnemyOrder", "app.Em3000Order", "app.EnemyThinkBase", "app.Em3000Think", "app.AI.ThinkBase",
    "app.EnemyController", "app.Em3000", "app.EnemyManager", "app.EnemySpawnInfo",
}
local METHOD_WORDS = { "target", "think", "sleep", "wake", "spawn", "activ", "update" }

local SCAN_EVERY, READ_EVERY, STILL_S = 2.0, 0.5, 3.0
local JOURNAL_MAX, SAVE_EVERY = 60000, 30.0 -- (12.130: 10 -> 30 s: a 1.6 MB file on a hard drive every 10 s was one of the FPS dips) -- (12.75, 9 Dec, the owner: "We must have the line limit from 12000 to something higher": 60000, trimmed 5000 at a time) -- (12.63, the owner: "make the log longer than 2000 line max for safety"; 12.53 was 400 -> 2000) trimmed 1000 at a time when full
local OUT = "re7mp/probe.json"

local P = {
    on = true, enemies = {}, objects = {}, journal = {}, marks = 0, mark_list = {}, methods = nil, errors = 0, last_error = nil,
    scan_at = -100, read_at = -100, save_at = -100, started = os.clock(), roots = {},
}

local function t() return math.floor((os.clock() - P.started) * 10) / 10 end
local function note(text)
    P.journal[#P.journal + 1] = string.format("%8.1f  %s", t(), text)
    if #P.journal > JOURNAL_MAX then -- (12.63) drop the oldest 5000 at once: removing one line at a time from a 12000-line list costs every note
        local keep = {}
        for i = 5001, #P.journal do keep[#keep + 1] = P.journal[i] end
        P.journal = keep
        P.trimmed = (P.trimmed or 0) + 5000
    end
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
local function r2(x) return type(x) == "number" and math.floor(x * 100 + 0.5) / 100 or x end
local function text(v) -- a managed string as Lua text (nil if it is none)
    if type(v) == "string" then return v end
    if v == nil or type(v) == "number" or type(v) == "boolean" then return nil end
    local ok, s = pcall(function() return v:call("ToString()") end)
    return ok and type(s) == "string" and s or nil
end
-- (12.56) the current state's name of a state machine (via.fsm.Fsm, via.motion.MotionFsm): the same call the mod's car sync uses. nil if it has none.
local function fsm_state(f)
    if f == nil then return nil end
    local ok, v = pcall(function() return f:call("getCurrentState(System.UInt32)", 0) end)
    if not ok or v == nil then return nil end
    local s = text(v)
    s = s and (s:gsub("[^%w_]", "")) or nil
    if s == nil or s == "" or not s:find("%a") then return nil end
    return s
end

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
        if type(name) == "string" and (name:match("^[Ee][Mm]%d%d%d%d$") or name:match("^[Ee][Mm]%d%d%d%d_%x+$")) then -- (12.65) also Em4000_b11b4b71c490: the Nightmare Molded (the 6 Dec probe saw none of them) -- (12.53) exactly Em + 4 digits: not the zones and points (Em3000WanderZone, Em8000ActionStartPoint)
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
        e.go = r.go -- (12.62: the eye probe reads the boss through it)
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
            -- (12.56) its animation machine's state, if it has one (the beam's BeforePL / AfterPL / AfterEM)
            local mf = get(go, "getComponent(System.Type)", sdk.typeof("via.motion.MotionFsm"))
            local ms = mf and fsm_state(mf)
            if ms ~= nil and o.motion ~= nil and ms ~= o.motion then note(string.format("%s: animation state %s -> %s", want, o.motion, ms)) end
            if ms ~= nil then o.motion = ms end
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


-- 7. GIMMICK STATE MACHINES (12.56) ------------------------------------------------------------------------------
local GW = { list = {}, MAX = 80, EVERY = 0.25, LINES_MAX = 30, read_at = -100, scans = 0,
    -- (12.75, 9 Dec, the owner: "The probe needs to have a tick to automatically watch state machines ... the state machines are key to seeing more about the game and AI") AUTO: while the
    -- tick is on, the objects within AUTO_R m are looked at again every AUTO_EVERY s (enemies too: their AI's machines), a machine further than DROP_M is let go, up to AUTO_MAX machines are
    -- watched and AUTO_LINES changes of each are written. Examine items (objects named ...DetailSearchItem) appearing and going near me are written too (the hatch key, the dog head).
    auto = false, AUTO_R = 30, AUTO_EVERY = 3, AUTO_MAX = 400, AUTO_LINES = 300, DROP_M = 60, auto_at = -100, ds = {}, ds_n = 0 }
local function gimmick_scan(center, radius, why)
    local s = scene()
    if not s or not center then return 0 end
    local have = {}
    for _, g in ipairs(GW.list) do have[g.key] = true end
    local added, seen, near = 0, 0, 0
    local xf = get(s, "get_FirstTransform")
    while xf and seen < 30000 and #GW.list < (GW.auto and GW.AUTO_MAX or GW.MAX) do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        local p = go and pos_of(go)
        if p and math.abs(p.x - center.x) <= radius and math.abs(p.z - center.z) <= radius and math.abs(p.y - center.y) <= radius then
            near = near + 1
            local name = get(go, "get_Name")
            if type(name) == "string" and name:find("DetailSearchItem", 1, true) and GW.auto then
                GW.ds_seen = GW.ds_seen or {}
                local dk = string.format("%s@%d,%d", name, math.floor(p.x), math.floor(p.z))
                GW.ds_seen[dk] = true
                if not GW.ds[dk] then GW.ds[dk] = true GW.ds_n = GW.ds_n + 1 note(string.format("examine item here: %s at %.1f, %.1f, %.1f", name, p.x, p.y, p.z)) end
            end
            if type(name) == "string" and (GW.auto or not name:match("^[Ee][Mm]%d%d%d%d")) then -- (enemies have their own watch; 12.75: with the auto tick their machines are watched too)
                for _, c in ipairs(items(get(go, "get_Components"))) do
                    local tn = type_name(c)
                    if tn:find("Fsm", 1, true) and #GW.list < (GW.auto and GW.AUTO_MAX or GW.MAX) then
                        local key = name .. "/" .. tn
                        local st = fsm_state(c)
                        if not have[key] and st ~= nil then -- only machines whose state can be read
                            have[key] = true
                            GW.list[#GW.list + 1] = { key = key, name = name, tn = tn, c = c, go = go, state = st, first = st, changes = 0 }
                            added = added + 1
                        end
                    end
                end
            end
        end
        xf = get(xf, "get_Next")
    end
    GW.scans = GW.scans + 1
    if not (GW.auto and added == 0) then note(string.format("state machines near %s: %d added (%d objects within %d m, %d looked at; %d watched now)", why, added, near, radius, seen, #GW.list)) end
    return added
end
local function gimmick_tick(now)
    if GW.auto and now - GW.auto_at >= GW.AUTO_EVERY then
        GW.auto_at = now
        local me = player_pos()
        if me then
            for i = #GW.list, 1, -1 do -- let go of machines far away
                local g = GW.list[i]
                local gp = pos_of(g.go)
                if gp and ((gp.x - me.x) ^ 2 + (gp.z - me.z) ^ 2) > GW.DROP_M * GW.DROP_M then table.remove(GW.list, i) end
            end
            local before = {}
            for k in pairs(GW.ds) do before[k] = true end
            GW.ds_seen = {}
            pcall(gimmick_scan, me, GW.AUTO_R, "me (auto)")
            for k in pairs(before) do -- an examine item seen last time and not now, though I am still near its place: taken (or hidden)
                if not GW.ds_seen[k] then
                    local x, z = k:match("@(%-?%d+),(%-?%d+)$")
                    x, z = tonumber(x), tonumber(z)
                    if x and z and (x - me.x) ^ 2 + (z - me.z) ^ 2 < (GW.AUTO_R - 5) ^ 2 then GW.ds[k] = nil note("examine item gone: " .. k) end
                end
            end
        end
    end
    if #GW.list == 0 or now - GW.read_at < GW.EVERY then return end
    GW.read_at = now
    for i = #GW.list, 1, -1 do
        local g = GW.list[i]
        local st = fsm_state(g.c)
        if st == nil and get(g.go, "get_Name") == nil then
            note("gimmick " .. g.name .. ": gone from the scene")
            table.remove(GW.list, i)
        elseif st ~= nil and st ~= g.state then
            g.changes = g.changes + 1
            if g.changes <= (GW.auto and GW.AUTO_LINES or GW.LINES_MAX) then note(string.format("gimmick %s (%s): %s -> %s", g.name, g.tn:gsub("^via%.", ""), tostring(g.state), st)) end
            g.state = st
        end
    end
end

-- 5. THE GARAGE CAR (12.56) ----------------------------------------------------------------------------------------
local CAR = { TYPE = "app.CarInGarage", LOOK_EVERY = 2, STATE_EVERY = 0.1, FIELD_EVERY = 0.25, TRACK_EVERY = 1 / 30, TRACK_MAX = 4000, FIELD_LINES_MAX = 20, NEAR_M = 40,
    look_at = -100, state_at = -100, field_at = -100, track_at = -100, comp = nil, found = 0, track = {}, per_state = {}, fields = nil, last = {}, field_lines = {},
    floats = {}, prev = nil, state = nil, motion = nil, state_since = nil, motion_since = nil, max_speed = 0, max_turn = 0, jumps = 0, states_seen = {} }
-- the car's plain fields (value types, not static), its own type and up to 3 parents (not via.Behavior and below)
local function car_fields(comp)
    local list = {}
    local okt, td = pcall(function() return comp:get_type_definition() end)
    td = okt and td or nil
    local depth = 0
    while td ~= nil and depth < 4 and #list < 200 do
        depth = depth + 1
        local okn, full = pcall(function() return td:get_full_name() end)
        if okn and (full == "via.Behavior" or full == "via.Component" or full == "System.Object") then break end
        local okf, fs = pcall(function() return td:get_fields() end)
        for _, f in ipairs(okf and fs or {}) do
            local ok1, st = pcall(function() return f:is_static() end)
            local ok2, fn = pcall(function() return f:get_name() end)
            local ok3, ft = pcall(function() return f:get_type():get_full_name() end)
            local ok4, vt = pcall(function() return f:get_type():is_value_type() end)
            if ok2 and ok3 and ok4 and vt and not (ok1 and st) and #list < 200 then list[#list + 1] = { name = fn, type = ft, owner = full } end
        end
        local okp, parent = pcall(function() return td:get_parent_type() end)
        td = okp and parent or nil
    end
    return list
end
local function car_find()
    local s = scene()
    if not s then return end
    local ok, arr = pcall(function() return s:call("findComponents(System.Type)", sdk.typeof(CAR.TYPE)) end)
    if not ok or arr == nil then return end
    local comp = items(arr)[1]
    if comp == nil then return end
    local go = get(comp, "get_GameObject")
    local xf = go and get(go, "get_Transform")
    if not xf then return end
    CAR.comp, CAR.go, CAR.xf = comp, go, xf
    local okf, f = pcall(function() return comp:get_field("Fsm") end)
    local okm, m = pcall(function() return comp:get_field("MotionFsm") end)
    CAR.fsm, CAR.mfsm = okf and f or nil, okm and m or nil
    if CAR.fields == nil then
        local okl, l = pcall(car_fields, comp)
        CAR.fields = okl and l or {}
    end
    CAR.found, CAR.prev, CAR.last = CAR.found + 1, nil, {}
    note(string.format("car found: %s (fight machine %s, animation machine %s, %d plain fields)", tostring(text(get(go, "get_Name"))), CAR.fsm and "yes" or "NO",
        CAR.mfsm and "yes" or "NO", #CAR.fields))
    local p = pos_of(go)
    if p then pcall(gimmick_scan, p, CAR.NEAR_M, "the car") end
end
local function yaw_of(q) return math.deg(math.atan(2 * (q.x * q.z + q.w * q.y), 1 - 2 * (q.x * q.x + q.y * q.y))) end
local function car_fields_read()
    for _, f in ipairs(CAR.fields or {}) do
        local ok, v = pcall(function() return CAR.comp:get_field(f.name) end)
        if ok and (type(v) == "boolean" or (type(v) == "number" and f.type ~= "System.Single" and f.type ~= "System.Double")) then
            local old = CAR.last[f.name]
            if old ~= nil and old ~= v then
                local n = (CAR.field_lines[f.name] or 0) + 1
                CAR.field_lines[f.name] = n
                if n <= CAR.FIELD_LINES_MAX then note(string.format("car field %s: %s -> %s (fight state %s)", f.name, tostring(old), tostring(v), tostring(CAR.state))) end
            end
            CAR.last[f.name] = v
        elseif ok and type(v) == "number" then
            local r = CAR.floats[f.name] or { min = v, max = v }
            if v < r.min then r.min = v end
            if v > r.max then r.max = v end
            r.now = v
            CAR.floats[f.name] = r
        end
    end
end
local function car_tick(now)
    if not CAR.comp then
        if now - CAR.look_at >= CAR.LOOK_EVERY then CAR.look_at = now pcall(car_find) end
        return
    end
    local okp, p = pcall(function() return CAR.xf:call("get_Position") end)
    local okq, q = pcall(function() return CAR.xf:call("get_Rotation") end)
    if not (okp and okq and p and q and type(p.x) == "number" and type(q.w) == "number") then
        note("car gone from the scene")
        CAR.comp, CAR.prev = nil, nil
        return
    end
    local tt = t()
    if now - CAR.state_at >= CAR.STATE_EVERY then
        CAR.state_at = now
        local st, mo = fsm_state(CAR.fsm), fsm_state(CAR.mfsm)
        if st and st ~= CAR.state then
            note(string.format("car fight state: %s -> %s%s", tostring(CAR.state), st, CAR.state_since and string.format(" (after %.1f s)", tt - CAR.state_since) or ""))
            CAR.state, CAR.state_since = st, tt
            CAR.states_seen[#CAR.states_seen + 1] = string.format("%.1f s %s", tt, st)
        end
        if mo and mo ~= CAR.motion then
            note(string.format("car animation state: %s -> %s%s", tostring(CAR.motion), mo, CAR.motion_since and string.format(" (after %.1f s)", tt - CAR.motion_since) or ""))
            CAR.motion, CAR.motion_since = mo, tt
        end
    end
    local yaw = yaw_of(q)
    local pr = CAR.prev
    if pr then
        local dt = now - pr.at
        if dt > 0.0005 then
            local d = math.sqrt((p.x - pr.x) ^ 2 + (p.z - pr.z) ^ 2)
            if d > 15 then
                CAR.jumps = CAR.jumps + 1
                note(string.format("car moved %.1f m in one frame (placed by the game, not driven; fight state %s)", d, tostring(CAR.state)))
            else
                local sp = d / dt
                local tr = math.abs((yaw - pr.yaw + 540) % 360 - 180) / dt
                local k = CAR.state or "?"
                local ps = CAR.per_state[k] or { seconds = 0, meters = 0, max_speed = 0, max_turn = 0 }
                ps.seconds, ps.meters = ps.seconds + dt, ps.meters + d
                if sp > ps.max_speed then ps.max_speed = sp end
                if dt < 0.1 and tr > ps.max_turn then ps.max_turn = tr end -- (a hitch frame would make any turn look slow)
                CAR.per_state[k] = ps
                if sp > CAR.max_speed then CAR.max_speed = sp end
                if dt < 0.1 and tr > CAR.max_turn then CAR.max_turn = tr end
                if sp > 0.2 and now - CAR.track_at >= CAR.TRACK_EVERY and #CAR.track < CAR.TRACK_MAX then
                    local exact = math.floor((now - P.started) * 1000) / 1000 -- (exact time: t() is rounded to 0.1 s, which made every rate look the same in the test)
                    local prev_pt = CAR.track[#CAR.track]
                    if prev_pt == nil or exact - prev_pt[1] > 0.15 then CAR.seg = (CAR.seg or 0) + 1 end -- a stop or a hitch starts a new piece of track
                    CAR.track_at = now
                    CAR.track[#CAR.track + 1] = { exact, r2(p.x), r2(p.z), r1(yaw), r1(sp), CAR.seg }
                    if #CAR.track == CAR.TRACK_MAX then note("car track full (" .. CAR.TRACK_MAX .. " points): later driving is counted, not drawn") end
                end
            end
        end
    end
    CAR.prev = { at = now, x = p.x, z = p.z, yaw = yaw }
    if now - CAR.field_at >= CAR.FIELD_EVERY then CAR.field_at = now pcall(car_fields_read) end
end
-- How far a copy fed N positions a second, drawn on the straight line between them (what the mod's follower does), is off the real path: worst and average, metres.
local function car_interp_report()
    local tr = CAR.track
    if #tr < 30 then return nil end
    local out = {}
    for _, hz in ipairs({ 8, 12, 15, 20 }) do
        local step = 1 / hz
        local smp, nxt = {}, tr[1][1]
        local seg = nil
        for _, s in ipairs(tr) do
            if s[1] >= nxt - 1e-6 or s[6] ~= seg then smp[#smp + 1] = s nxt = s[1] + step seg = s[6] end -- (each piece of track is sampled on its own)
        end
        local worst, sum, n, j = 0, 0, 0, 1
        for _, s in ipairs(tr) do
            while j < #smp - 1 and smp[j + 1][1] < s[1] do j = j + 1 end
            local a, b = smp[j], smp[j + 1]
            if a and b and a[6] == b[6] and s[6] == a[6] and b[1] > a[1] and s[1] >= a[1] and s[1] <= b[1] then -- (never across a stop or a hitch: that is not the send rate's fault)
                local k = (s[1] - a[1]) / (b[1] - a[1])
                local e = math.sqrt((a[2] + (b[2] - a[2]) * k - s[2]) ^ 2 + (a[3] + (b[3] - a[3]) * k - s[3]) ^ 2)
                if e > worst then worst = e end
                sum, n = sum + e, n + 1
            end
        end
        out[#out + 1] = { positions_per_second = hz, worst_m = r2(worst), average_m = r2(n > 0 and sum / n or 0), points = n }
    end
    return out
end

-- 6. STORY FLAGS (12.56) -----------------------------------------------------------------------------------------
-- (12.58, 4 Dec 17:17, the owner's screenshot: "flag PlayerDisplacement: 1143544938 -> 1143544953 [TelemetryCountableStats]" every 0.1 s filled the whole 2000-line journal) the game's
-- telemetry counters (how far you walked, shots, time) are not story: sets whose name says Telemetry or Stats are not read at all, and any other variable that changes more than
-- NOISY_N times in NOISY_S seconds gets one line saying it is muted, then is only counted (story_flags.muted in the file).
local FL = { on = true, SKIP_SETS = { "Telemetry", "Stats" }, NOISY_N = 5, NOISY_S = 60, muted = {}, n_muted = 0, skipped_sets = {}, SLICE_SETS = 20, SLICE_READ = 250, MAX_VARS = 12000, RECHECK_EVERY = 30, BURST = 30, CHANGED_MAX = 600,
    hub = nil, set_n = nil, set_i = 0, sets = 0, vars = {}, by_name = {}, read_i = 1, pass = 0, pass_changes = {}, changed = {}, n_changed = 0, bursts = {},
    status = "not started", tries = 0, retry_at = -100, recheck_at = -100, flow = nil, flow_at = -100, flows = {} }
local function flag_value(rec)
    local ok, v = pcall(function() return rec.v:call(rec.how) end)
    if ok and v ~= nil then return v end
    if not rec.tried_other then -- (a set not named ...Flag can still hold bools, and the other way round)
        rec.tried_other = true
        rec.how = rec.how == "get_Bool" and "get_S32" or "get_Bool"
    end
    return nil
end
local function flags_reset(why)
    FL.vars, FL.by_name, FL.set_i, FL.sets, FL.read_i, FL.pass_changes = {}, {}, 0, 0, 1, {}
    note("story flags: listed again (" .. why .. ")")
end
local function flags_tick(now)
    if now - FL.flow_at >= 0.5 then -- the game flow number (19 = a menu at Banned Footage, see 12.55)
        FL.flow_at = now
        local fm = sdk.get_managed_singleton("app.GameFlowFsmManager")
        local f = fm and get(fm, "get_CurrentMainGameFlow")
        if type(f) == "number" and f ~= FL.flow then
            note(string.format("game flow: %s -> %s", tostring(FL.flow), tostring(f)))
            FL.flow = f
            FL.flows[#FL.flows + 1] = string.format("%.1f s flow %s", t(), tostring(f))
            while #FL.flows > 60 do table.remove(FL.flows, 1) end
        end
    end
    if not FL.on then return end
    if not FL.hub then
        if now < FL.retry_at or FL.tries >= 3 then return end
        local td = sdk.find_type_definition("via.userdata.GlobalUserData")
        local m = td and td:get_method("get_VariablesHub")
        local ok, hub = pcall(function() return m:call(nil) end)
        local c = ok and hub and get(hub, "getUserVariablesCount")
        if type(c) ~= "number" then
            FL.tries, FL.retry_at, FL.status = FL.tries + 1, now + 5, "the flag hub cannot be read yet"
            if FL.tries >= 3 then note("story flags: the hub cannot be read, given up") end
            return
        end
        FL.hub, FL.set_n, FL.set_i = hub, c, 0
        FL.status = "listing " .. c .. " variable sets"
        return
    end
    if FL.set_i < FL.set_n then -- listing: 20 sets a frame
        for _ = 1, FL.SLICE_SETS do
            if FL.set_i >= FL.set_n or #FL.vars >= FL.MAX_VARS then FL.set_i = FL.set_n break end
            local i = FL.set_i
            FL.set_i = i + 1
            local set = get(FL.hub, "getUserVariables", i)
            local sn = set and text(get(set, "get_Name")) or ("set " .. i)
            local skip = false
            for _, w in ipairs(FL.SKIP_SETS) do if sn:find(w, 1, true) then skip = true end end
            if skip then FL.skipped_sets[#FL.skipped_sets + 1] = sn set = nil end
            local c = set and get(set, "getVariableCount")
            if type(c) == "number" then
                FL.sets = FL.sets + 1
                for j = 0, c - 1 do
                    if #FL.vars >= FL.MAX_VARS then break end
                    local v = get(set, "getVariable", j)
                    local vn = v and text(get(v, "get_Name"))
                    if vn and vn ~= "" and not FL.by_name[vn] then
                        local rec = { v = v, name = vn, set = sn, how = sn:find("Flag", 1, true) and "get_Bool" or "get_S32" }
                        FL.vars[#FL.vars + 1], FL.by_name[vn] = rec, rec
                    end
                end
            end
        end
        if FL.set_i >= FL.set_n then
            FL.status = string.format("watching %d variables in %d sets", #FL.vars, FL.sets)
            FL.recheck_at = now + FL.RECHECK_EVERY
            note("story flags: " .. FL.status)
        end
        return
    end
    local n = #FL.vars
    for _ = 1, FL.SLICE_READ do -- reading: 250 a frame; a whole pass is compared at its end
        if n == 0 then break end
        local rec = FL.vars[FL.read_i]
        local v = flag_value(rec)
        if v ~= nil then
            if rec.val ~= nil and v ~= rec.val then FL.pass_changes[#FL.pass_changes + 1] = { rec, rec.val, v } end
            rec.val = v
        end
        FL.read_i = FL.read_i + 1
        if FL.read_i > n then
            FL.read_i, FL.pass = 1, FL.pass + 1
            local ch = FL.pass_changes
            if #ch >= FL.BURST then
                local names = {}
                for k = 1, math.min(8, #ch) do names[#names + 1] = ch[k][1].name end
                note(string.format("story flags: %d changed at once (a load or a chapter change?): %s ...", #ch, table.concat(names, ", ")))
                FL.bursts[#FL.bursts + 1] = { at = t(), count = #ch, first = names }
                while #FL.bursts > 20 do table.remove(FL.bursts, 1) end
            else
                for _, c in ipairs(ch) do
                    local rec, tt = c[1], t()
                    rec.recent = rec.recent or {}
                    rec.recent[#rec.recent + 1] = tt
                    while rec.recent[1] and tt - rec.recent[1] > FL.NOISY_S do table.remove(rec.recent, 1) end
                    if rec.muted then
                        FL.muted[rec.name].changes = FL.muted[rec.name].changes + 1
                    elseif #rec.recent > FL.NOISY_N then
                        rec.muted = true
                        FL.n_muted = FL.n_muted + 1
                        FL.muted[rec.name] = { set = rec.set, changes = 1, muted_at = tt }
                        note(string.format("flag %s [%s] changes all the time (%d times in %d s): muted, only counted from now on", rec.name, rec.set, #rec.recent, FL.NOISY_S))
                    else
                        note(string.format("flag %s: %s -> %s  [%s]", rec.name, tostring(c[2]), tostring(c[3]), rec.set))
                    end
                    local r = FL.changed[c[1].name]
                    if r == nil and FL.n_changed < FL.CHANGED_MAX then
                        r = { set = c[1].set, times = 0, first_at = t(), was = tostring(c[2]) }
                        FL.changed[c[1].name], FL.n_changed = r, FL.n_changed + 1
                    end
                    if r and not rec.muted then r.times, r.last_at, r.now = r.times + 1, t(), tostring(c[3]) end
                end
            end
            FL.pass_changes = {}
            break
        end
    end
    if now >= FL.recheck_at then -- a chapter load can bring other sets
        FL.recheck_at = now + FL.RECHECK_EVERY
        local c = get(FL.hub, "getUserVariablesCount")
        if type(c) == "number" and c ~= FL.set_n then
            FL.set_n = c
            flags_reset("the hub now has " .. c .. " sets")
        end
    end
end

-- 8. FRAME HITCHES (12.56) ---------------------------------------------------------------------------------------
local HT = { last = nil, n = 0, worst_ms = 0, lines = 0, LINES_MAX = 200, by_length = { ["100-250 ms"] = 0, ["250-500 ms"] = 0, ["over 500 ms"] = 0 } }
local function hitch_tick(now)
    if HT.last then
        local dt = now - HT.last
        if dt > 0.1 then
            HT.n = HT.n + 1
            local ms = math.floor(dt * 1000)
            if ms > HT.worst_ms then HT.worst_ms = ms end
            local b = dt < 0.25 and "100-250 ms" or (dt < 0.5 and "250-500 ms" or "over 500 ms")
            HT.by_length[b] = HT.by_length[b] + 1
            if HT.lines < HT.LINES_MAX then
                HT.lines = HT.lines + 1
                note(string.format("hitch: one frame took %d ms%s", ms, CAR.comp and (" (car fight state " .. tostring(CAR.state) .. ")") or ""))
            end
        end
    end
    HT.last = now
end

-- 9. VR AND IK (12.57, button) --------------------------------------------------------------------------------------
local save -- (defined below; the VR probe writes the file when its second reading is in)
local VRP = { result = nil, second_at = nil, first = nil,
    TYPES = { "via.motion.IkLeg", "via.motion.IkHand", "via.motion.IkArm", "via.motion.IkLookAt", "via.motion.IkSpine", "via.motion.IkMultipleLeg", "via.motion.IkMotion",
        "via.motion.IkTrain", "via.motion.IkDamageAction", "via.motion.IkWrist", "via.motion.JointLookAt", "app.PlayerHandTouch", "app.PlayerHandTouchFPS", "app.PlayerHandIK",
        "app.HandIK", "app.IkHand", "app.PlayerIKController", "app.PlayerLookAt" },
    JOINTS = { "Head", "Neck", "Spine_2", "Spine_1", "Hip", "R_UpperArm", "R_Forearm", "R_Hand", "L_UpperArm", "L_Forearm", "L_Hand", "R_Shoulder", "L_Shoulder" } }
local function type_info(tn)
    local td = sdk.find_type_definition(tn)
    if td == nil then return nil end
    local out = { fields = {}, methods = {} }
    pcall(function()
        for _, f in ipairs(td:get_fields() or {}) do
            local okn, n = pcall(function() return f:get_name() end)
            local okt, ft = pcall(function() return f:get_type():get_full_name() end)
            if okn and #out.fields < 80 then out.fields[#out.fields + 1] = n .. ": " .. (okt and ft or "?") end
        end
        for _, m in ipairs(td:get_methods() or {}) do
            local okn, n = pcall(function() return m:get_name() end)
            local okp, np = pcall(function() return m:get_num_params() end)
            if okn and #out.methods < 80 then out.methods[#out.methods + 1] = n .. "(" .. (okp and np or "?") .. ")" end
        end
        local okp, parent = pcall(function() return td:get_parent_type():get_full_name() end)
        out.parent = okp and parent or nil
    end)
    return out
end
P.type_info = type_info -- (12.74) for the enemy targets section, which runs before P is fully set up
local function player_go()
    local ok, p = pcall(function() return sdk.get_managed_singleton("app.ObjectManager"):get_field("PlayerObj") end)
    return ok and p or nil
end
local function joints_now(go)
    local xf = go and get(go, "get_Transform")
    if not xf then return nil end
    local out = {}
    for _, jn in ipairs(VRP.JOINTS) do
        local j = get(xf, "getJointByName", jn)
        if j then
            local q = get(j, "get_LocalRotation")
            local pos = get(j, "get_Position")
            out[jn] = { rot = q and { r2(q.x), r2(q.y), r2(q.z), r2(q.w) } or nil, pos = pos and { r2(pos.x), r2(pos.y), r2(pos.z) } or nil }
        end
    end
    return out
end
local function hand_ik_of(go)
    local out = {}
    for _, c in ipairs(items(get(go, "get_Components"))) do
        local tn = type_name(c)
        if tn:find("HandTouch", 1, true) or tn:find("Ik", 1, true) or tn:find("IK", 1, true) then
            local entry = { component = tn, solvers = {} }
            local okh, arr = pcall(function() return c:get_field("HandIK") end)
            for i, ik in ipairs(okh and items(arr) or {}) do
                local sv = { type = type_name(ik) }
                for _, f in ipairs({ "HashJoint0", "HashJoint1", "HashJoint2", "HashJoint3", "Transition" }) do
                    local okf, v = pcall(function() return ik:get_field(f) end)
                    if okf and (type(v) == "number" or type(v) == "boolean") then sv[f] = v end
                end
                local okt, tg = pcall(function() return ik:get_field("Target") end)
                if okt and tg then sv.target = text(get(get(tg, "get_GameObject"), "get_Name")) or "a transform" end
                local okg, tgo = pcall(function() return ik:get_field("TargetGameObject") end)
                if okg and tgo then sv.target_object = text(get(tgo, "get_Name")) end
                sv.side = i == 1 and "right" or (i == 2 and "left" or tostring(i))
                entry.solvers[#entry.solvers + 1] = sv
            end
            out[#out + 1] = entry
        end
    end
    return out
end
local function vr_probe_start()
    local r = { at = t(), types = {}, missing = {}, player_components = {}, hand_ik = nil, vrmod = nil }
    for _, tn in ipairs(VRP.TYPES) do
        local ti = type_info(tn)
        if ti then r.types[tn] = ti else r.missing[#r.missing + 1] = tn end
    end
    local go = player_go()
    if go then
        for _, c in ipairs(items(get(go, "get_Components"))) do r.player_components[#r.player_components + 1] = type_name(c) end
        r.hand_ik = hand_ik_of(go)
        r.player = text(get(go, "get_Name"))
    end
    pcall(function()
        if vrmod ~= nil then
            r.vrmod = { hmd_active = vrmod:is_hmd_active(), using_controllers = vrmod:is_using_controllers() }
        else
            r.vrmod = "not running (no vrmod: REFramework without VR, or VR off)"
        end
    end)
    VRP.first = go and joints_now(go) or nil
    VRP.second_at = os.clock() + 2
    VRP.result = r
    note(string.format("VR / IK: %d IK types found, %d not in this game, %d player components, %s; joints read again in 2 s (wave your controllers)", (function() local n = 0 for _ in pairs(r.types) do n = n + 1 end return n end)(),
        #r.missing, #r.player_components, type(r.vrmod) == "table" and ("headset " .. tostring(r.vrmod.hmd_active)) or "no VR"))
end
local function vr_probe_tick(now)
    if not VRP.second_at or now < VRP.second_at then return end
    VRP.second_at = nil
    local go = player_go()
    local second = go and joints_now(go) or nil
    local changed, found = {}, 0
    for jn, a in pairs(VRP.first or {}) do
        found = found + 1
        local b = second and second[jn]
        if b and a.rot and b.rot then
            local d = math.abs(a.rot[1] - b.rot[1]) + math.abs(a.rot[2] - b.rot[2]) + math.abs(a.rot[3] - b.rot[3]) + math.abs(a.rot[4] - b.rot[4])
            if d > 0.02 then changed[#changed + 1] = jn end
        end
    end
    table.sort(changed)
    VRP.result.joints = { found = found, changed_in_2_s = changed, first = VRP.first, second = second,
        about = "local rotations of the player's own joints, 2 s apart; in VR with the controllers moving, changed joints = the VR pose is in the skeleton and could be streamed (Theory B)" }
    note(string.format("VR / IK: %d of the joints found; %d changed in 2 s: %s", found, #changed, table.concat(changed, ", ")))
    save()
end

-- 10. JACK'S EYES (12.62, moved from re7mp.lua's 12.11 eye probe) -----------------------------------------------------
local EYE = { EVERY = 1, FAMILIES = { Em8100 = true }, WANT_COMP = { "Damage", "Status", "Part", "Eye", "Weak", "Health" }, WANT_CHILD = { "eye", "weak", "part", "core" },
    MAX_FIELDS = 24, MAX_COMPS = 12, MAX_NODES = 200, DEPTH = 4, CHANGE_MIN = 0.5, LINES_MAX = 120,
    at = -100, first = {}, snap = {}, lines = 0, passes = 0, errors = 0, last_error = nil, children = {}, comps = {} }
local function eye_wanted(name, list, lower)
    local n = lower and tostring(name):lower() or tostring(name)
    for _, w in ipairs(list) do if n:find(w, 1, true) then return true end end
    return false
end
local function eye_numbers(obj, label, out)
    local count = 0
    local function take(o, pre, depth)
        local okt, td = pcall(function() return o:get_type_definition() end)
        td = okt and td or nil
        while td and count < EYE.MAX_FIELDS do
            local tn = td:get_full_name()
            if tn:find("^System%.") or tn:find("^via%.Component") or tn:find("^via%.Behavior") then break end
            for _, f in ipairs(td:get_fields() or {}) do
                if not f:is_static() and count < EYE.MAX_FIELDS then
                    local ftn = f:get_type() and f:get_type():get_full_name() or ""
                    if ftn == "System.Single" or ftn == "System.Int32" or ftn == "System.Double" or ftn == "System.Boolean" then
                        local okv, v = pcall(function() return o:get_field(f:get_name()) end)
                        if okv and (type(v) == "number" or type(v) == "boolean") then
                            out[pre .. f:get_name()] = type(v) == "boolean" and (v and 1 or 0) or v
                            count = count + 1
                        end
                    elseif depth == 0 and ftn == "app.HealthInfo" then
                        local okv, v = pcall(function() return o:get_field(f:get_name()) end)
                        if okv and v ~= nil then take(v, pre .. f:get_name() .. ".", 1) end
                    end
                end
            end
            td = td:get_parent_type()
        end
    end
    take(obj, label .. ".", 0)
end
local function eye_comps(go, label, out)
    local used = 0
    for _, c in ipairs(items(get(go, "get_Components"))) do
        local tn = type_name(c)
        EYE.comps[label .. ": " .. tn] = true
        if used < EYE.MAX_COMPS and eye_wanted(tn, EYE.WANT_COMP, false) then
            used = used + 1
            pcall(eye_numbers, c, label .. "/" .. (tn:match("([^%.]+)$") or tn), out)
        end
    end
end
local function eye_read(go)
    local out = {}
    eye_comps(go, "boss", out)
    local nodes = 0
    local function walk(xf, depth)
        local kid = get(xf, "get_Child")
        while kid and nodes < EYE.MAX_NODES do
            nodes = nodes + 1
            local g = get(kid, "get_GameObject")
            local nm = g and text(get(g, "get_Name"))
            if nm then
                if not EYE.children[nm] and nodes <= 80 then EYE.children[nm] = true end
                if eye_wanted(nm, EYE.WANT_CHILD, true) then
                    local d, u = get(g, "get_DrawSelf"), get(g, "get_UpdateSelf")
                    if type(d) == "boolean" then out[nm .. ".drawn"] = d and 1 or 0 end
                    if type(u) == "boolean" then out[nm .. ".updating"] = u and 1 or 0 end
                    eye_comps(g, nm, out)
                end
            end
            if depth < EYE.DEPTH then walk(kid, depth + 1) end
            kid = get(kid, "get_Next")
        end
    end
    walk(get(go, "get_Transform"), 1)
    return out
end
local function eyes_tick(now)
    if now - EYE.at < EYE.EVERY then return end
    EYE.at = now
    for key, e in pairs(P.enemies) do
        local base = tostring(e.name):match("^([Ee][Mm]%d%d%d%d)")
        if base and EYE.FAMILIES[base:sub(1, 1):upper() .. base:sub(2):lower()] and e.go then
            EYE.passes = EYE.passes + 1
            local ok, out = pcall(eye_read, e.go)
            if not ok then
                EYE.errors, EYE.last_error = EYE.errors + 1, tostring(out):sub(1, 120)
            else
                local prev = EYE.snap[key]
                if not prev then
                    EYE.first[key] = out
                    local n = 0 for _ in pairs(out) do n = n + 1 end
                    note(string.format("jack eyes: %s found: %d numbers read (components and eye / weak / part / core objects)", e.name, n))
                else
                    for k, v in pairs(out) do
                        local o = prev[k]
                        local th = (k:find("%.drawn$") or k:find("%.updating$")) and 1 or EYE.CHANGE_MIN -- (a switch: any flip; a number: CHANGE_MIN)
                        if o ~= nil and math.abs(v - o) >= th and EYE.lines < EYE.LINES_MAX then
                            EYE.lines = EYE.lines + 1
                            note(string.format("jack eyes: %s %s %s -> %s", e.name, k, tostring(r1(o)), tostring(r1(v))))
                        end
                    end
                end
                EYE.snap[key] = out
            end
        end
    end
end

-- 11. THE ITEM BOX (12.62) ------------------------------------------------------------------------------------------------
local IB = { on = false, EVERY = 0.25, at = -100, open = {}, boxes = nil, types = nil, missing = nil, lines = 0, LINES_MAX = 200,
    MENUS = { "isOpenItemBoxMenu", "isOpenInventoryMenu", "isOpenPauseMenu", "isOpenSaveMenuGUI", "isOpenItemSelectMenu", "isOpenDetailSearchGUI", "isExistStackOpenMenu", "isTipsOpen", "isOpenMapMenu", "isOpenFileMenu" },
    TYPES = { "app.ItemBox", "app.ItemBoxManager", "app.ItemBoxData", "app.ItemBoxMenu", "app.gui.ItemBoxMenu", "app.InteractItemBox", "app.ItemBoxInteract", "app.Inventory", "app.InventoryManager", "app.ItemManager", "app.MenuManager" } }
local function inv_counts()
    local out = {}
    local go = player_go()
    for _, c in ipairs(items(go and get(go, "get_Components"))) do
        if type_name(c) == "app.Inventory" then
            local okt, td = pcall(function() return c:get_type_definition() end)
            for _, f in ipairs(okt and td and td:get_fields() or {}) do
                local okn, fn = pcall(function() return f:get_name() end)
                if okn and (fn == "_ItemList" or fn:lower():find("box", 1, true) or fn:lower():find("item", 1, true)) then
                    local okv, v = pcall(function() return c:get_field(fn) end)
                    if okv and v ~= nil and type(v) ~= "number" and type(v) ~= "boolean" then
                        local n = get(v, "get_Count")
                        if type(n) ~= "number" then n = #items(v) end
                        out[fn] = n
                    elseif okv and (type(v) == "number" or type(v) == "boolean") then
                        out[fn] = v
                    end
                end
            end
        end
    end
    return out
end
local function itembox_look()
    IB.on = true
    IB.types, IB.missing = {}, {}
    for _, tn in ipairs(IB.TYPES) do
        local ti = type_info(tn)
        if ti then
            if tn == "app.Inventory" or tn == "app.MenuManager" then -- (big types: only what speaks of a box or a menu)
                local keep = { fields = {}, methods = {}, parent = ti.parent }
                for _, f in ipairs(ti.fields) do if f:lower():find("box", 1, true) or f:lower():find("item", 1, true) then keep.fields[#keep.fields + 1] = f end end
                for _, m in ipairs(ti.methods) do if m:lower():find("box", 1, true) or m:find("^isOpen") then keep.methods[#keep.methods + 1] = m end end
                ti = keep
            end
            IB.types[tn] = ti
        else
            IB.missing[#IB.missing + 1] = tn
        end
    end
    IB.boxes = {}
    local s = scene()
    local xf, seen = s and get(s, "get_FirstTransform"), 0
    local me = player_pos()
    while xf and seen < 12000 and #IB.boxes < 40 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        local nm = go and text(get(go, "get_Name"))
        if nm and nm:lower():find("itembox", 1, true) then
            local comps = {}
            for _, c in ipairs(items(get(go, "get_Components"))) do comps[#comps + 1] = type_name(c) end
            local p = pos_of(go)
            IB.boxes[#IB.boxes + 1] = { name = nm, components = comps, pos = p and { r1(p.x), r1(p.y), r1(p.z) } or nil,
                metres_from_me = (p and me) and r1(math.sqrt((p.x - me.x) ^ 2 + (p.y - me.y) ^ 2 + (p.z - me.z) ^ 2)) or nil }
        end
        xf = get(xf, "get_Next")
    end
    local found = 0 for _ in pairs(IB.types) do found = found + 1 end
    note(string.format("item box: %d box object(s) in the scene, %d of the item-box types exist (%d not in this game); watching the menus every 0.25 s", #IB.boxes, found, #IB.missing))
end
local function itembox_tick(now)
    if not IB.on or now - IB.at < IB.EVERY then return end
    IB.at = now
    local mm = sdk.get_managed_singleton("app.MenuManager")
    if not mm then return end
    for _, m in ipairs(IB.MENUS) do
        local ok, v = pcall(function() return mm:call(m) end)
        if ok and type(v) == "boolean" then
            local was = IB.open[m]
            if was ~= nil and was ~= v and IB.lines < IB.LINES_MAX then
                IB.lines = IB.lines + 1
                local c = inv_counts()
                local parts = {}
                for k, n in pairs(c) do parts[#parts + 1] = k .. "=" .. tostring(n) end
                table.sort(parts)
                note(string.format("menu: %s %s  (inventory: %s)", m, v and "OPENED" or "closed", #parts > 0 and table.concat(parts, ", ") or "not found"))
            end
            IB.open[m] = v
        elseif not ok and IB.open[m] == nil then
            IB.open[m] = "not in this game"
        end
    end
end

-- 12. OBJECTS NEAR ME (12.62; replaces re7mp.lua's crate, prop, crow and actor probes) ------------------------------------
local NEAR = { RADIUS = 10, WATCH_S = 180, EVERY = 0.2, MOVE_M = 0.15, MAX = 150, LINES_MAX = 300, list = {}, until_at = nil, at = -100, lines = 0, looks = 0 }
local function near_look()
    local me = player_pos()
    if not me then note("objects near me: no player position") return end
    NEAR.list, NEAR.looks = {}, NEAR.looks + 1
    local s = scene()
    local xf, seen = s and get(s, "get_FirstTransform"), 0
    local function add(go, depth)
        local p = pos_of(go)
        if p and #NEAR.list < NEAR.MAX and math.abs(p.x - me.x) <= NEAR.RADIUS and math.abs(p.z - me.z) <= NEAR.RADIUS and math.abs(p.y - me.y) <= NEAR.RADIUS then
            local comps = {}
            for _, c in ipairs(items(get(go, "get_Components"))) do comps[#comps + 1] = type_name(c) end
            NEAR.list[#NEAR.list + 1] = { go = go, name = text(get(go, "get_Name")) or "?", components = comps, depth = depth, pos = { x = p.x, y = p.y, z = p.z },
                drawn = get(go, "get_DrawSelf"), updating = get(go, "get_UpdateSelf"), changes = 0 }
        end
    end
    while xf and seen < 12000 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        if go then
            add(go, 0)
            local kid, k = get(xf, "get_Child"), 0 -- one level of children too (a crate's pieces, a crow under its flock)
            while kid and k < 40 do k = k + 1 local g = get(kid, "get_GameObject") if g then add(g, 1) end kid = get(kid, "get_Next") end
        end
        xf = get(xf, "get_Next")
    end
    NEAR.until_at = os.clock() + NEAR.WATCH_S
    note(string.format("objects near me: %d within %d m (%d scene objects looked at); watched for %d s", #NEAR.list, NEAR.RADIUS, seen, NEAR.WATCH_S))
end
local function near_tick(now)
    if not NEAR.until_at then return end
    if now > NEAR.until_at then NEAR.until_at = nil note("objects near me: watch over") return end
    if now - NEAR.at < NEAR.EVERY then return end
    NEAR.at = now
    for _, o in ipairs(NEAR.list) do
        if not o.gone then
            local nm = get(o.go, "get_Name")
            if nm == nil then
                o.gone = t()
                if NEAR.lines < NEAR.LINES_MAX then NEAR.lines = NEAR.lines + 1 note("near: " .. o.name .. " is GONE") end
            else
                local p = pos_of(o.go)
                local d, u = get(o.go, "get_DrawSelf"), get(o.go, "get_UpdateSelf")
                local msg = {}
                if p and math.sqrt((p.x - o.pos.x) ^ 2 + (p.y - o.pos.y) ^ 2 + (p.z - o.pos.z) ^ 2) > NEAR.MOVE_M then
                    msg[#msg + 1] = string.format("moved %.2f m", math.sqrt((p.x - o.pos.x) ^ 2 + (p.y - o.pos.y) ^ 2 + (p.z - o.pos.z) ^ 2))
                    o.pos = { x = p.x, y = p.y, z = p.z }
                end
                if type(d) == "boolean" and d ~= o.drawn then msg[#msg + 1] = "drawn " .. tostring(o.drawn) .. " -> " .. tostring(d) o.drawn = d end
                if type(u) == "boolean" and u ~= o.updating then msg[#msg + 1] = "updating " .. tostring(o.updating) .. " -> " .. tostring(u) o.updating = u end
                if #msg > 0 then
                    o.changes = o.changes + 1
                    if NEAR.lines < NEAR.LINES_MAX then NEAR.lines = NEAR.lines + 1 note("near: " .. o.name .. ": " .. table.concat(msg, ", ")) end
                end
            end
        end
    end
end

-- 13. INTERACTION TRACE (12.63) -----------------------------------------------------------------------------------------
local IT = { on_until = nil, installed = false, hooks = {}, recent = {}, uses = {}, WATCH_S = 60, USES_MAX = 40,
    TYPES = { "app.InteractObjectBase", "app.InteractDoor", "app.InteractSendFsm", "app.InteractAutoSendFsm", "app.InteractLongPressSendFSM", "app.InteractDetailSearch",
        "app.InteractDrawer", "app.InteractWeapon", "app.InteractEvent", "app.InteractShadowPuzzle", "app.InteractItemBox", "app.MenuManager" } }
local function it_active() return IT.on_until ~= nil and os.clock() < IT.on_until end
local function it_install()
    if IT.installed then return end
    IT.installed = true
    for _, tn in ipairs(IT.TYPES) do
        local td = sdk.find_type_definition(tn)
        for _, m in ipairs(td and td:get_methods() or {}) do
            local okn, name = pcall(function() return m:get_name() end)
            local okr, rt = pcall(function() return m:get_return_type():get_full_name() end)
            local okp, np = pcall(function() return m:get_num_params() end)
            local is_check = okn and okr and rt == "System.Boolean" and okp and np <= 1 and (tn ~= "app.MenuManager" or name == "isCanInteract")
            local is_use = okn and name == "successInteract" and tn == "app.InteractObjectBase"
            if is_check or is_use then
                local rec = { method = tn .. "." .. tostring(name), asked = 0, said_true = 0, said_false = 0 }
                local hooked = pcall(sdk.hook, m, function() return nil end, function(retval)
                    if it_active() then
                        rec.asked = rec.asked + 1
                        if is_use then
                            if #IT.uses < IT.USES_MAX then
                                local now, before = os.clock(), {}
                                for k, v in pairs(IT.recent) do if now - v.at < 0.5 then before[#before + 1] = k .. "=" .. tostring(v.said) end end
                                table.sort(before)
                                IT.uses[#IT.uses + 1] = { at = t(), checks_in_the_half_second_before = before }
                                note("interaction trace: something was USED; checks asked in the 0.5 s before: " .. (#before > 0 and table.concat(before, ", ") or "none"))
                            end
                        else
                            local okb, b = pcall(sdk.to_int64, retval)
                            local said = okb and type(b) == "number" and (b % 2) == 1
                            if said then rec.said_true = rec.said_true + 1 else rec.said_false = rec.said_false + 1 end
                            IT.recent[rec.method] = { at = os.clock(), said = said }
                        end
                    end
                    return retval
                end)
                if hooked then IT.hooks[#IT.hooks + 1] = rec end
            end
        end
    end
    note(string.format("interaction trace: %d checks watched (they only look); stand by things and use them for %d s", #IT.hooks, IT.WATCH_S))
end
local function it_start()
    it_install()
    IT.on_until = os.clock() + IT.WATCH_S
end

-- 14. ENEMY TARGETS (12.63) ---------------------------------------------------------------------------------------------
local TG = { EVERY = 0.5, at = -100, now = {}, changes = 0, LINES_MAX = 400, lines = 0, think = {} }
local function think_of(key, go)
    local c = TG.think[key]
    if c ~= nil then return c or nil end
    c = false
    for _, comp in ipairs(items(get(go, "get_Components"))) do
        local tn = type_name(comp)
        if tn:match("^app%.Em%d+Think$") or tn == "app.EnemyThinkBase" then c = comp break end
    end
    TG.think[key] = c
    return c or nil
end
local function targets_tick(now)
    if now - TG.at < TG.EVERY then return end
    TG.at = now
    -- (12.74) the host runs every enemy now and its AI should also pick the other player's body: what an enemy's Think can be told (its type's methods and fields, once per type)
    TG.types = TG.types or {}
    for key in pairs(P.enemies) do
        local c = TG.think[key]
        if c then
            local tn = type_name(c)
            if tn and TG.types[tn] == nil and P.type_info then TG.types[tn] = P.type_info(tn) end
            if TG.types["app.EnemyThinkBase"] == nil and P.type_info then TG.types["app.EnemyThinkBase"] = P.type_info("app.EnemyThinkBase") end
        end
    end
    local me = player_go()
    local my_name = me and text(get(me, "get_Name"))
    for key, e in pairs(P.enemies) do
        if e.go then
            local th = think_of(key, e.go)
            if th then
                local tgo = get(th, "get_Target")
                local name = tgo and (text(get(tgo, "get_Name")) or "?") or "nobody"
                if my_name and name == my_name then name = name .. " (me)" end
                local reason = get(th, "get_lastReasonForChangeTarget")
                local was = TG.now[key]
                if was ~= nil and was ~= name then
                    TG.changes = TG.changes + 1
                    if TG.lines < TG.LINES_MAX then TG.lines = TG.lines + 1 note(string.format("%s target: %s -> %s (reason %s)", tostring(e.name), was, name, tostring(reason))) end
                end
                TG.now[key] = name
            end
        end
    end
end

-- 15. CUTSCENES AND EVENTS (12.63) --------------------------------------------------------------------------------------
local EV = { EVERY = 0.25, at = -100, running = {}, done = {}, DONE_MAX = 150, playing = nil, n = 0 }
local function event_list()
    local gm = sdk.get_managed_singleton("app.GameManager")
    if not gm then return nil end
    local okf, em = pcall(function() return gm:get_field("_GameEventMan") end)
    if not okf or em == nil then
        local td = sdk.find_type_definition("app.GameManager")
        local fd = td and td:get_field("_GameEventMan")
        local okd, d = pcall(function() return fd and fd:get_data(nil) end)
        em = okd and d or nil
    end
    if em == nil then return nil end
    local okl, list = pcall(function() return em:get_field("RunningEventControllers") end)
    return okl and list or nil
end
local function events_tick(now)
    if now - EV.at < EV.EVERY then return end
    EV.at = now
    local seen = {}
    for _, c in ipairs(items(event_list())) do
        local go = get(c, "get_GameObject")
        local nm = (go and text(get(go, "get_Name"))) or type_name(c)
        seen[nm] = true
        if not EV.running[nm] then
            EV.running[nm] = t()
            EV.n = EV.n + 1
            note("event STARTS: " .. nm)
        end
    end
    for nm, since in pairs(EV.running) do
        if not seen[nm] then
            local secs = t() - since
            note(string.format("event ends: %s (ran %.1f s%s)", nm, secs, secs > 130 and "; over 130 s: the co-op lets the story through during it" or ""))
            EV.done[#EV.done + 1] = { name = nm, started = since, seconds = r1(secs) }
            while #EV.done > EV.DONE_MAX do table.remove(EV.done, 1) end
            EV.running[nm] = nil
        end
    end
    local mm = sdk.get_managed_singleton("app.MenuManager")
    local pe = mm and get(mm, "isPlayingEvent")
    if type(pe) == "boolean" and pe ~= EV.playing then
        if EV.playing ~= nil then note("MenuManager.isPlayingEvent: " .. tostring(EV.playing) .. " -> " .. tostring(pe)) end
        EV.playing = pe
    end
end

-- 16. CRASH TAIL (12.63) ------------------------------------------------------------------------------------------------
local TAIL = { EVERY = 1, at = -100, last_n = -1, LINES = 80, writes = 0 }
local function tail_tick(now)
    if now - TAIL.at < TAIL.EVERY then return end
    TAIL.at = now
    local n = #P.journal + (P.trimmed or 0)
    if n == TAIL.last_n then return end
    TAIL.last_n = n
    local lines = {}
    for i = math.max(1, #P.journal - TAIL.LINES + 1), #P.journal do lines[#lines + 1] = P.journal[i] end
    local en = {}
    for _, e in pairs(P.enemies) do en[#en + 1] = string.format("%s updating=%s drawn=%s clip=%s", tostring(e.name), tostring(e.update), tostring(e.draw), tostring(e.clip)) end
    local running = {}
    for nm in pairs(EV.running) do running[#running + 1] = nm end
    local ok = pcall(json.dump_file, "re7mp/probe_tail.json", { about = "re7mp_probe 12.67: the last journal lines, rewritten every second when something new happened (after a crash this is what was going on)",
        at = t(), lines = lines, enemies = en, events_running = running })
    if ok then TAIL.writes = TAIL.writes + 1 end
end

-- 17. ENEMY MOTION BANKS, DEEP (12.64) ----------------------------------------------------------------------------------
-- The owner (5 Dec): "we need greater details about how the animations work and where they come from to force the other game to play them, if the banks are dynamic then lets find a way to
-- control whats being loaded and unloaded on the other game". Every EVERY s, for up to PER_PASS enemies within RANGE m: the Motion's bank asset (.motbank), every bank it holds (static,
-- active, dynamic) with its id and .motlist path, and what each of the first 4 layers plays (bank, clip, frame, end, speed). A bank that comes or goes is a journal line, so "dynamic" is
-- answered by the journal (what changed, next to the flags and events around it). The catalog keeps, per enemy family, every bank path and every bank / clip seen playing. app.MotionManager
-- (the game's own layer above the engine's Motion) is listed once (fields and methods) with its plain values. getMotionBank and the two like it are only called when the engine says they
-- return an object (a value type read as an object can crash the game, the co-op script's 12.x rule).
local MB = { EVERY = 2, at = -100, PER_PASS = 6, RANGE = 40, LINES_MAX = 600, lines = 0, now = {}, catalog = {}, mm = {}, errors = 0, last_error = nil, passes = 0, obj_ok = {} }
local function mb_obj_ok(method)
    local c = MB.obj_ok[method]
    if c ~= nil then return c end
    MB.obj_ok[method] = false
    pcall(function()
        local td = sdk.find_type_definition("via.motion.Motion")
        local md = td and td:get_method(method)
        local rt = md and md:get_return_type()
        if rt ~= nil and rt:is_value_type() == false then MB.obj_ok[method] = true end
    end)
    return MB.obj_ok[method]
end
local function mb_path(h) return h and text(get(h, "get_ResourcePath")) or nil end
local function mb_bank_path(bo)
    for _, g in ipairs({ "get_MotionList", "get_TargetMotionList" }) do
        local p = mb_path(get(bo, g))
        if p then return p end
    end
    local ext = get(bo, "get_ExternMotionBank")
    return ext and mb_path(get(ext, "get_MotionList")) or nil
end
local function mb_note(s) if MB.lines < MB.LINES_MAX then MB.lines = MB.lines + 1 note(s) end end
local function mb_comp(go, tn)
    for _, c in ipairs(items(get(go, "get_Components"))) do if type_name(c) == tn then return c end end
    return nil
end
local function mb_read(go)
    local m = mb_comp(go, "via.motion.Motion")
    if not m then return nil end
    local r = { asset = mb_path(get(m, "get_MotionBankAsset")), banks = {}, layers = {} }
    local function add(kind, i, bo)
        if bo == nil or type(bo) == "number" or type(bo) == "boolean" or type(bo) == "string" then return end
        local id = get(bo, "get_BankID")
        local p = mb_bank_path(bo)
        local key = tostring(id) .. "|" .. tostring(p)
        local b = r.banks[key]
        if not b then
            b = { id = id, path = p, as = {} }
            local pr, bt = get(bo, "get_Priority"), get(bo, "get_BankType")
            if type(pr) == "number" then b.priority = pr end
            if type(bt) == "number" then b.type = bt end
            r.banks[key] = b
        end
        if #b.as < 6 then b.as[#b.as + 1] = kind .. " " .. i end
    end
    local function list(countm, getm, kind, max)
        local n = tonumber(get(m, countm)) or 0
        if mb_obj_ok(getm) then for i = 0, math.min(n, max) - 1 do add(kind, i, get(m, getm, i)) end end
        return n
    end
    r.dynamic_n = list("getDynamicMotionBankCount", "getDynamicMotionBank", "dynamic", 32)
    r.active_n = list("getActiveMotionBankCount", "getActiveMotionBank", "active", 64)
    r.static_n = list("getMotionBankCount", "getMotionBank", "bank", 64)
    local nl = tonumber(get(m, "getLayerCount")) or 0
    for i = 0, math.min(nl, 4) - 1 do
        local L = get(m, "getLayer", i)
        if L then
            r.layers[#r.layers + 1] = { layer = i, bank = get(L, "get_MotionBankID"), clip = get(L, "get_MotionID"), frame = r1(tonumber(get(L, "get_Frame")) or 0),
                end_frame = tonumber(get(L, "get_EndFrame")), speed = tonumber(get(L, "get_Speed")) }
        end
    end
    return r
end
local MB_PLAIN = { ["System.Boolean"] = true, ["System.Int32"] = true, ["System.UInt32"] = true, ["System.Single"] = true, ["System.String"] = true, ["System.Int16"] = true, ["System.UInt16"] = true, ["System.Byte"] = true }
local function mb_manager(fam, go)
    if MB.mm[fam] then return end
    local c = mb_comp(go, "app.MotionManager")
    local out = { info = type_info("app.MotionManager"), values = {} }
    if c then
        pcall(function()
            for _, f in ipairs(sdk.find_type_definition("app.MotionManager"):get_fields() or {}) do
                local okn, n = pcall(function() return f:get_name() end)
                local okt, ft = pcall(function() return f:get_type():get_full_name() end)
                local oks, st = pcall(function() return f:is_static() end)
                if okn and okt and MB_PLAIN[ft] and not (oks and st) then
                    local okv, v = pcall(function() return c:get_field(n) end)
                    if okv then out.values[n] = type(v) == "string" and v or (type(v) == "number" and r2(v) or v) end
                end
            end
        end)
    end
    MB.mm[fam] = out
end
local function motion_banks_tick(now)
    if now - MB.at < MB.EVERY then return end
    MB.at = now
    MB.passes = MB.passes + 1
    local pp = player_pos()
    local done = 0
    for key, e in pairs(P.enemies) do
        if done >= MB.PER_PASS then break end
        local p = e.go and pos_of(e.go)
        if p and pp and ((p.x - pp.x) ^ 2 + (p.y - pp.y) ^ 2 + (p.z - pp.z) ^ 2) <= MB.RANGE * MB.RANGE then
            done = done + 1
            local fam = tostring(e.name):match("^([Ee][Mm]%d%d%d%d)") or tostring(e.name)
            local ok, r = pcall(mb_read, e.go)
            if not ok then MB.errors, MB.last_error = MB.errors + 1, tostring(r):sub(1, 120)
            elseif r then
                pcall(mb_manager, fam, e.go)
                local cat = MB.catalog[fam] or { asset = r.asset, banks = {}, clips = {}, counts = {} }
                MB.catalog[fam] = cat
                cat.counts = { static = r.static_n, active = r.active_n, dynamic = r.dynamic_n }
                local prev = MB.now[key]
                for k, b in pairs(r.banks) do
                    if not cat.banks[k] then cat.banks[k] = { id = b.id, path = b.path, as = b.as, priority = b.priority, type = b.type, first = t() } end
                    if prev and not prev.banks[k] then mb_note(string.format("%s bank LOADED: id %s %s (%s)", tostring(e.name), tostring(b.id), tostring(b.path or "no path"), table.concat(b.as, ", "))) end
                end
                if prev then
                    for k, b in pairs(prev.banks) do
                        if not r.banks[k] then mb_note(string.format("%s bank GONE: id %s %s", tostring(e.name), tostring(b.id), tostring(b.path or "no path"))) end
                    end
                    if prev.asset ~= r.asset then mb_note(string.format("%s bank asset: %s -> %s", tostring(e.name), tostring(prev.asset), tostring(r.asset))) end
                else
                    local nb = 0 for _ in pairs(r.banks) do nb = nb + 1 end
                    mb_note(string.format("%s motion: %s, %d banks (%d static, %d active, %d dynamic)", tostring(e.name), tostring(r.asset or "no asset path"), nb, r.static_n, r.active_n, r.dynamic_n))
                end
                for _, L in ipairs(r.layers) do
                    if L.bank ~= nil and L.clip ~= nil then
                        local ck = string.format("layer %d: %s/%s", L.layer, tostring(L.bank), tostring(L.clip))
                        if not cat.clips[ck] then
                            cat.clips[ck] = { seen = 0, end_frame = L.end_frame, first = t() }
                            mb_note(string.format("%s plays a new clip: %s (end frame %s)", tostring(e.name), ck, tostring(L.end_frame and r1(L.end_frame))))
                        end
                        cat.clips[ck].seen = cat.clips[ck].seen + 1
                    end
                end
                MB.now[key] = r
            end
        end
    end
end

-- 18. MIA LEADS THE WAY (12.64) -----------------------------------------------------------------------------------------
-- The owner (5 Dec): "we need whoever is first to walk up to mia to trigger the mias on both games to keep walking". In the 5 Dec probe her walk (chapter 1, after the cell) is the
-- c01_Flag flags Mia_WalkStart -> Mia_WalkEnd, and Mia_WalkCancelable going true when she sets off and false when she stops to wait (1137 s to 1389 s, four legs). This section says what
-- makes her set off: while the walk runs, every 0.25 s Mia (Em2100) and me, how far apart, her flag, and the states of her state machines; a journal line each time she sets off or stops
-- with the distance, and each state change. Her own app.* types (Think, Order, ...) are listed once, fields and methods, to find the distance she waits for.
local MW = { EVERY = 0.25, at = -100, active = false, cancel = nil, legs = 0, events = {}, EVENTS_MAX = 60, comps = nil, types = {}, states = {}, seen_states = {}, lines = 0, LINES_MAX = 300,
    samples = {}, SAMPLES_MAX = 400, sample_at = -100 }
local function mw_flag(name)
    local rec = FL.by_name[name]
    if not rec then return nil end
    local v = flag_value(rec)
    if type(v) == "boolean" then return v end
    return nil
end
local function mw_note(s) if MW.lines < MW.LINES_MAX then MW.lines = MW.lines + 1 note("mia walk: " .. s) end end
local function mia_tick(now)
    if now - MW.at < MW.EVERY then return end
    MW.at = now
    local active = mw_flag("Mia_WalkStart") == true and mw_flag("Mia_WalkEnd") ~= true
    if active ~= MW.active then
        mw_note(active and "her walk starts (Mia_WalkStart)" or string.format("her walk is over (%d legs)", MW.legs))
        MW.active = active
    end
    if not active then return end
    local go
    for _, e in pairs(P.enemies) do if tostring(e.name):match("^[Ee][Mm]2100") and e.go then go = e.go break end end
    local mp, pp = go and pos_of(go), player_pos()
    local d = (mp and pp) and math.sqrt((mp.x - pp.x) ^ 2 + (mp.y - pp.y) ^ 2 + (mp.z - pp.z) ^ 2) or nil
    local c = mw_flag("Mia_WalkCancelable")
    if c ~= nil and MW.cancel ~= nil and c ~= MW.cancel then
        if c then MW.legs = MW.legs + 1 end
        local ev = { at = t(), what = c and "sets off" or "stops to wait", me_m = d and r2(d), mia = mp and { r2(mp.x), r2(mp.y), r2(mp.z) }, me = pp and { r2(pp.x), r2(pp.y), r2(pp.z) } }
        if #MW.events < MW.EVENTS_MAX then MW.events[#MW.events + 1] = ev end
        mw_note(string.format("Mia %s (Mia_WalkCancelable %s); I am %s m from her", ev.what, tostring(c), d and string.format("%.1f", d) or "?"))
    end
    if c ~= nil then MW.cancel = c end
    -- (12.71) Mia's walk waits for the player: app.Em2100Control is an app.NpcWalkAdjustControl, which reads the player's status. Its own values (distances, speeds, flags) once a second
    -- while she walks, with how far I am, so the next file says which value makes her wait (the other player's stand-in is no player to her).
    if go and P.plain_fields and now - (MW.adj_at or -100) >= 1 and #(MW.adjust or {}) < 90 then
        MW.adj_at = now
        MW.adjust = MW.adjust or {}
        if not MW.types["app.NpcWalkAdjustControl"] then MW.types["app.NpcWalkAdjustControl"] = type_info("app.NpcWalkAdjustControl") end
        for _, comp in ipairs(items(get(go, "get_Components"))) do
            if type_name(comp) == "app.Em2100Control" then
                local okf, vals = pcall(P.plain_fields, comp)
                MW.adjust[#MW.adjust + 1] = { t = t(), me_m = d and r2(d), cancelable = c, values = okf and vals or tostring(vals):sub(1, 80) }
                break
            end
        end
    end
    if go and not MW.comps then
        MW.comps = {}
        for _, comp in ipairs(items(get(go, "get_Components"))) do
            local tn = type_name(comp)
            MW.comps[#MW.comps + 1] = tn
            if tn:match("^app%.") and (tn:find("Think") or tn:find("Order") or tn:find("Status") or tn:find("Walk") or tn:find("Follow") or tn:find("Mia") or tn:find("Em2100")) and not MW.types[tn] then
                MW.types[tn] = type_info(tn)
            end
        end
    end
    if go then
        for _, comp in ipairs(items(get(go, "get_Components"))) do
            local tn = type_name(comp)
            if tn:find("Fsm") or tn:find("BehaviorTree") then
                local s = fsm_state(comp)
                if s and MW.states[tn] ~= s then
                    if MW.states[tn] ~= nil then mw_note(string.format("%s: %s -> %s (I am %s m from her)", tn, MW.states[tn], s, d and string.format("%.1f", d) or "?")) end
                    MW.states[tn] = s
                    MW.seen_states[tn .. ": " .. s] = (MW.seen_states[tn .. ": " .. s] or 0) + 1
                end
            end
        end
    end
    if now - MW.sample_at >= 1 and #MW.samples < MW.SAMPLES_MAX then
        MW.sample_at = now
        MW.samples[#MW.samples + 1] = { t = t(), me_m = d and r2(d), walking = c }
    end
end

-- 19. ITEM BOX CONTENTS (12.65) ----------------------------------------------------------------------------------------
-- The owner (6 Dec): "I think the item box should be shared, lets do your safe Idea and the probe at the same time". The box is not a world object: its contents are app.ItemBoxData
-- inside the player's app.Inventory (<ItemBoxData>k__BackingField, get_ItemBoxData), a list of app.ItemBoxData.ItemParam (get_Items). Every 0.25 s MenuManager.isOpenItemBoxMenu
-- is read; when the box opens and when it closes, every entry's plain fields are read (whatever ItemParam holds: the item id, the count, ...), and the difference between the two
-- reads is a journal line ("item box: + HandgunBullet x10 | - Remedy x1"). ItemParam and ItemBoxData are listed once (fields and methods). For the co-op's shared box (12.65).
local BX = { EVERY = 0.25, at = -100, open = nil, before = nil, last = nil, opens = 0, changes = {}, CHANGES_MAX = 80, info = nil, errors = 0, last_error = nil }
local BX_PLAIN = { ["System.Boolean"] = true, ["System.Int32"] = true, ["System.UInt32"] = true, ["System.Single"] = true, ["System.String"] = true, ["System.Int16"] = true, ["System.UInt16"] = true, ["System.Byte"] = true }
local function plain_fields(o)
    local out = {}
    local okt, td = pcall(function() return o:get_type_definition() end)
    while okt and td do
        for _, f in ipairs(td:get_fields() or {}) do
            local okn, n = pcall(function() return f:get_name() end)
            local okf, ft = pcall(function() return f:get_type():get_full_name() end)
            local oks, st = pcall(function() return f:is_static() end)
            if okn and okf and not (oks and st) then
                if BX_PLAIN[ft] then
                    local okv, v = pcall(function() return o:get_field(n) end)
                    if okv and v ~= nil then out[n] = v end
                else
                    local okp, isenum = pcall(function() return f:get_type():is_value_type() and f:get_type():get_parent_type():get_full_name() == "System.Enum" end)
                    if okp and isenum then
                        local okv, v = pcall(function() return o:get_field(n) end)
                        if okv and type(v) == "number" then out[n] = v end
                    end
                end
            end
        end
        local okp, parent = pcall(function() return td:get_parent_type() end)
        if not okp or parent == nil then break end
        local okn, pn = pcall(function() return parent:get_full_name() end)
        if not okn or pn == "System.Object" or pn == "System.ValueType" then break end
        td = parent
    end
    return out
end
P.plain_fields = plain_fields -- (12.71) for the Mia walk section, which is above this
local function box_data()
    local go = player_go()
    for _, c in ipairs(items(go and get(go, "get_Components"))) do
        if type_name(c) == "app.Inventory" then
            local bd = get(c, "get_ItemBoxData")
            if bd == nil then local ok, v = pcall(function() return c:get_field("<ItemBoxData>k__BackingField") end) bd = ok and v or nil end
            return bd
        end
    end
    return nil
end
local function box_read()
    local bd = box_data()
    if not bd then return nil end
    local list = get(bd, "get_Items")
    if list == nil then local ok, v = pcall(function() return bd:get_field("_Items") end) list = ok and v or nil end
    local out = {}
    for _, it in ipairs(items(list)) do out[#out + 1] = plain_fields(it) end
    if not BX.info then
        BX.info = { ItemBoxData = type_info("app.ItemBoxData"), ItemParam = type_info("app.ItemBoxData.ItemParam"), max = tonumber(get(bd, "get_ItemMaxNum")) or plain_fields(bd).ItemMaxNum }
    end
    return out
end
local function box_key(e)
    local id
    for k, v in pairs(e) do
        if type(v) == "string" and v ~= "" and (k:lower():find("id") or k:lower():find("name")) then id = v break end
    end
    return id or "?"
end
local function box_count(e)
    for k, v in pairs(e) do
        local kl = k:lower()
        if type(v) == "number" and (kl:find("num") or kl:find("count") or kl:find("stack")) and not kl:find("max") then return v end
    end
    return 1
end
local function box_totals(list)
    local t = {}
    for _, e in ipairs(list or {}) do local k = box_key(e) t[k] = (t[k] or 0) + box_count(e) end
    return t
end
-- (12.83, 10 Dec, the owner: "I also need the item box sync up and running so the item box probe needs to be updated with the latest info you need from it") MORE FOR THE SHARED BOX:
-- (1) the exact signatures (parameter and return types) of every box-related method of app.ItemBoxData, its ItemParam and app.Inventory, written once; (2) every field of every
-- entry at each open and each close (raw_open / raw_close, the last of each); (3) the box counted every SHUT_EVERY s while it is shut too: a change while shut (the mod's own
-- apply, or an open this probe missed) is a journal line "item box changed while shut". (4) whether isOpenItemBoxMenu ever answered at all (menu_answers).
local function method_sigs(tn, filter)
    local out = {}
    local ok, td = pcall(sdk.find_type_definition, tn)
    if not ok or not td then return { "type not in this game" } end
    local okm, ms = pcall(function() return td:get_methods() end)
    for _, m in ipairs(okm and ms or {}) do
        local okn, n = pcall(function() return m:get_name() end)
        if okn and n and (not filter or n:lower():find(filter)) then
            local ps = {}
            local okp, pt = pcall(function() return m:get_param_types() end)
            for _, t in ipairs(okp and pt or {}) do local okt, tnm = pcall(function() return t:get_full_name() end) ps[#ps + 1] = okt and tnm or "?" end
            local okr, rt = pcall(function() return m:get_return_type():get_full_name() end)
            out[#out + 1] = string.format("%s(%s) -> %s", n, table.concat(ps, ", "), okr and rt or "?")
        end
    end
    table.sort(out)
    return out
end
BX.SHUT_EVERY, BX.shut_at, BX.menu_answers = 2, -100, { yes = 0, no = 0, none = 0 }
local function cap(list, n) local o = {} for i = 1, math.min(#(list or {}), n) do o[i] = list[i] end return o end
-- (12.85, 10 Dec, the owner: "The stand in usually t poses. thats why I think theres clips missing, the animation in first person has to come from somewhere") CUTSCENE ACTORS. While
-- MenuManager.isPlayingEvent is true, every SCAN_S s every object whose name holds "pl0000" or "pl" + 4 digits (Ethan's own object and any actor the cutscene makes for him) is read:
-- its path, whether it is drawn, its Motion's layers (bank / clip / frame / end frame for each), its banks' .motlist paths (active and dynamic), its joint count and its mesh path.
-- New objects and every new clip are journal lines ("cutscene actor ..."); the whole picture of each event goes to the file (cutscene_actors).
local CA = { SCAN_S = 0.5, at = -100, events = {}, cur = nil, MAX_EVENTS = 40 }
local function motion_detail(go)
    local m = get(go, "getComponent(System.Type)", sdk.typeof("via.motion.Motion"))
    if not m then return nil end
    local out = { layers = {}, banks = {} }
    local n = tonumber(get(m, "getLayerCount")) or 1
    for i = 0, math.min(n, 6) - 1 do
        local l = get(m, "getLayer", i)
        if l then out.layers[#out.layers + 1] = string.format("%d: %s/%s f%.0f/%s", i, tostring(get(l, "get_MotionBankID")), tostring(get(l, "get_MotionID")), tonumber(get(l, "get_Frame")) or -1, tostring(get(l, "get_EndFrame"))) end
    end
    for _, kind in ipairs({ "Active", "Dynamic" }) do
        local cnt = tonumber(get(m, "get" .. kind .. "MotionBankCount")) or 0
        for i = 0, math.min(cnt, 40) - 1 do
            local b = get(m, "get" .. kind .. "MotionBank", i)
            local ml = b and get(b, "get_MotionList")
            local path = ml and get(ml, "get_ResourcePath")
            out.banks[#out.banks + 1] = string.format("%s %d: id %s %s", kind:lower(), i, tostring(b and get(b, "get_BankID")), tostring(path))
        end
    end
    out.joints = tonumber(get(m, "getJointCount"))
    local mesh = get(go, "getComponent(System.Type)", sdk.typeof("via.render.Mesh"))
    local mr = mesh and get(mesh, "getMesh")
    out.mesh = mr and tostring(get(mr, "get_ResourcePath")) or nil
    return out
end
local function cutscene_actors_tick(now)
    if now - CA.at < CA.SCAN_S then return end
    CA.at = now
    local mm = sdk.get_managed_singleton("app.MenuManager")
    if not (mm and get(mm, "isPlayingEvent") == true) then CA.cur = nil return end
    if not CA.cur then
        local names = {}
        for k in pairs(EV.running or {}) do names[#names + 1] = k end
        CA.cur = { at = t(), event = table.concat(names, ","), actors = {} }
        CA.events[#CA.events + 1] = CA.cur
        while #CA.events > CA.MAX_EVENTS do table.remove(CA.events, 1) end
    end
    local s = scene()
    local xf, seen = s and get(s, "get_FirstTransform"), 0
    while xf and seen < 8000 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        local name = go and get(go, "get_Name")
        if type(name) == "string" and name:lower():find("pl%d%d%d%d") then
            local d = motion_detail(go)
            if d then
                local a = CA.cur.actors[name]
                if not a then
                    a = { first = t(), drawn = get(go, "get_DrawSelf"), clips = {}, banks = d.banks, joints = d.joints, mesh = d.mesh }
                    CA.cur.actors[name] = a
                    note(string.format("cutscene actor %s (event %s): drawn %s, %s joints, mesh %s, %d banks", name, CA.cur.event, tostring(a.drawn), tostring(d.joints), tostring(d.mesh), #d.banks))
                end
                for _, ly in ipairs(d.layers) do
                    local key = ly:gsub(" f%-?%d+/", " /")
                    if not a.clips[key] then
                        a.clips[key] = t()
                        note(string.format("cutscene actor %s layer %s", name, ly))
                    end
                end
                if #d.banks > #(a.banks or {}) then a.banks = d.banks end
            end
        end
        xf = get(xf, "get_Next")
    end
end
P.cutscene_actors_tick = cutscene_actors_tick

-- (12.107, 12 Dec, the owner: "any ideas on how to find ethans animations for the custscenes with mia? ... add the things you suggested earlier for the probe") CUTSCENE SCAN.
-- The 12.85 scan above walks only the scene's top-level objects with a pl#### name, and in the tape scene it found the player's own body on clip 0/0 the whole time. So while a
-- scene's controller runs, this reads (1) EVERY object under each running controller (its children, 6 levels, 400 objects): name, parent, component types, and for anything with
-- a Motion its layers and motion lists; (2) every via.timeline.Timeline component in the scene: its object, and what its get_/is* methods answer (no other calls); the type's
-- fields and methods once; (3) my own player's joints (VRP.JOINTS) every 0.5 s: how far they turn while the scene runs, and its layer 0 clip, so a body that moves while its
-- clip stands still shows that the scene drives the joints some other way. All of it goes to the file (cutscene_scan), one entry per scene.
local CS = { SCAN_AT = { 1, 5, 15 }, events = {}, MAX = 20, cur = nil, at = -100, JOINT_S = 0.5, j_at = -100, tl_info = nil }
local function comp_types(go)
    local out = {}
    for _, c in ipairs(items(get(go, "get_Components"))) do out[#out + 1] = type_name(c) end
    return out
end
local function getters(o, tn)
    local out = {}
    local td = sdk.find_type_definition(tn)
    if not td then return out end
    for _, m in ipairs(td:get_methods() or {}) do
        local okn, n = pcall(function() return m:get_name() end)
        local okp, np = pcall(function() return m:get_num_params() end)
        if okn and okp and np == 0 and (n:find("^get_") or n:find("^is")) then
            local v = get(o, n)
            local tv = type(v)
            if tv == "number" or tv == "boolean" or tv == "string" then out[n] = v
            elseif tv == "userdata" then
                local okr, rp = pcall(function() return v:call("get_ResourcePath") end)
                local okg, gn = pcall(function() return v:call("get_Name") end)
                out[n] = (okr and rp) or (okg and gn) or type_name(v)
            end
        end
    end
    return out
end
local function cutscene_scan_once(entry, pass)
    local found = {}
    for _, c in ipairs(items(event_list())) do
        local cgo = get(c, "get_GameObject")
        local cname = cgo and get(cgo, "get_Name") or "?"
        entry.controllers[cname] = entry.controllers[cname] or { type = type_name(c), objects = {} }
        local list, n = entry.controllers[cname].objects, 0
        local function walk(xf, depth, parent)
            local ch = get(xf, "get_Child")
            while ch and n < 400 do
                n = n + 1
                local go = get(ch, "get_GameObject")
                local nm = go and get(go, "get_Name") or "?"
                local rec = list[nm]
                if not rec then
                    rec = { parent = parent, depth = depth, components = go and comp_types(go) or {}, first_pass = pass }
                    list[nm] = rec
                end
                local d = go and motion_detail(go)
                if d then
                    rec.layers = rec.layers or {}
                    for _, ly in ipairs(d.layers) do rec.layers[ly:gsub(" f%-?%d+/", " /")] = pass end
                    rec.banks = d.banks
                    rec.mesh = d.mesh
                end
                if depth < 6 then walk(ch, depth + 1, nm) end
                ch = get(ch, "get_Next")
            end
        end
        local cxf = cgo and get(cgo, "get_Transform")
        if cxf then walk(cxf, 1, cname) end
        found[#found + 1] = cname .. " (" .. n .. " objects)"
    end
    -- the timelines in the scene
    local s = scene()
    local okf, arr = pcall(function() return s:call("findComponents(System.Type)", sdk.typeof("via.timeline.Timeline")) end)
    local tls = okf and items(arr) or {}
    -- (12.114, the owner: "look into the cutscene animations, we must be missing something, its a piece of the puzzle") the 12.113 scans: the controllers have no children (0 objects),
    -- and while a scene plays its <scene>_EventBind_tml timeline is the one at PlayState 1 (c01e00_00_EventBind_tml frame 872/1840, c01e04_00_EventBind_tml 865/900, Binded true).
    -- So the scene is a timeline that binds its actors. Every timeline is listed now (was the first 30 of 75-107), and a PLAYING one (PlayState 1) is opened up: the objects it
    -- binds (name, position, motion layers and banks), its tracks and its clip nodes (type and get_/is answers only). Read-only.
    local playing_n = 0
    for i, tl in ipairs(tls) do
        local go = get(tl, "get_GameObject")
        local nm = go and get(go, "get_Name") or ("timeline " .. i)
        local ps = get(tl, "get_PlayState")
        local rec = entry.timelines[nm]
        if i <= 30 or ps == 1 or tostring(nm):find("EventBind", 1, true) then
            rec = { pass = pass, values = getters(tl, "via.timeline.Timeline") }
            entry.timelines[nm] = rec
        end
        if ps == 1 and playing_n < 6 and rec then
            playing_n = playing_n + 1
            local D = { binds = {}, tracks = {}, nodes = {} }
            for k, b in ipairs(items(get(tl, "get_BindGameObjects"))) do
                if k > 30 then break end
                local bn = get(b, "get_Name") or "?"
                local bx = get(b, "get_Transform")
                local bp = bx and get(bx, "get_Position")
                local md = motion_detail(b)
                D.binds[#D.binds + 1] = { name = bn, pos = bp and string.format("%.2f %.2f %.2f", bp.x, bp.y, bp.z) or nil, layers = md and md.layers or nil, banks = md and md.banks or nil, components = comp_types(b) }
            end
            for k, tr in ipairs(items(get(tl, "get_Tracks"))) do
                if k > 40 then break end
                local tn = type_name(tr)
                local v = getters(tr, tn)
                if tn ~= "via.timeline.TimelineTrack" then for kk, vv in pairs(getters(tr, "via.timeline.TimelineTrack")) do v[kk] = vv end end
                D.tracks[#D.tracks + 1] = { type = tn, values = v }
            end
            for k, nd in ipairs(items(get(tl, "get_GameObjectNodes"))) do
                if k > 40 then break end
                local tn = type_name(nd)
                D.nodes[#D.nodes + 1] = { type = tn, values = getters(nd, tn) }
            end
            rec.playing = D
            note(string.format("cutscene scan: timeline %s plays (frame %s): binds %d object(s), %d track(s), %d clip node(s)", nm, tostring(get(tl, "get_Frame")), #D.binds, #D.tracks, #D.nodes))
        end
    end
    if not CS.tl_info then CS.tl_info = type_info("via.timeline.Timeline") end
    note(string.format("cutscene scan (pass %d, %s): %s; %d timelines in the scene", pass, entry.event, table.concat(found, ", "), #tls))
end
local function cutscene_scan_tick(now)
    local mm = sdk.get_managed_singleton("app.MenuManager")
    local playing = mm and get(mm, "isPlayingEvent") == true
    if not playing then
        if CS.cur then
            local J = CS.cur.joints
            note(string.format("cutscene scan: %s over: my joints turned up to %.3f (sum of quaternion changes) over %d samples; my layer 0 clips: %s", CS.cur.event, J.max_turn, J.samples, table.concat(J.clips, ", ")))
        end
        CS.cur = nil
        return
    end
    if not CS.cur then
        local names = {}
        for k in pairs(EV.running or {}) do names[#names + 1] = k end
        CS.cur = { at = t(), started = now, event = table.concat(names, ","), passes = 0, controllers = {}, timelines = {}, joints = { samples = 0, max_turn = 0, clips = {}, last = nil } }
        CS.events[#CS.events + 1] = CS.cur
        while #CS.events > CS.MAX do table.remove(CS.events, 1) end
    end
    local E = CS.cur
    local due = CS.SCAN_AT[E.passes + 1]
    if due and now - E.started >= due then
        E.passes = E.passes + 1
        pcall(cutscene_scan_once, E, E.passes)
    end
    if now - CS.j_at >= CS.JOINT_S then
        CS.j_at = now
        local pg = player_go()
        local js = pg and joints_now(pg)
        if js then
            local J = E.joints
            J.samples = J.samples + 1
            if J.last then
                local turn = 0
                for jn, v in pairs(js) do
                    local o = J.last[jn]
                    if v.rot and o and o.rot then for k = 1, 4 do turn = turn + math.abs(v.rot[k] - o.rot[k]) end end
                end
                if turn > J.max_turn then J.max_turn = turn end
            end
            J.last = js
            local d = motion_detail(pg)
            local l0 = d and d.layers[1] and d.layers[1]:gsub(" f%-?%d+/", " /")
            if l0 and J.clips[#J.clips] ~= l0 and #J.clips < 30 then J.clips[#J.clips + 1] = l0 end
        end
    end
end
P.cutscene_scan_tick = cutscene_scan_tick

local function itembox_contents_tick(now)
    if now - BX.at < BX.EVERY then return end
    BX.at = now
    if not BX.sigs then
        BX.sigs = { ItemBoxData = method_sigs("app.ItemBoxData"), ItemParam = method_sigs("app.ItemBoxData.ItemParam"), Inventory_box = method_sigs("app.Inventory", "box"),
            Inventory_add_remove = method_sigs("app.Inventory", "item"), ItemManager_find = method_sigs("app.ItemManager", "find") }
    end
    local mm = sdk.get_managed_singleton("app.MenuManager")
    local open = mm and get(mm, "isOpenItemBoxMenu")
    if open == true then BX.menu_answers.yes = BX.menu_answers.yes + 1 elseif open == false then BX.menu_answers.no = BX.menu_answers.no + 1 else BX.menu_answers.none = BX.menu_answers.none + 1 end
    if type(open) ~= "boolean" then return end
    if open == BX.open then
        if not open and now - BX.shut_at >= BX.SHUT_EVERY then
            BX.shut_at = now
            local okr, l2 = pcall(box_read)
            if okr and l2 then
                local a, b = box_totals(BX.last), box_totals(l2)
                local parts = {}
                for k, n in pairs(b) do if n ~= (a[k] or 0) then parts[#parts + 1] = string.format("%s %s%d", k, n > (a[k] or 0) and "+" or "", n - (a[k] or 0)) end end
                for k, n in pairs(a) do if b[k] == nil then parts[#parts + 1] = string.format("%s -%d", k, n) end end
                if BX.last and #parts > 0 then
                    table.sort(parts)
                    note("item box changed while shut: " .. table.concat(parts, ", "))
                    if #BX.changes < BX.CHANGES_MAX then BX.changes[#BX.changes + 1] = { at = t(), change = "(while shut) " .. table.concat(parts, ", ") } end
                end
                BX.last = l2
            end
        end
        return
    end
    local ok, list = pcall(box_read)
    if ok and list then if open then BX.raw_open = cap(list, 60) else BX.raw_close = cap(list, 60) end end
    if not ok then BX.errors, BX.last_error = BX.errors + 1, tostring(list):sub(1, 120) list = nil end
    if open then
        BX.opens = BX.opens + 1
        BX.before = list
        note(string.format("item box OPENED: %s entries", list and tostring(#list) or "unreadable"))
    elseif BX.open == true then
        local a, b = box_totals(BX.before), box_totals(list)
        local parts = {}
        for k, n in pairs(b) do if n ~= (a[k] or 0) then parts[#parts + 1] = string.format("%s %s%d", k, n > (a[k] or 0) and "+" or "", n - (a[k] or 0)) end end
        for k, n in pairs(a) do if b[k] == nil then parts[#parts + 1] = string.format("%s -%d", k, n) end end
        table.sort(parts)
        local line = #parts > 0 and table.concat(parts, ", ") or "nothing changed"
        note("item box closed: " .. line)
        if #BX.changes < BX.CHANGES_MAX then BX.changes[#BX.changes + 1] = { at = t(), change = line } end
    end
    BX.open = open
    if list then BX.last = list end
end

-- 20. MODEL COLLECTION (12.65, moved here from re7mp.lua) ---------------------------------------------------------------
-- Every character model (a mesh under Character/) in the scene: its mesh and material files, joints, materials, the object names using it, how often and how near it was seen.
-- Written to re7mp/models.json in the co-op script's own format (merged with what is there), which the co-op script READS at its start: the model loader takes the material file
-- and the learned hand files (Joe, Chris) from it. F11 or the button collects now; it also collects by itself every AUTO_S seconds.
local MC = { AUTO_S = 20, at = -100, key_was = false, models = {}, n = 0, MAX = 250, loaded = false, scans = 0, added = 0, last = "nothing collected yet", FILE = "re7mp/models.json" }
local function mc_load()
    MC.loaded = true
    local ok, d = pcall(json.load_file, MC.FILE)
    if ok and type(d) == "table" and type(d.models) == "table" then
        for _, m in ipairs(d.models) do
            if type(m) == "table" and type(m.mesh) == "string" and MC.models[m.mesh] == nil and MC.n < MC.MAX then MC.models[m.mesh] = m MC.n = MC.n + 1 end
        end
    end
end
local function mc_path(v)
    if v == nil then return nil end
    if type(v) == "string" then return v end
    for _, m in ipairs({ "get_ResourcePath", "getResourcePath" }) do
        local r = get(v, m)
        if type(r) == "string" and r ~= "" then return r end
    end
    return nil
end
local function mc_collect(why)
    if not MC.loaded then mc_load() end
    MC.scans = MC.scans + 1
    local s = scene()
    local xf, seen, added = s and get(s, "get_FirstTransform"), 0, 0
    local me = player_pos()
    local stamp = os.time()
    while xf and seen < 8000 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        local mesh_c
        for _, c in ipairs(items(go and get(go, "get_Components"))) do if type_name(c) == "via.render.Mesh" then mesh_c = c break end end
        local mesh = mesh_c and mc_path(get(mesh_c, "getMesh") or get(mesh_c, "get_Mesh"))
        if mesh and mesh:find("Character/", 1, true) then
            local name = text(get(go, "get_Name")) or "?"
            local p = pos_of(go)
            local d = (p and me) and r1(math.sqrt((p.x - me.x) ^ 2 + (p.y - me.y) ^ 2 + (p.z - me.z) ^ 2)) or nil
            local e = MC.models[mesh]
            if e == nil and MC.n < MC.MAX then
                e = { mesh = mesh, mdf = mc_path(get(mesh_c, "get_Material") or get(mesh_c, "getMaterial")), materials = tonumber(get(mesh_c, "get_MaterialNum")),
                    joints = #items(get(xf, "get_Joints")), names = {}, seen = 0, first_s = stamp, nearest = d, path = name }
                MC.models[mesh], MC.n, added = e, MC.n + 1, added + 1
            end
            if e then
                e.seen, e.last_s = (e.seen or 0) + 1, stamp
                if d and (e.nearest == nil or d < e.nearest) then e.nearest = d end
                e.names = type(e.names) == "table" and e.names or {}
                local has = false
                for _, nm in ipairs(e.names) do if nm == name then has = true end end
                if not has and #e.names < 6 then e.names[#e.names + 1] = name end
            end
        end
        xf = get(xf, "get_Next")
    end
    MC.added = MC.added + added
    local list = {}
    for _, m in pairs(MC.models) do list[#list + 1] = m end
    table.sort(list, function(a, b) return tostring(a.mesh) < tostring(b.mesh) end)
    pcall(json.dump_file, MC.FILE, { build = "probe 12.65", count = #list, models = list, about = "re7mp: every model the Model collection has seen (the developer probe collects it; the co-op script reads it); send this file" })
    MC.last = string.format("%s: %d new, %d models known (%d objects looked at)", why, added, MC.n, seen)
    if added > 0 then note("models: " .. MC.last) end
end
local function models_tick(now)
    local okk, down = pcall(function() return reframework:is_key_down(0x7A) end) -- F11
    down = okk and down == true
    if down and not MC.key_was then pcall(mc_collect, "F11") end
    MC.key_was = down
    if now - MC.at >= MC.AUTO_S then
        MC.at = now
        pcall(mc_collect, "auto")
    end
end
local CAR_TYPES = { "app.CarInGarage", "app.CarDamageControllerInGarage", "app.CarStrikeControllerInGarage", "app.CarInGarage.Action" }
local function type_full(tn, maxf, maxm)
    local td = sdk.find_type_definition(tn)
    if td == nil then return nil end
    local out = { fields = {}, methods = {} }
    pcall(function()
        for _, f in ipairs(td:get_fields() or {}) do
            if #out.fields >= maxf then break end
            local okn, n = pcall(function() return f:get_name() end)
            local okt, ft = pcall(function() return f:get_type():get_full_name() end)
            if okn then out.fields[#out.fields + 1] = n .. ": " .. (okt and ft or "?") end
        end
        for _, m in ipairs(td:get_methods() or {}) do
            if #out.methods >= maxm then break end
            local okn, n = pcall(function() return m:get_name() end)
            local okp, np = pcall(function() return m:get_num_params() end)
            local okr, rt = pcall(function() return m:get_return_type():get_full_name() end)
            if okn then out.methods[#out.methods + 1] = n .. "(" .. (okp and np or "?") .. ") -> " .. (okr and rt or "?") end
        end
    end)
    return out
end
local CAR_DUMP = nil

-- 21. MOVIES (12.66) -------------------------------------------------------------------------------------------------------
-- The owner (6 Dec): "find a way to skip both game movies for both players, if one person skips it does it for the other too". A full-screen movie runs while
-- MenuManager.get_IsPlayInGameFullScreenMovie is true (the opening 32 s, the Daughters opening 38 s). When it comes on, every component in the scene whose type name has "Movie" in it
-- is listed (type, object, its plain get_* answers at the start and the end: time, length, file), and its app.* types' methods are listed. From the start, watch-only hooks sit on every
-- method named like skip / Skip on app.MenuManager, app.GameManager and app.GameEventManager, and (once a movie is seen) on every method named skip / stop / end / finish / cancel of the
-- app.* movie types: a journal line when one is called, with the movie's seconds. So: skip a movie once with the probe on, and the call that did it is in the journal.
local MV = { EVERY = 0.25, at = -100, on = false, since = nil, runs = {}, RUNS_MAX = 20, comps = nil, hooked = {}, hooks = 0, calls = {}, CALLS_MAX = 120, types = {}, lines = 0 }
local function mv_note(s) if MV.lines < 300 then MV.lines = MV.lines + 1 note("movie: " .. s) end end
local function mv_hook_type(tn, pat_list)
    if MV.hooked[tn] then return end
    MV.hooked[tn] = true
    local td = sdk.find_type_definition(tn)
    for _, m in ipairs(td and td:get_methods() or {}) do
        local okn, name = pcall(function() return m:get_name() end)
        local want = false
        if okn and type(name) == "string" then for _, p in ipairs(pat_list) do if name:find(p) then want = true end end end
        if want then
            local key = tn .. "." .. name
            local ok = pcall(sdk.hook, m, function() return nil end, function(retval)
                if #MV.calls < MV.CALLS_MAX then
                    local secs = MV.since and r1(os.clock() - MV.since) or nil
                    MV.calls[#MV.calls + 1] = { at = t(), call = key, movie_on = MV.on, movie_s = secs }
                    mv_note(string.format("CALLED %s (movie %s%s)", key, MV.on and "playing" or "not playing", secs and string.format(", %.1f s in", secs) or ""))
                end
                return retval
            end)
            if ok then MV.hooks = MV.hooks + 1 end
        end
    end
end
local function mv_getters(c)
    local out = {}
    local okt, td = pcall(function() return c:get_type_definition() end)
    local n = 0
    for _, m in ipairs(okt and td and td:get_methods() or {}) do
        local okn, name = pcall(function() return m:get_name() end)
        local okp, np = pcall(function() return m:get_num_params() end)
        if okn and okp and np == 0 and type(name) == "string" and (name:match("^get_") or name:match("^is")) and n < 40 then
            local okr, rt = pcall(function() return m:get_return_type():get_full_name() end)
            if okr and (rt == "System.Boolean" or rt == "System.Single" or rt == "System.Double" or rt:match("^System%.U?Int") or rt == "System.String") then
                n = n + 1
                local okv, v = pcall(function() return c:call(name) end)
                if okv and v ~= nil then out[name] = type(v) == "number" and r2(v) or v end
            end
        end
    end
    return out
end
local function mv_scan()
    local found, s = {}, scene()
    local xf, seen = s and get(s, "get_FirstTransform"), 0
    while xf and seen < 8000 and #found < 12 do
        seen = seen + 1
        local go = get(xf, "get_GameObject")
        for _, c in ipairs(items(go and get(go, "get_Components"))) do
            local tn = type_name(c)
            if tn:lower():find("movie") then
                found[#found + 1] = { type = tn, object = text(get(go, "get_Name")) or "?", comp = c }
                if tn:match("^app%.") then
                    if not MV.types[tn] then MV.types[tn] = type_info(tn) end
                    pcall(mv_hook_type, tn, { "[Ss]kip", "[Ss]top", "[Ee]nd", "[Ff]inish", "[Cc]ancel" })
                end
            end
        end
        xf = get(xf, "get_Next")
    end
    return found
end
local function movies_tick(now)
    if MV.hooks == 0 and not MV.hooked["app.MenuManager"] then
        for _, tn in ipairs({ "app.MenuManager", "app.GameManager", "app.GameEventManager" }) do pcall(mv_hook_type, tn, { "[Ss]kip" }) end
    end
    if now - MV.at < MV.EVERY then return end
    MV.at = now
    local mm = sdk.get_managed_singleton("app.MenuManager")
    local v = mm and get(mm, "get_IsPlayInGameFullScreenMovie")
    if type(v) ~= "boolean" or v == MV.on then return end
    MV.on = v
    if v then
        MV.since = now
        local ok, found = pcall(mv_scan)
        MV.comps = ok and found or {}
        local run = { start = t(), objects = {} }
        for _, f in ipairs(MV.comps) do
            local okg, g = pcall(mv_getters, f.comp)
            run.objects[#run.objects + 1] = { type = f.type, object = f.object, at_start = okg and g or nil }
        end
        if #MV.runs < MV.RUNS_MAX then MV.runs[#MV.runs + 1] = run end
        local names = {}
        for _, f in ipairs(MV.comps) do names[#names + 1] = f.type .. " on " .. f.object end
        mv_note(string.format("STARTS (%d movie objects: %s)", #MV.comps, #names > 0 and table.concat(names, ", ") or "none found"))
    else
        local secs = MV.since and (now - MV.since) or 0
        local run = MV.runs[#MV.runs]
        if run and not run.seconds then
            run.seconds = r1(secs)
            for i, f in ipairs(MV.comps or {}) do
                local okg, g = pcall(mv_getters, f.comp)
                if run.objects[i] then run.objects[i].at_end = okg and g or nil end
            end
        end
        mv_note(string.format("ends after %.1f s", secs))
        MV.since = nil
    end
end

-- 22. CHOICES (12.67) ------------------------------------------------------------------------------------------------------
-- The owner (6 Dec, Bedroom): "the beginning has a few options to answer marguerite and I need to make it so whichever player answers first will choose for the other player". The 6 Dec
-- probe: the answer is given inside the question scene (c07e10_70) and comes out as a flag (QuestionNG); no MenuManager menu said "open". While a cutscene plays (isPlayingEvent), once a
-- second the scene is searched for objects named like a choice / select / question / answer GUI; for each one found: its components, the app.* types listed once (fields and methods),
-- their plain fields read every 0.1 s (the cursor: a journal line when one changes) and watch-only hooks on every method named like decide / select / choice / cursor / index / answer /
-- submit of those types. So: answer once with the probe on, and the call and the number that chose it are in the journal.
local CH = { EVERY = 1, at = -100, FIELD_EVERY = 0.1, field_at = -100, found = {}, types = {}, hooked = {}, hooks = 0, calls = {}, CALLS_MAX = 150, changes = 0, lines = 0, LINES_MAX = 300 }
local CH_WORDS = { "choice", "select", "question", "answer" }
local function ch_note(s) if CH.lines < CH.LINES_MAX then CH.lines = CH.lines + 1 note("choice: " .. s) end end
local function ch_hook(tn)
    if CH.hooked[tn] then return end
    CH.hooked[tn] = true
    local td = sdk.find_type_definition(tn)
    for _, m in ipairs(td and td:get_methods() or {}) do
        local okn, name = pcall(function() return m:get_name() end)
        if okn and type(name) == "string" and not name:match("^get_") and not name:match("^is") then
            local low = name:lower()
            local want = false
            for _, w in ipairs({ "decide", "select", "choice", "cursor", "index", "answer", "submit" }) do if low:find(w, 1, true) then want = true end end
            if want then
                local key = tn .. "." .. name
                local ok = pcall(sdk.hook, m, function() return nil end, function(retval)
                    if #CH.calls < CH.CALLS_MAX then
                        CH.calls[#CH.calls + 1] = { at = t(), call = key }
                        ch_note("CALLED " .. key)
                    end
                    return retval
                end)
                if ok then CH.hooks = CH.hooks + 1 end
            end
        end
    end
end
local function choices_tick(now)
    local mm = sdk.get_managed_singleton("app.MenuManager")
    local playing = mm and get(mm, "isPlayingEvent") == true
    if playing and now - CH.at >= CH.EVERY then
        CH.at = now
        local s = scene()
        local xf, seen = s and get(s, "get_FirstTransform"), 0
        while xf and seen < 8000 do
            seen = seen + 1
            local go = get(xf, "get_GameObject")
            local nm = go and text(get(go, "get_Name"))
            if nm then
                local low = nm:lower()
                local hit = false
                for _, w in ipairs(CH_WORDS) do if low:find(w, 1, true) then hit = true end end
                if hit and not CH.found[nm] then
                    local comps = {}
                    for _, c in ipairs(items(get(go, "get_Components"))) do
                        local tn = type_name(c)
                        comps[#comps + 1] = { type = tn, comp = c }
                        if tn:match("^app%.") then
                            if not CH.types[tn] then CH.types[tn] = type_info(tn) end
                            pcall(ch_hook, tn)
                        end
                    end
                    CH.found[nm] = { comps = comps, fields = {}, first = t() }
                    local names = {}
                    for _, c in ipairs(comps) do names[#names + 1] = c.type end
                    ch_note(string.format("found %s (%s)", nm, table.concat(names, ", ")))
                end
            end
            xf = get(xf, "get_Next")
        end
    end
    if now - CH.field_at < CH.FIELD_EVERY then return end
    CH.field_at = now
    for nm, f in pairs(CH.found) do
        for _, c in ipairs(f.comps) do
            if c.type:match("^app%.") then
                local okp, vals = pcall(plain_fields, c.comp)
                if okp and type(vals) == "table" then
                    for k, v in pairs(vals) do
                        local key = c.type .. "." .. k
                        if f.fields[key] ~= nil and f.fields[key] ~= v then
                            CH.changes = CH.changes + 1
                            ch_note(string.format("%s %s: %s -> %s", nm, key, tostring(f.fields[key]), tostring(v)))
                        end
                        f.fields[key] = v
                    end
                end
            end
        end
    end
end

-- saving ---------------------------------------------------------------------------------------------------------
save = function()
    local enemies = {}
    for _, e in pairs(P.enemies) do
        enemies[#enemies + 1] = { name = e.name, updating = e.update, drawn = e.draw, clip = e.bank and (tostring(e.bank) .. "/" .. tostring(e.clip)) or nil,
            frame = r1(e.frame), pos = e.pos, dist_m = e.dist_m, clip_changes = e.clips or 0 }
    end
    table.sort(enemies, function(a, b) return (a.dist_m or 1e9) < (b.dist_m or 1e9) end)
    local objects = {}
    for name, o in pairs(P.objects) do
        objects[name] = { found = o.found, drawn = o.draw, updating = o.update, animation_state = o.motion, pos = o.pos, parts = o.parts }
    end
    local per_state = {}
    for k, ps in pairs(CAR.per_state) do
        per_state[k] = { seconds = r1(ps.seconds), meters = r1(ps.meters), top_speed_m_s = r1(ps.max_speed), top_turn_deg_s = math.floor(ps.max_turn) }
    end
    local floats = {}
    for k, r in pairs(CAR.floats) do if r.min ~= r.max then floats[k] = { lowest = r2(r.min), highest = r2(r.max), now = r2(r.now) } end end
    local car = { found_times = CAR.found, here = CAR.comp ~= nil, fight_state = CAR.state, animation_state = CAR.motion, states_seen = CAR.states_seen,
        top_speed_m_s = r1(CAR.max_speed), top_turn_deg_s = math.floor(CAR.max_turn), placed_jumps = CAR.jumps, per_fight_state = per_state,
        follower_error = car_interp_report(), plain_fields_now = CAR.last, changing_decimals = floats, field_count = CAR.fields and #CAR.fields or 0,
        fields = CAR.fields, track_about = "time s, x, z, yaw deg, speed m/s, piece (a new piece after a stop or a hitch); 30 a second while it moves", track = CAR.track }
    local gimmicks = {}
    for _, g in ipairs(GW.list) do gimmicks[#gimmicks + 1] = { object = g.name, machine = g.tn, first_state = g.first, state_now = g.state, changes = g.changes } end
    table.sort(gimmicks, function(a, b) return a.changes > b.changes end)
    local ok, err = pcall(json.dump_file, OUT, {
        about = "re7mp_probe.lua 12.114 (read-only): cutscene scan (objects under each scene, every timeline, a playing timeline's bound actors, tracks and clip nodes, my joints), enemies, watched objects, the garage car, every story flag that changed, gimmick state machines near you, frame hitches, VR and IK (button), Jack's eyes, the item box and the menus (button), objects near me (button), interaction trace (button), enemy targets, cutscenes and events, a crash tail file, enemy motion banks (deep), Mia leading the way, game-start calls, a journal of every change. Send this file.",
        seconds = t(), marks = P.marks, mark_times = P.mark_list, errors = P.errors, last_error = P.last_error,
        journal = P.journal, enemies_now = enemies, objects_now = objects, methods = P.methods,
        game_start_calls = P.starts, game_start_hooks = P.watched or 0,
        car = car, gimmick_machines = gimmicks,
        story_flags = { status = FL.status, variables = #FL.vars, passes = FL.pass, changed_while_playing = FL.changed, muted = FL.muted, sets_not_read = FL.skipped_sets, loads = FL.bursts, game_flow = FL.flow, flow_changes = FL.flows },
        hitches = { count = HT.n, worst_ms = HT.worst_ms, by_length = HT.by_length },
        vr_and_ik = VRP.result,
        jack_eyes = { passes = EYE.passes, errors = EYE.errors, last_error = EYE.last_error, first_reading = EYE.first, latest_reading = EYE.snap,
            objects_under_him = (function() local k = {} for n in pairs(EYE.children) do k[#k + 1] = n end table.sort(k) return k end)(),
            components = (function() local k = {} for n in pairs(EYE.comps) do k[#k + 1] = n end table.sort(k) return k end)() },
        item_box = IB.on and { boxes = IB.boxes, types = IB.types, types_not_in_this_game = IB.missing, menus_now = IB.open, inventory_now = (function() local ok, c = pcall(inv_counts) return ok and c or nil end)() } or "not looked (press Item box: look)",
        interaction_trace = IT.installed and { checks = IT.hooks, uses = IT.uses, watching = it_active() } or "not started (press Interaction trace)",
        enemy_targets = { now = TG.now, changes = TG.changes, think_types = TG.types },
        events = { running = EV.running, finished = EV.done, started_total = EV.n, isPlayingEvent = EV.playing },
        journal_trimmed = P.trimmed or 0, tail_writes = TAIL.writes,
        choices = { found = (function() local o = {} for nm, f in pairs(CH.found) do local ts = {} for _, c in ipairs(f.comps) do ts[#ts + 1] = c.type end o[nm] = { types = ts, fields_now = f.fields, first = f.first } end return o end)(),
            calls = CH.calls, hooks = CH.hooks, field_changes = CH.changes, types = CH.types },
        movies = { playing = MV.on, runs = MV.runs, calls = MV.calls, hooks = MV.hooks, types = MV.types },
        cutscene_actors = CA.events, -- (12.85)
        cutscene_scan = { events = CS.events, timeline_type = CS.tl_info, about = "12.114: a playing timeline is opened (binds, tracks, clip nodes); 12.107: every object under each running scene controller, the scene's timelines (get_/is answers), and how far my own joints turn during the scene" },
        item_box_contents = { opens = BX.opens, open_now = BX.open, last_read = BX.last, changes = BX.changes, types = BX.info, signatures = BX.sigs, raw_at_open = BX.raw_open, raw_at_close = BX.raw_close, menu_answers = BX.menu_answers, errors = BX.errors, last_error = BX.last_error },
        model_collection = { scans = MC.scans, known = MC.n, added = MC.added, last = MC.last, file = MC.FILE },
        car_types = (function()
            if CAR_DUMP == nil and sdk.find_type_definition("app.CarInGarage") then
                CAR_DUMP = {}
                for _, tn in ipairs(CAR_TYPES) do CAR_DUMP[tn] = type_full(tn, tn == "app.CarInGarage" and 520 or 120, tn == "app.CarInGarage" and 400 or 120) end
            end
            return CAR_DUMP
        end)(),
        motion_banks = { passes = MB.passes, errors = MB.errors, last_error = MB.last_error, object_calls_allowed = MB.obj_ok, catalog = MB.catalog, motion_manager = MB.mm },
        mia_walk = { walk_adjust_values = MW.adjust, walking_now = MW.active, legs = MW.legs, set_off_and_stops = MW.events, components = MW.comps, her_types = MW.types, states_seen = MW.seen_states, samples = MW.samples },
        objects_near_me = (function()
            local out = {}
            for _, o in ipairs(NEAR.list) do out[#out + 1] = { name = o.name, components = o.components, child = o.depth == 1 or nil, changes = o.changes, gone_at = o.gone,
                pos = { r1(o.pos.x), r1(o.pos.y), r1(o.pos.z) }, drawn = o.drawn, updating = o.updating } end
            return out
        end)(),
    })
    if not ok then P.errors, P.last_error = P.errors + 1, tostring(err) end
end

re.on_frame(function()
    if not P.on then return end
    local now = os.clock()
    hitch_tick(now)
    local ok, err = pcall(function()
        car_tick(now)
        gimmick_tick(now)
        flags_tick(now)
        vr_probe_tick(now)
        eyes_tick(now)
        itembox_tick(now)
        near_tick(now)
        targets_tick(now)
        events_tick(now)
        tail_tick(now)
        motion_banks_tick(now)
        mia_tick(now)
        itembox_contents_tick(now)
        pcall(P.cutscene_actors_tick, now) -- (12.85)
        pcall(P.cutscene_scan_tick, now) -- (12.107)
        movies_tick(now)
        choices_tick(now)
        models_tick(now)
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
    if imgui.button("Watch the state machines within 30 m of me") then pcall(gimmick_scan, player_pos(), 30, "me") save() end
    do -- (12.75)
        local ch, v = imgui.checkbox("Automatically watch every state machine near me (enemies too, every 3 s; heavier)", GW.auto)
        if ch then GW.auto = v note("auto state machine watch " .. (v and "ON" or "off")) end
    end
    if imgui.button("VR and IK: the game's IK types, my hand IK, my joints twice (wave your controllers)") then pcall(vr_probe_start) save() end
    if imgui.button("Item box: look (the boxes, the game's item-box types) and watch the menus") then pcall(itembox_look) save() end
    if imgui.button("Objects near me: list everything within 10 m and watch it for 3 minutes (crates, props, crows, scripted objects)") then pcall(near_look) save() end
    if imgui.button("Collect the character models in view now [F11] (re7mp/models.json)") then pcall(mc_collect, "button") end
    imgui.text("    models: " .. tostring(MC.last))
    if imgui.button("Interaction trace: for 60 s, which of the game's checks run before a prompt and a use (stand by a door or item, then use it)") then pcall(it_start) save() end
    imgui.text(string.format("jack eyes: %s   item box: %s   objects near me: %d%s", EYE.passes > 0 and (EYE.passes .. " readings") or "no boathouse Jack here",
        IB.on and "watching the menus" or "not looked", #NEAR.list, NEAR.until_at and " (watching)" or ""))
    local cf, vf = imgui.checkbox("Story flags (every flag the game keeps; off if your frame rate drops)", FL.on)
    if cf then FL.on = vf note(vf and "story flags switched on" or "story flags switched off") end
    imgui.text(string.format("car: %s   fight state: %s   animation: %s   top speed %.1f m/s", CAR.comp and "here" or "not here", tostring(CAR.state), tostring(CAR.motion), CAR.max_speed))
    imgui.text(string.format("story flags: %s   changed so far: %d   gimmick machines watched: %d   hitches: %d", FL.status, FL.n_changed, #GW.list, HT.n))
    local n = 0
    for _ in pairs(P.roots) do n = n + 1 end
    imgui.text(string.format("enemies in the scene: %d   journal lines: %d   errors: %d", n, #P.journal, P.errors))
    for i = math.max(1, #P.journal - 8), #P.journal do imgui.text(P.journal[i]) end
    imgui.tree_pop()
end)

note("probe started")


-- ============================================================================================================================================
-- (12.157, 17 Dec, the owner: "offload any probes from the main re7mp script to the re7mp probe") THE RESEARCH TOOLS OF re7mp.lua: traces, dumps, scans, the recorder, the wall and model
-- probes, Mia's AI, the attack study, the motion bank and gimmick looks. They need the co-op script's own state, so they attach to it (the global re7mp_api) on the first frame it is
-- there, and show up in ITS menu under Developer tools. Without re7mp.lua none of this runs. Unlike the rest of this file the traces HOOK the game, only after their button is pressed.
-- ============================================================================================================================================
do
local function research(api)
local CFG, FILES, as_text, component_names, dbg, dump_fields, dump_value, each_gameobject, enemy, field_label, fields_of_type, find_enemy_roots, find_health, flags_reason, give, inactive_flags, inventory_items, inventory_object, item_manager, item_of_info, list_elements, method_signature, mgr, player_object, pstat, read_motion, resolve_item_id, say, scene_object, state, tracer, tracer_add =
    api.CFG, api.FILES, api.as_text, api.component_names, api.dbg, api.dump_fields, api.dump_value, api.each_gameobject, api.enemy, api.field_label, api.fields_of_type, api.find_enemy_roots, api.find_health, api.flags_reason, api.give, api.inactive_flags, api.inventory_items, api.inventory_object, api.item_manager, api.item_of_info, api.list_elements, api.method_signature, api.mgr, api.player_object, api.pstat, api.read_motion, api.resolve_item_id, api.say, api.scene_object, api.state, api.tracer, api.tracer_add
local H = api.CFG.apiH

local probe = {
    lines = {},
    type_name = "app.ItemManager",
}
local TRACE_SKIP = {
    set_weapon = true, set_ItemSlotManager = true, set_ItemData = true, itemMegusuriDisp = true,
    getTotalStackNum = true, getItemDataId = true, hasWeaponInQuickslot = true, isDisplayShotGun = true,
    set_ItemBoxData = true,
    -- called every frame (a debug file measured 16000 and 284 calls a second): hooking them only costs frames
    set_eventSetting = true, set_eventRoot = true, findItemDataInternal = true,
    findCombineDataByResultItem = true, findCombineDataBySourceItem = true,
    -- measured in the 9.5 door trace: 13066, 3219, 1250, 588 and 355 calls a second. Hooking them only costs frames.
    set_timelineKickers = true, waitFsmExecuteCheck = true, isMotionJack = true, existNear = true, notifyInKnockArea = true,
}
-- Called hundreds of times a second with the same arguments (the UI flags CanOpenMap, CanOpenInventory ... are set every
-- frame): a call is only logged when its arguments differ from the call before.
local TRACE_CHANGED = { setFsmGlobalBoolValue = true, setFsmGlobalIntValue = true }
-- Object arguments of these types are written out field by field (numbers, flags, text only), so a traced
-- damage call shows how much damage, from which weapon, to which part.
local TRACE_EXPAND = {
    ["app.DamageController.DamageRecord"] = true,
    ["app.Collision.HitController.DamageInfo"] = true,
    ["app.HealthInfo"] = true,
}

local function compact_fields(o, limit)
    local parts = {}
    pcall(function()
        local t = o:get_type_definition()
        while t and #parts < limit do
            local tn = t:get_full_name()
            if tn:find("^System%.") or tn:find("^via%.Component") then break end
            for _, f in ipairs(t:get_fields() or {}) do
                if #parts >= limit then break end
                if not f:is_static() then
                    local ok, v = pcall(function() return o:get_field(f:get_name()) end)
                    if ok and (type(v) == "number" or type(v) == "boolean") then
                        parts[#parts + 1] = field_label(f:get_name()) .. "=" .. tostring(v)
                    elseif ok and type(v) == "string" then
                        parts[#parts + 1] = field_label(f:get_name()) .. "=\"" .. v:sub(1, 30) .. "\""
                    end
                end
            end
            t = t:get_parent_type()
        end
    end)
    return table.concat(parts, " ")
end

-- Reference types are read as objects; value types (numbers, enums, structs) are only shown as raw numbers,
-- because treating a plain number as an object pointer could crash the game.
local function describe_arg(pt, args, idx)
    local ok, text = pcall(function()
        local n = pt.name
        -- args[1] is the thread, args[2] the object, args[3] and args[4] the first two parameters (a float uses up its slot).
        -- Anything after that is not in a register: it reads as garbage (a 1962800054277 where an EaseType should be), and
        -- treating garbage as an object pointer can crash the game, so a late object is never opened.
        local late = idx > 4
        if pt.ref and late then return "<" .. n .. ": not readable>" end
        if pt.ref then
            local o = sdk.to_managed_object(args[idx])
            if o == nil then return "null" end
            if n == "System.String" then
                local ok2, str = pcall(function() return o:call("ToString()") end)
                if ok2 and type(str) == "string" then return "\"" .. str .. "\"" end
                return "<string>"
            end
            if n == "via.GameObject" then
                local ok3, nm = pcall(function() return o:call("get_Name") end)
                if ok3 then return "GameObject(" .. tostring(nm) .. ")" end
            end
            if TRACE_EXPAND[n] then return "<" .. n .. " " .. compact_fields(o, 16) .. ">" end
            return "<" .. n .. ">"
        end
        if n == "System.Boolean" then return tostring(sdk.to_int64(args[idx]) % 256 ~= 0) .. (late and "?" or "") end
        -- floats travel in a floating-point register, not in args: reading them gave garbage (3e27) in the 2026-11 trace
        if n == "System.Single" then return "<float: can't be read in a hook>" end
        local v = sdk.to_int64(args[idx])
        if n == "System.Int32" or n:find("^app%.") then
            v = v % 4294967296
            if v >= 2147483648 then v = v - 4294967296 end
        end
        return tostring(v) .. (late and "?" or "") -- a "?" marks a value from past the registers: not trustworthy
    end)
    return ok and text or ("<" .. tostring(pt.name) .. ">") -- can't read it: show its type instead
end

-- The wall probe. The walls work in the main house but not by Ethan's car or in the guest house (your notes 1 and 8), and the
-- test only casts on the two or three layers its calibration found, so a wall on any other layer is invisible to it. This casts
-- 8 horizontal rays of 6 m from where the camera is, on EVERY layer 0 to 31, and keeps for each layer the names it hit (with how
-- many rays, and whether the script counts that name as a wall). Stand next to a wall, a door and the car and press the button;
-- the result is in the debug file (health.occlusion.layer_probe) and in the journal. It changes nothing else.
function state.occ.probe()
    local O = state.occ
    local lp = state.local_pos
    if not O.ready or O.dead then
        O.probe_note = "the ray test is not available (" .. tostring(O.status) .. ")"
        say("walls probe: " .. O.probe_note)
        return
    end
    if not lp then
        O.probe_note = "no camera position yet"
        say("walls probe: " .. O.probe_note)
        return
    end
    local res = { at = { math.floor(lp.x * 100) / 100, math.floor(lp.y * 100) / 100, math.floor(lp.z * 100) / 100 }, layers = {}, rays_per_layer = 8, length = 6,
        layers_in_use = O.layers }
    local lines, y = {}, lp.y - 0.4
    for layer = 0, 31 do
        local hits = {}
        for k = 0, 7 do
            local a = k * math.pi / 4
            O.cast(layer, lp.x, y, lp.z, lp.x + math.cos(a) * 6, y, lp.z + math.sin(a) * 6, O.variant, hits)
        end
        local list = {}
        for nm, c in pairs(hits) do list[#list + 1] = { name = nm, rays = c, counts_as_wall = O.is_wall(nm) } end
        table.sort(list, function(a, b) if a.rays ~= b.rays then return a.rays > b.rays end return a.name < b.name end)
        while #list > 8 do table.remove(list) end
        if #list > 0 then
            res.layers[tostring(layer)] = list
            local parts = {}
            for i = 1, math.min(#list, 4) do parts[#parts + 1] = string.format("%s x%d%s", list[i].name, list[i].rays, list[i].counts_as_wall and "" or " (not a wall)") end
            lines[#lines + 1] = string.format("layer %d%s: %s", layer, (O.layers and (layer == O.layers[1] or layer == O.layers[2] or layer == O.layers[3])) and " [in use]" or "", table.concat(parts, ", "))
        end
    end
    -- The 9.18 file from the trailer house: no layer found the floor by any of the three ways, in three rounds. So the probe also
    -- casts one ray straight down (from 0.2 m above the camera to 4 m below) on every layer by EVERY way, 4 being the scene overload,
    -- and lists for each way the layers that hit anything at all and what (wall or not). "No floor by any way" means this area's
    -- collision is not reachable by these calls at all; a way that finds it is what the next build should use.
    res.floor_by_way = {}
    local floor_any = false
    for way = 1, 4 do
        local per, n_found = {}, 0
        if way == 4 and O.scene_way_dead then
            res.floor_by_way["4"] = "failed: " .. tostring(O.scene_way_error)
        else
            for layer = 0, (way == 3 and 0 or 31) do
                local hits = {}
                local r = O.cast(layer, lp.x, lp.y + 0.2, lp.z, lp.x, lp.y - 4.0, lp.z, way, hits)
                if r == nil and way == 4 then res.floor_by_way["4"] = "failed: " .. tostring(O.scene_way_error) break end
                local names = {}
                for nm in pairs(hits) do names[#names + 1] = nm end
                table.sort(names)
                while #names > 3 do table.remove(names) end
                if #names > 0 or r == true then
                    per[tostring(layer)] = names
                    n_found = n_found + 1
                end
            end
            if res.floor_by_way[tostring(way)] == nil then res.floor_by_way[tostring(way)] = per end
        end
        if n_found > 0 then
            floor_any = true
            local parts = {}
            for layer = 0, 31 do
                local names = per[tostring(layer)]
                if names then parts[#parts + 1] = string.format("%d (%s)", layer, #names > 0 and table.concat(names, ", ") or "unnamed") end
            end
            lines[#lines + 1] = string.format("straight down, way %d: %d layers hit something: %s", way, n_found, table.concat(parts, "; "):sub(1, 220))
        end
    end
    res.floor_found_by_any_way = floor_any
    res.collidables = O.cinfo       -- 9.26: what kind of thing each named collider is (type, flags, shape)
    res.collidable_methods = O.ctypes -- 9.26: the method names of the collider types seen
    O.probe_result = res
    O.probe_note = string.format("probed at (%.1f, %.1f, %.1f): %d lines; %s", lp.x, lp.y, lp.z, #lines,
        floor_any and "something is under your feet for at least one way" or "NOTHING under your feet on any layer by any of the four ways")
    say("walls probe: " .. O.probe_note)
    for _, l in ipairs(lines) do say("walls probe:   " .. l) end
    if #lines == 0 then say("walls probe: nothing within 6 m on any layer (an open place, or the rays do not work here)") end
end

-- Probe: lists a type's methods (with signatures) so the adapter can be extended
----------------------------------------------------------------------------------------------
local PROBE_CANDIDATES = {
    "app.GameManager", "app.SaveDataManager", "app.ItemManager",
    "app.Inventory", "app.Item", "app.ItemData", "app.SupplyBoxData",
    "app.EnemyManager", "app.EventManager", "app.MapManager", "app.GimmickManager",
}
local PROBE_KEYWORDS = { "difficult", "newgame", "new_game", "gamemode", "rank", "startgame", "gamestart" }
local NEW_GAME_METHODS = {
    { "app.GameManager", "newGameRequest" }, { "app.GameManager", "newGameInitParam" },
    { "app.GameManager", "newGameRequest_Chapter7" }, { "app.GameManager", "setGamemode" },
    { "app.GameManager", "set_gameDifficulty" }, { "app.GameManager", "get_gameDifficulty" },
    { "app.SaveDataManager", "newGameInit" },
}

local function probe_add(text)
    probe.lines[#probe.lines + 1] = text
    say(text)
end


local function probe_type(name, list_all, keywords, limit)
    keywords = keywords or PROBE_KEYWORDS
    limit = limit or 80
    local ok, err = pcall(function()
        local td = sdk.find_type_definition(name)
        if not td then
            probe_add(name .. ": not found")
            return
        end
        probe_add(name .. ": found")
        local shown = 0
        for _, m in ipairs(td:get_methods() or {}) do
            local mname = m:get_name()
            local match = list_all
            if not match then
                local low = mname:lower()
                for _, kw in ipairs(keywords) do
                    if low:find(kw, 1, true) then
                        match = true
                        break
                    end
                end
            end
            if match and shown < limit then
                shown = shown + 1
                probe_add("    " .. mname .. method_signature(m))
            end
        end
        if shown == 0 then probe_add("    (no methods matched)") end
    end)
    if not ok then probe_add(name .. ": error " .. tostring(err)) end
end

local function probe_signatures()
    for _, entry in ipairs(NEW_GAME_METHODS) do
        local ok, err = pcall(function()
            local td = sdk.find_type_definition(entry[1])
            local m = td and td:get_method(entry[2])
            probe_add(entry[1] .. "." .. entry[2] .. (m and method_signature(m) or ": not found"))
        end)
        if not ok then probe_add(entry[2] .. ": error " .. tostring(err)) end
    end
end

local function trace_method(type_name, m)
    local mname = m:get_name()
    local ptypes, names = {}, {}
    pcall(function()
        for i, t in ipairs(m:get_param_types() or {}) do
            local okv, isval = pcall(function() return t:is_value_type() end)
            ptypes[i] = { name = t:get_full_name(), ref = okv and isval == false }
            names[i] = ptypes[i].name
        end
    end)
    local is_static = false
    pcall(function() is_static = m:is_static() == true end)
    local key = type_name .. "." .. mname .. "(" .. table.concat(names, ",") .. ")"
    if tracer.hooked[key] then return false, "already" end
    tracer.hooked[key] = true

    local CALL_ORIGINAL = sdk.PreHookResult and sdk.PreHookResult.CALL_ORIGINAL
    local changed_only = TRACE_CHANGED[mname] == true
    local function render(args)
        local parts = {}
        for i, pt in ipairs(ptypes) do parts[i] = describe_arg(pt, args, i + (is_static and 1 or 2)) end
        return parts
    end
    sdk.hook(m, function(args)
        pcall(function()
            if not tracer.enabled then return end
            local now = os.clock()
            local e = tracer.rate[key] or { t = 0, n = 0, dropped = 0, muted = false }
            tracer.rate[key] = e
            if e.muted then return end
            local parts
            if changed_only then -- read the arguments first: only a call that differs from the one before is counted
                if not e.crumbed then
                    e.crumbed = true
                    tracer.crumb("enter", key)
                end
                parts = render(args)
                local shown = table.concat(parts, ", ")
                if shown == e.last_shown then return end
                e.last_shown = shown
            end
            if now - e.t > 1 then
                if e.dropped > 200 then -- fires every frame: say so once and stop logging it
                    e.muted = true
                    tracer_add(type_name .. "." .. mname .. ": fires " .. e.dropped .. "+ times a second, muted")
                    return
                elseif e.dropped > 0 then
                    tracer_add(type_name .. "." .. mname .. ": " .. e.dropped .. " more calls in the last second")
                end
                e.t, e.n, e.dropped = now, 0, 0
            end
            e.n = e.n + 1
            if e.n > 3 then
                e.dropped = e.dropped + 1
                return
            end
            tracer.crumb("enter", key)
            if not e.sig_logged then -- the full signature, once, so unreadable arguments can be identified
                e.sig_logged = true
                tracer_add("signature: " .. key)
            end
            parts = parts or render(args)
            -- which GameObject the call is on (for components: "[on Em3100]"), so a damage call says whom it hit
            local owner = ""
            if not is_static then
                pcall(function()
                    local so = sdk.to_managed_object(args[2])
                    local go = so and so:call("get_GameObject")
                    local nm = go and go:call("get_Name")
                    if type(nm) == "string" then owner = "  [on " .. nm .. "]" end
                end)
                -- plain objects have no GameObject: the health module can still say "this is the player's HealthInfo"
                if owner == "" and tracer.owner_hint then
                    local okh, hint = pcall(tracer.owner_hint, args)
                    if okh and type(hint) == "string" then owner = hint end
                end
            end
            tracer_add(string.format("%s.%s(%s)%s", type_name, mname, table.concat(parts, ", "), owner))
            tracer.crumb("done", key)
        end)
        return CALL_ORIGINAL
    end, function(retval) return retval end)
    return true
end

local function trace_type(type_name, filter, include_getters)
    local ok, err = pcall(function()
        local td = sdk.find_type_definition(type_name)
        if not td then
            tracer_add(type_name .. ": not found")
            return
        end
        local added, skipped, already = 0, 0, 0
        -- filter: one piece of text, or a list of words (a method matches if its name contains any of them)
        -- a word starting with "=" is an exact method name (any other word matches part of a name)
        local words, exact, has_exact = {}, {}, false
        if type(filter) == "table" then
            for _, w in ipairs(filter) do
                if w:sub(1, 1) == "=" then
                    exact[w:sub(2):lower()] = true
                    has_exact = true
                else
                    words[#words + 1] = w:lower()
                end
            end
        elseif filter and filter ~= "" then
            words[1] = filter:lower()
        end
        for _, m in ipairs(td:get_methods() or {}) do
            local name = m:get_name()
            local low = name:lower()
            local wanted = #words == 0 and not has_exact
            if exact[low] then wanted = true end
            for _, w in ipairs(words) do
                if low:find(w, 1, true) then wanted = true break end
            end
            local skip = low:find("update", 1, true) ~= nil or name == ".ctor" or name == ".cctor" or name == "doAwake"
                or low == "doondestroy" or low == "finalize" or low == "dispose" -- objects being taken apart: never touched
                or TRACE_SKIP[name] == true
                or (not include_getters and low:sub(1, 4) == "get_")
                or not wanted
            local hooked, why = false, nil
            if not skip and tracer.hook_count < 600 then
                tracer.crumb("hooking", type_name .. "." .. name)
                hooked, why = trace_method(type_name, m)
            end
            if hooked then
                added = added + 1
                tracer.hook_count = tracer.hook_count + 1
            elseif why == "already" then
                already = already + 1
            else
                skipped = skipped + 1
            end
        end
        tracer_add(string.format("%s: tracing %d new methods (%d were already traced, %d skipped)", type_name, added, already, skipped))
    end)
    if not ok then tracer_add(type_name .. ": error " .. tostring(err)) end
end

local COLLECT_TYPES = {
    "app.GameManager", "app.SaveDataManager", "app.Inventory", "app.Item", "app.ItemData", "app.ItemManager", "app.SupplyBoxData",
    "app.EnemyManager", "app.EventManager", "app.PlayerManager", "app.CharacterManager", "app.MapManager",
}

local function pinned(fn)
    dbg.pin = true
    local ok, err = pcall(fn)
    dbg.pin = false
    if not ok then say("collector error: " .. tostring(err)) end
end

local function collect_info()
    pinned(function()
        probe.lines = {}
        say("=== collect: new-game method signatures ===")
        probe_signatures()
        for _, n in ipairs(COLLECT_TYPES) do
            say("=== collect: " .. n .. " ===")
            probe_type(n, true, nil, 250)
        end
        say("=== collect: done ===")
    end)
end

-- Lists GameObjects that look like enemies (a component type containing "enemy" or starting with app.Em, or a
-- name like em1234), then every component type present in the scene with a count. The second list shows what
-- the game calls its characters even if the first guess misses.
local function scan_enemies()
    pinned(function()
        say("=== enemy scan ===")
        local found, seen = 0, 0
        local census = {}
        local ok, err = pcall(each_gameobject, function(go, path)
            seen = seen + 1
            local name_hit = path:lower():find("/em%d%d%d%d") ~= nil
            local okc, comps = pcall(component_names, go)
            local comp_hit = false
            if okc then
                for _, c in ipairs(comps) do
                    census[c] = (census[c] or 0) + 1
                    local low = c:lower()
                    if low:find("enemy", 1, true) or low:find("^app%.em") then comp_hit = true end
                end
            end
            if (name_hit or comp_hit) and found < 80 then
                found = found + 1
                local pos = ""
                pcall(function()
                    local p = go:call("get_Transform"):call("get_Position")
                    pos = string.format("  at %.1f, %.1f, %.1f", p.x, p.y, p.z)
                end)
                say(path .. "  [" .. (okc and table.concat(comps, ", ") or "?") .. "]" .. pos)
            end
        end, 20000)
        if not ok then say("enemy scan error: " .. tostring(err)) end
        say(string.format("=== enemy scan done: %d candidates among %d objects ===", found, seen))
        say("=== component types in the scene (name x count) ===")
        local names = {}
        for n in pairs(census) do names[#names + 1] = n end
        table.sort(names)
        for _, n in ipairs(names) do
            if n:find("^app%.") then say(n .. " x" .. census[n]) end
        end
        say("=== component census done ===")
    end)
end


function CFG.mprobe.words()
    local out = {}
    for w in tostring(CFG.mprobe.filter or ""):lower():gmatch("[^;,%s]+") do out[#out + 1] = w end
    return out
end

-- (10.27) The cheaper walk the scan uses. The 10.26 file has the scan at 105 to 180 ms every 20 s (5,165 objects), with 70 to 90 ms more lost in the next frame, and these are
-- the 71 of the 73 gaps over 100 ms in that file. each_gameobject made a path string for every object and `matches` lower-cased the WHOLE path again for each one, then, for
-- the two short words ("pl", "em"), built a pattern and tried every part of the path. A name decides a match on its own and a match is inherited by everything under it (the path
-- is the parents' names plus its own, the words never contain "/"), so this reads each object's OWN name once, lower-cases only that, makes the path text only for an object that
-- matched (from a list of the names on the way down) and makes no closure per object. The same objects are visited (8 levels, `max_nodes`), the same ones match.
function CFG.mprobe.compile(words)
    local short, long = {}, {}
    for _, w in ipairs(words) do
        if #w <= 2 then short[#short + 1] = "^" .. (w:gsub("%p", "%%%0")) .. "%d" else long[#long + 1] = w end
    end
    return { short = short, long = long }
end

-- Does this one name (lower case) match? The short words must start a part of the name (split at "/", as the old path was) and be followed by a digit.
function CFG.mprobe.name_hit(cw, low)
    for _, w in ipairs(cw.long) do
        if low:find(w, 1, true) then return true end
    end
    if #cw.short > 0 then
        for seg in low:gmatch("[^/]+") do
            for _, pat in ipairs(cw.short) do
                if seg:find(pat) then return true end
            end
        end
    end
    return false
end

-- visit(go, name, hit, names, depth) for every object that has a GameObject: `hit` is true when the name, or the name of any parent, matched; the path of the object is
-- "/" .. table.concat(names, "/", 1, depth + 1). Returns how many objects were looked at.
function CFG.mprobe.walk(cw, visit, max_nodes)
    local scene = scene_object()
    if not scene then return 0 end
    local MP = CFG.mprobe
    local count = 0
    local names = {}
    local function walk(xf, depth, inherited)
        while xf and count < max_nodes do
            count = count + 1
            local go = xf:call("get_GameObject")
            local name = "?"
            if go then
                local okn, n = pcall(go.call, go, "get_Name")
                if okn and n ~= nil then name = tostring(n) end
            end
            names[depth + 1] = name
            local hit = inherited or MP.name_hit(cw, name:lower())
            if go and visit(go, name, hit, names, depth) then return true end
            if depth < 8 then
                local child = xf:call("get_Child")
                if child and walk(child, depth + 1, hit) then return true end
            end
            xf = xf:call("get_Next")
        end
        return false
    end
    walk(scene:call("get_FirstTransform"), 0, false)
    return count
end

-- Does an object match the words? A word of one or two letters ("pl", "em") must start the name of the object or of a parent and be
-- followed by a digit (Pl0000_Chapter1, Em2000), or every "Plants" and "Emitter" in the scene would match; a longer word ("mia",
-- "ethan") matches anywhere in the names.
function CFG.mprobe.matches(words, path, name)
    local low = (tostring(path) .. "/" .. tostring(name)):lower()
    for _, w in ipairs(words) do
        if #w <= 2 then
            local pat = "^" .. (w:gsub("%p", "%%%0")) .. "%d"
            for seg in low:gmatch("[^/]+") do
                if seg:find(pat) then return true end
            end
        elseif low:find(w, 1, true) then
            return true
        end
    end
    return false
end

-- The joints written out: names ("name<parent") and, parallel to them, where each joint is in centimetres relative to the object
-- ("x y z"; "-" when the engine gave no position). At most MAX_JOINTS.
function CFG.mprobe.describe_joints(els, origin)
    local MP = CFG.mprobe
    local names, cm, any = {}, {}, false
    for i, j in ipairs(els) do
        if i > MP.MAX_JOINTS then break end
        local nm = MP.text(MP.try(j, { "get_Name", "getName" })) or "?"
        local par = MP.try(j, { "get_Parent", "getParent" })
        local pn = par and MP.text(MP.try(par, { "get_Name", "getName" })) or nil
        names[#names + 1] = pn and (nm .. "<" .. pn) or nm
        local where = "-"
        pcall(function()
            local p = MP.try(j, { "get_Position", "getPosition" })
            if p and origin and type(p.x) == "number" then
                where = string.format("%d %d %d", math.floor((p.x - origin.x) * 100 + 0.5), math.floor((p.y - origin.y) * 100 + 0.5),
                    math.floor((p.z - origin.z) * 100 + 0.5))
                any = true
            end
        end)
        cm[#cm + 1] = where
    end
    return names, any and cm or nil
end

function CFG.mprobe.scan()
    local MP = CFG.mprobe
    local words = MP.words()
    local lp = state.local_pos
    local res = { filter = MP.filter, characters_only = MP.characters_only, build = CFG.BUILD, found = {}, mesh_counts = {},
        scanned = 0, matched = 0, left_out = 0, repeated = 0, unreadable = 0, errors = 0, at_s = math.floor(os.clock()) }
    MP.last_at = os.clock()
    local per_mesh = {}
    local cw = MP.compile(words)
    local ok, err = pcall(MP.walk, cw, function(go, name, hit, names, depth) -- (10.27: the cheaper walk, see CFG.mprobe.walk; it used each_gameobject and MP.matches on the whole path)
        res.scanned = res.scanned + 1
        if not hit then return false end
        if res.matched >= MP.MAX_MATCHED then return false end
        local path = "/" .. table.concat(names, "/", 1, depth + 1)
        local okc, comps = pcall(component_names, go)
        local mesh_comp
        if okc then
            for _, cn in ipairs(comps) do
                if cn == "render.Mesh" then mesh_comp = true end
            end
        end
        if not mesh_comp then return false end -- only things that are drawn with a mesh: not triggers, sensors or logic objects
        res.matched = res.matched + 1
        local e = { name = name, path = path:sub(1, 160), components = comps }
        pcall(function()
            local mc = go:call("getComponent(System.Type)", sdk.typeof("via.render.Mesh"))
            if mc then
                local mres, via = MP.try(mc, { "getMesh", "get_Mesh", "get_MeshResource" })
                e.mesh = MP.text(mres)
                e.mesh_call = via
                if mres == nil then e.mesh_note = "no mesh resource from getMesh / get_Mesh" end
                local mats = MP.try(mc, { "get_MaterialNum", "getMaterialNum" })
                if type(mats) == "number" then e.materials = mats end
                -- (9.31) the material file too: the loader by path (CFG.load) has to guess it from the mesh's name until a real one is seen
                local okm, mdf = pcall(function() return MP.text((MP.try(mc, { "get_Material", "getMaterial" }))) end)
                if okm and type(mdf) == "string" and mdf ~= "" then e.mdf = mdf:sub(1, 160) end
                local drawn = MP.try(mc, { "get_DrawDefault", "get_Enabled" })
                if drawn ~= nil then e.enabled = drawn == true end
            end
        end)
        -- plants, props and the like: their mesh is not under Character/ (a mesh we cannot read is kept, up to ten of them)
        local is_char = (e.mesh or ""):lower():find("character/", 1, true) ~= nil
        if e.mesh == nil then
            res.unreadable = res.unreadable + 1
            if res.unreadable > 10 then res.left_out = res.left_out + 1 return false end
        elseif MP.characters_only and not is_char then
            res.left_out = res.left_out + 1
            return false
        end
        local key = e.mesh or ("?" .. name)
        res.mesh_counts[key] = (res.mesh_counts[key] or 0) + 1
        per_mesh[key] = (per_mesh[key] or 0) + 1
        if per_mesh[key] > MP.PER_MESH then res.repeated = res.repeated + 1 return false end
        if #res.found >= MP.MAX_FOUND then res.left_out = res.left_out + 1 return false end
        pcall(function()
            local xf = go:call("get_Transform")
            local p = xf:call("get_Position")
            e.pos = { math.floor(p.x * 100 + 0.5) / 100, math.floor(p.y * 100 + 0.5) / 100, math.floor(p.z * 100 + 0.5) / 100 }
            if lp then e.dist = math.floor(math.sqrt((p.x - lp.x) ^ 2 + (p.y - lp.y) ^ 2 + (p.z - lp.z) ^ 2) * 10 + 0.5) / 10 end
            e.origin = { x = p.x, y = p.y, z = p.z }
            local els, note = MP.joint_els(xf)
            e.els = els
            e.joint_count = els and #els or nil
            e.joint_note = note
        end)
        res.found[#res.found + 1] = e
        return false
    end, 20000)
    if not ok then res.errors = res.errors + 1 res.error = tostring(err):sub(1, 160) end
    res.scan_capped = res.scanned >= 20000
    table.sort(res.found, function(a, b)
        local da, db = a.dist or 1e9, b.dist or 1e9
        if da ~= db then return da < db end
        return a.name < b.name
    end)
    -- The whole joint list goes to: the player's own model first (Character/Player, nearest first), then the big character models
    -- (at least BIG_MODEL joints), one per mesh file, up to LISTS; when there is none of those, the three nearest.
    local chosen, seen = {}, {}
    local function consider(limit, pred)
        for _, e in ipairs(res.found) do
            if #chosen >= limit then return end
            local key = e.mesh or e.name
            if e.els and not seen[key] and pred(e) then
                seen[key] = true
                chosen[#chosen + 1] = e
            end
        end
    end
    consider(MP.LISTS, function(e) return (e.mesh or ""):lower():find("character/player", 1, true) ~= nil end)
    consider(MP.LISTS, function(e) return (e.mesh or ""):lower():find("character/", 1, true) ~= nil and (e.joint_count or 0) >= MP.BIG_MODEL end)
    consider(MP.LISTS_PLAIN, function() return true end)
    for _, e in ipairs(chosen) do
        local okj, names, cm = pcall(MP.describe_joints, e.els, e.origin)
        if okj then e.joint_list, e.joint_cm = names, cm else e.joint_note = "joint list failed: " .. tostring(names):sub(1, 80) end
    end
    for _, e in ipairs(res.found) do e.els, e.origin = nil, nil end
    MP.result = res
    MP.status = string.format("Scanned %d objects: %d with a mesh matched \"%s\"; %d shown (%d with the whole joint list)%s%s.",
        res.scanned, res.matched, MP.filter, #res.found, #chosen,
        res.left_out > 0 and string.format(", %d left out%s", res.left_out, MP.characters_only and " (their mesh is not under Character/)" or "") or "",
        res.repeated > 0 and string.format(", %d repeats of the same mesh only counted", res.repeated) or "")
    if not MP.quiet then say("model probe: " .. MP.status .. (res.error and (" (stopped: " .. res.error .. ")") or "")) end
    for i, e in ipairs(res.found) do
        if i <= 25 and not MP.quiet then
            say(string.format("model probe: %s | mesh %s | %s joints | %s m | %s", e.name, tostring(e.mesh), tostring(e.joint_count or "?"),
                tostring(e.dist or "?"), e.path or "?"))
        end
    end
end

-- The newest cutscene id the story hook has seen in the last three minutes (it only knows them while "Story sync" is on).
function CFG.mprobe.cutscene_note()
    local best, at
    for id, t in pairs(CFG.story and CFG.story.recent or {}) do
        if type(t) == "number" and (not at or t > at) then best, at = id, t end
    end
    if best and os.clock() - at < 180 then return string.format("cutscene %s (%.0f s ago)", best, os.clock() - at) end
    return nil
end

function CFG.mprobe.save()
    local MP = CFG.mprobe
    local list = {}
    for _, c in pairs(MP.collected) do list[#list + 1] = c end
    table.sort(list, function(a, b) return tostring(a.mesh or (a.names and a.names[1]) or "") < tostring(b.mesh or (b.names and b.names[1]) or "") end)
    local ok, err = pcall(json.dump_file, FILES.path("models"), { build = CFG.BUILD, count = #list, models = list,
        about = "re7mp: every model the Model collection has seen; send this file" })
    MP.stats.saved = ok == true
    MP.stats.save_error = (not ok) and tostring(err):sub(1, 100) or nil
end

-- Adds what a scan found. Returns how many models were new.
function CFG.mprobe.merge(res)
    local MP = CFG.mprobe
    local now_s = os.time and os.time() or math.floor(os.clock())
    local tags = {}
    if MP.note ~= "" then tags[#tags + 1] = MP.note end
    local cs = MP.cutscene_note()
    if cs then tags[#tags + 1] = cs end
    local tag = table.concat(tags, "; "):sub(1, 120)
    local lists = 0
    for _, c in pairs(MP.collected) do if c.joint_list then lists = lists + 1 end end
    local added = 0
    for _, e in ipairs(res.found) do
        local key = e.mesh or ("?" .. e.name)
        local c = MP.collected[key]
        if e.mesh == nil then
            MP.stats.no_mesh = MP.stats.no_mesh + 1 -- (9.28) no mesh file: a collider or a marker, not a model
        elseif c == nil and MP.collected_n >= MP.COLLECT_MAX then
            MP.stats.dropped = MP.stats.dropped + 1
        else
            if c == nil then
                c = { mesh = e.mesh, path = e.path, names = {}, notes = {}, joints = e.joint_count, materials = e.materials, seen = 0, first_s = now_s }
                MP.collected[key] = c
                MP.collected_n = MP.collected_n + 1
                added = added + 1
            end
            c.seen = c.seen + 1
            c.last_s = now_s
            if e.mdf and not c.mdf then c.mdf = e.mdf end
            if e.dist and (not c.nearest or e.dist < c.nearest) then c.nearest = e.dist end
            local have = false
            for _, nm in ipairs(c.names) do if nm == e.name then have = true end end
            if not have and #c.names < MP.NAMES_PER then c.names[#c.names + 1] = e.name end
            have = false
            for _, nt in ipairs(c.notes) do if nt == tag then have = true end end
            if tag ~= "" and not have and #c.notes < MP.NOTES_PER then c.notes[#c.notes + 1] = tag end
            if e.joint_list and not c.joint_list and lists < MP.COLLECT_LISTS then
                c.joint_list, c.joint_cm = e.joint_list, e.joint_cm
                lists = lists + 1
            end
        end
    end
    return added
end

-- Lists the engine's methods for making, copying, posing and drawing a mesh object (read-only): health.model_types.
function CFG.mprobe.dump_types()
    local MP = CFG.mprobe
    local lines, total = {}, 0
    for _, spec in ipairs(MP.TYPES) do
        local name, words, limit = spec[1], spec[2], spec[3] or 60
        local ok, err = pcall(function()
            local td = sdk.find_type_definition(name)
            if not td then lines[#lines + 1] = name .. ": not found" return end
            local found = {}
            for _, m in ipairs(td:get_methods() or {}) do found[#found + 1] = m end
            table.sort(found, function(a, b) return tostring(a:get_name()) < tostring(b:get_name()) end)
            lines[#lines + 1] = name .. ":"
            local shown = 0
            for _, m in ipairs(found) do
                local mname = tostring(m:get_name())
                local hit = words == nil
                if not hit then
                    local low = mname:lower()
                    for _, w in ipairs(words) do
                        if low:find(w, 1, true) then hit = true break end
                    end
                end
                if hit and shown < limit and total < MP.MAX_TYPE_LINES then
                    shown = shown + 1
                    total = total + 1
                    lines[#lines + 1] = "    " .. mname .. method_signature(m)
                end
            end
            lines[#lines + 1] = string.format("    (%d of %d methods shown)", shown, #found)
        end)
        if not ok then lines[#lines + 1] = name .. ": error " .. tostring(err):sub(1, 100) end
    end
    MP.types = { build = CFG.BUILD, at_s = math.floor(os.clock()), lines = lines }
    MP.types_status = string.format("Listed %d methods of %d types (in the debug file as health.model_types).", total, #MP.TYPES)
    say("model probe: " .. MP.types_status)
end

-- What the game says about this item name, once a minute at most, into the debug file: is the name known, what does its item
-- data hold (maybe the prefab to create it from). Read-only.
function CFG.research.item_probe(id, why)
    local now = os.clock()
    if now - (give.probe_at or -1e9) < 60 then return end
    give.probe_at = now
    local im = item_manager()
    if not im then return end
    say("give probe (" .. tostring(why) .. "): item " .. id)
    for i, c in ipairs(mgr.im_candidates(true)) do -- every copy of the manager the game has, and what each one knows
        local okf, d = pcall(function() return c.obj:call("findItemData", id) end)
        local okn, names = pcall(function() return c.obj:call("get_ItemDataIDNames") end)
        local cnt = okn and names ~= nil and #list_elements(names) or nil
        say(string.format("    give probe: copy %d, %s%s: findItemData -> %s, name list -> %s", i, c.how, c.obj == im and " (in use)" or "",
            okf and (d ~= nil and "an item" or "nil") or "error", cnt and (cnt .. " names") or "nil"))
    end
    local function try(label, f)
        local ok, v = pcall(f)
        say("    give probe: " .. label .. ": " .. (ok and (as_text(v) or tostring(v)) or ("error " .. tostring(v):sub(1, 80))))
        return ok and v or nil
    end
    local data = try("findItemData", function() return im:call("findItemData", id) end)
    if data ~= nil and type(data) ~= "number" and type(data) ~= "string" then pcall(dump_fields, data, "        ", 24) end
    local names = try("get_ItemDataIDNames", function() return im:call("get_ItemDataIDNames") end)
    if names ~= nil then
        local els = list_elements(names)
        local found, sample = false, {}
        for _, v in ipairs(els) do
            local t = as_text(v) or tostring(v)
            if t == id then found = true end
            if #sample < 12 then sample[#sample + 1] = t end
        end
        say(string.format("    give probe: the game lists %d item names, %s in it; first ones: %s", #els,
            found and ("'" .. id .. "' is") or ("'" .. id .. "' is NOT"), table.concat(sample, ", ")))
    end
end

local ENEMY_DBG = {}
ENEMY_DBG.key_types = {
    "app.Em2000Status", "app.Em3000Status", "app.EnemySave", "app.Em2000Think", "app.Em2000Order",
    "app.Em2000.Em2000DamageController", "app.Em3000.Em3000DamageController", "app.Collision.CalculateDamage",
    "app.EnemySceneSurveillance", "app.EnemyExistZone", "app.AI.MansionAISetController", "app.AI.Em3000MansionAISetInfo",
    "app.AI.MansionAI", "app.AI.AIWorldBlackBoard", "app.EnemyRankManager",
    "app.DamageController", "app.EnemyDamageController", "app.EnemyStatus", "app.Em3100Status", "app.Em3100DamageController",
}
-- Small types whose every method is listed (the health and damage records)
ENEMY_DBG.list_all = { "app.HealthInfo", "app.DamageController.DamageRecord", "app.Collision.HitController.DamageInfo" }
ENEMY_DBG.method_words = { "hp", "damage", "dead", "die", "kill", "life", "health", "alive", "spawn", "set", "create", "active", "hit" }
ENEMY_DBG.dump_components = {
    "^app%.Em%d+Status$", "^app%.EnemySave$", "^app%.Em%d+Think$", "^app%.Em%d+Order$", "^app%.Em%d+%.Em%d+DamageController$",
    "^app%.EnemyRankManager$", "^app%.Humanoid$", "^app%.MovementController$",
}

local function enemy_details()
    pinned(function()
        say("=== enemy details ===")
        local ok, roots = pcall(find_enemy_roots)
        if not ok then
            say("enemy details: scan failed: " .. tostring(roots))
            roots = {}
        end
        say(#roots .. " enemy root objects")
        for _, e in ipairs(roots) do
            pcall(function()
                local p = e.xf:call("get_Position")
                say(string.format("-- %s at %.2f, %.2f, %.2f", e.name, p.x, p.y, p.z))
                local bank, motion, frame = read_motion(e)
                say(string.format("   animation layer 0: bank %d, motion %d, frame %.1f", bank, motion, frame))
                if not e.hp_checked then find_health(e) end
                local fl = inactive_flags(e, motion, p)
                say(string.format("   Status component: %s; health read from: %s; looks like: %s",
                    e.status and "yes" or "NO", e.hp_field and ((e.hp_where and (e.hp_where .. ".") or "") .. e.hp_field) or "nothing found",
                    fl == 0 and "a live enemy" or flags_reason(fl)))
                for _, c in ipairs(e.go:call("get_Components"):get_elements()) do
                    local full = c:get_type_definition():get_full_name()
                    for _, pat in ipairs(ENEMY_DBG.dump_components) do
                        if full:find(pat) then
                            say("   component " .. full)
                            dump_fields(c, "      ", 90)
                            if full:find("DamageController$") or full:find("^app%.Em%d+Status$") then
                                for _, hv in ipairs(fields_of_type(c, "app.HealthInfo")) do
                                    say("      HealthInfo object in field " .. hv[1] .. ":")
                                    dump_fields(hv[2], "         ", 40)
                                end
                            end
                            break
                        end
                    end
                end
            end)
        end
        say("=== enemy methods (hp / damage / dead / spawn related) ===")
        for _, n in ipairs(ENEMY_DBG.key_types) do probe_type(n, false, ENEMY_DBG.method_words, 70) end
        for _, n in ipairs(ENEMY_DBG.list_all) do probe_type(n, true, nil, 60) end
        say("=== enemy details done ===")
    end)
end


-- Hooks the damage and health methods of the enemies that exist right now (their own Status / DamageController
-- types, whatever they are called) plus the shared base types, and writes the damage records as text.
local function trace_enemy_damage()
    local names, seen = {}, {}
    local function add(n)
        if not seen[n] then
            seen[n] = true
            names[#names + 1] = n
        end
    end
    for _, n in ipairs({ "app.DamageController", "app.EnemyDamageController", "app.EnemyStatus", "app.HealthInfo",
        "app.Collision.CalculateDamage" }) do
        add(n)
    end
    local ok, roots = pcall(find_enemy_roots)
    for _, r in ipairs(ok and roots or {}) do
        pcall(function()
            for _, c in ipairs(r.go:call("get_Components"):get_elements()) do
                local full = c:get_type_definition():get_full_name()
                if full:find("^app%.Em%d+Status$") or full:find("DamageController$") then add(full) end
            end
        end)
    end
    tracer_add("enemy damage trace: " .. #names .. " types: " .. table.concat(names, ", "))
    for _, n in ipairs(names) do trace_type(n, "", false) end
    tracer_add("now shoot an enemy once, then send the debug file")
end

-- What the game returns for an item's name and count (type and value of every getter I try).
local function dump_item_getters(item, indent)
    local rid, rsrc, rwhy = resolve_item_id(item)
    say(string.format("%sname resolved: %s", indent, rid and (rid .. "  (from " .. tostring(rsrc) .. ")") or ("NO. " .. tostring(rwhy))))
    for _, f in ipairs(fields_of_type(item, "System.String")) do
        say(string.format("%stext field %s = %s", indent, f[1], dump_value(f[2])))
    end
    local okg, go = pcall(function() return item:call("get_GameObject") end)
    if okg and go ~= nil then
        local okn, nm = pcall(function() return go:call("get_Name") end)
        say(string.format("%sGameObject name = %s", indent, okn and dump_value(nm) or "(unreadable)"))
    end
    local oks, sd = pcall(function() return item:call("getItemSaveData") end)
    if oks and sd ~= nil and type(sd) ~= "number" and type(sd) ~= "string" then
        say(indent .. "getItemSaveData -> " .. dump_value(sd))
        dump_fields(sd, indent .. "   ", 20)
    end
    for _, g in ipairs(give.id_getters) do
        if give.callable(item, g) then
            local ok, v = pcall(function() return item:call(g) end)
            say(string.format("%s%s -> %s", indent, g, ok and (type(v) .. " " .. dump_value(v) .. (as_text(v) and (" text=" .. as_text(v)) or "")) or "(no such method / error)"))
        else
            say(string.format("%s%s -> (takes %s argument(s): not called)", indent, g, tostring(give.arity(item, g))))
        end
    end
    for _, g in ipairs(give.count_getters) do
        local ok, v = pcall(function() return item:call(g) end)
        say(string.format("%s%s -> %s", indent, g, ok and (type(v) .. " " .. dump_value(v)) or "(no such method / error)"))
    end
end

-- The inventory list and the item the cursor is on, to learn how items are named and counted.
function CFG.research.dump_item()
    pinned(function()
        say("=== highlighted item ===")
        say(string.format("the pointing hook fired %d times", give.hover_seen or 0))
        local f = give.focus
        if not f then
            say("nothing selected yet: open the inventory and click an item to select it first")
        else
            say(string.format("pointed-at item: id %s, count %d, seen %.1f s ago", tostring(f.id), f.count, os.clock() - f.at))
            dump_item_getters(f.item, "   ")
            dump_fields(f.item, "   ", 60)
        end
        local inv = inventory_object()
        say(inv and "inventory object found" or "inventory object NOT found")
        if inv then
            local okl, list = pcall(function() return inv:get_field("_ItemList") end)
            if okl and list then
                local entries = list_elements(list)
                say(string.format("_ItemList has %d entries", #entries))
                for i, info in ipairs(entries) do
                    if i > 4 then break end
                    say(string.format("   entry %d: %s", i, dump_value(info)))
                    dump_fields(info, "      ", 30)
                    local item = item_of_info(info)
                    say(string.format("   entry %d item: %s", i, item and dump_value(item) or "(no app.Item found in it)"))
                    if item then dump_item_getters(item, "      ") end
                end
                local items, note = inventory_items()
                say(string.format("readable items: %d%s", items and #items or 0, note and (" (" .. note .. ")") or ""))
                for _, it in ipairs(items or {}) do say(string.format("   %s x%d", it.id, it.count)) end
            else
                say("_ItemList not readable")
            end
        end
        say("player object " .. (player_object() and "found" or "NOT found") .. ", item manager "
            .. (item_manager() and "found" or "NOT found"))
        -- the game's inventory screen does not redraw after a give/receive: which methods could refresh it?
        for _, n in ipairs({ "app.InventoryMenu", "app.InventorySystem", "app.InventoryManager" }) do
            probe_type(n, false, { "refresh", "redraw", "setup", "reload", "reset", "rebuild", "create", "open", "list", "item", "dirty", "request" }, 60)
        end
        say("=== highlighted item done ===")
    end)
end

-- Button 8: what the player object has, where health was found, and a trace of the damage / guard / heal / death calls.
function pstat.details()
    pinned(function()
        say("=== player details ===")
        local comps, go = H.player_components()
        if not go then
            say("player object (Pl0000) NOT found: load into the game first")
            return
        end
        local names = {}
        for _, c in ipairs(comps) do names[#names + 1] = c.full end
        say("components on Pl0000: " .. table.concat(names, ", "))
        H.scan()
        if pstat.hi then
            say(string.format("health: %s.%s = %s, maximum %s (field %s)", pstat.where, pstat.field, tostring(H.read_num(pstat.hi, pstat.field)),
                tostring(pstat.max), tostring(pstat.max_field)))
            say("the object that holds it:")
            dump_fields(pstat.hi, "   ", 30)
        else
            say("NO health field found on Pl0000 (looked for an app.HealthInfo field and for health/hp/life numbers)")
        end
        say(string.format("hold-at-1 hook %s, item-use hook %s, object address %s", pstat.hooked and "installed" or "NOT installed",
            pstat.use_hooked and "installed" or "NOT installed", pstat.hi_addr and "readable" or "NOT readable"))
        for _, c in ipairs(comps) do
            if H.PLAYER_DUMP[c.full] then
                say("component " .. c.full .. ":")
                dump_fields(c.obj, "      ", 40)
            end
        end
        for _, c in ipairs(comps) do
            if H.PLAYER_DUMP[c.full] then probe_type(c.full, false, H.PLAYER_WORDS, 70) end
        end
        say("=== player details done ===")
    end)
    -- then trace the calls while you get hit, block, heal and (with a partner) go down
    local comps = H.player_components()
    local present, order = {}, {}
    for _, c in ipairs(comps) do present[c.full] = true end
    for _, n in ipairs(H.PLAYER_FIRST) do
        if present[n] then order[#order + 1] = n end
    end
    for _, c in ipairs(comps) do
        if c.full:find("^app%.Player") then
            local listed = false
            for _, n in ipairs(order) do if n == c.full then listed = true end end
            if not listed then order[#order + 1] = c.full end
        end
    end
    order[#order + 1] = "app.HealthInfo"
    for _, n in ipairs(order) do trace_type(n, H.PLAYER_WORDS, false) end
    trace_type("app.GameManager", { "gameover", "dead", "die", "death", "continue", "retry", "restart", "load", "chapter" }, false)
    tracer_add("player trace: " .. #order .. " types. Now get hit once, hold the block button, use a Herb, then send the debug file")
end

-- A few live instances of the event classes, with their fields, so the ids that identify an event are visible.
H.EVENT_DUMP = { "app.GameEventSetting", "app.GameEventAction", "app.GameEventActionController", "app.TimeLineKicker",
    "app.TimeLineContainer", "app.TriggerInAction", "app.InteractEventAction", "app.DoorEventAction", "app.ChapterJumpData",
    "app.SequenceController" }
H.EVENT_SINGLETONS = { "app.GameEventManager", "app.GameFlowFsmManager", "app.TimeLinePlayStateControlManager",
    "app.ChapterLoadTempManager", "app.SaveDataManager" }
function H.events_dump()
    pinned(function()
        say("=== event objects ===")
        local wanted, count, shown = {}, {}, {}
        for _, n in ipairs(H.EVENT_DUMP) do wanted[n] = true end
        local okw, errw = pcall(each_gameobject, function(go, path)
            local okc, comps = pcall(function() return go:call("get_Components"):get_elements() end)
            if not okc then return end
            for _, c in ipairs(comps) do
                local okt, full = pcall(function() return c:get_type_definition():get_full_name() end)
                if okt and wanted[full] then
                    count[full] = (count[full] or 0) + 1
                    if (shown[full] or 0) < 2 then
                        shown[full] = (shown[full] or 0) + 1
                        say(string.format("%s on %s", full, path))
                        dump_fields(c, "      ", 25)
                    end
                end
            end
        end, 20000)
        if not okw then say("event dump scan error: " .. tostring(errw)) end
        for _, n in ipairs(H.EVENT_DUMP) do say(string.format("%s: %d in the scene", n, count[n] or 0)) end
        for _, n in ipairs(H.EVENT_SINGLETONS) do
            local ok, obj = pcall(sdk.get_managed_singleton, n)
            if ok and obj then
                say(n .. " (singleton):")
                dump_fields(obj, "      ", 40)
            else
                say(n .. ": no singleton")
            end
        end
        say("=== event objects done ===")
    end)
end

-- Button 9: watch cutscene / event / flow classes while you play through one.
function pstat.events_trace()
    H.events_dump()
    for _, n in ipairs(H.EVENT_TYPES) do trace_type(n, H.EVENT_WORDS, false) end
    local extra = {}
    for _, k in ipairs(H.EXTRA_ORDER) do
        if H.extra_on[k] then
            extra[#extra + 1] = k
            for _, t in ipairs(H.EVENT_EXTRAS[k].types) do trace_type(t[1], t[2], false) end
        end
    end
    tracer_add("event trace: " .. #H.EVENT_TYPES .. " types" .. (#extra > 0 and (" + " .. table.concat(extra, ", ")) or "")
        .. ". Now walk into a cutscene, open a door, pick up a key item or load a chapter, then send the debug file")
end

-- The options under button 9 and what the breadcrumb said about the last session.
function pstat.extras_panel()
    for _, k in ipairs(H.EXTRA_ORDER) do
        local c, v = imgui.checkbox("    9+ also trace " .. H.EVENT_EXTRAS[k].label .. "##x" .. k, H.extra_on[k])
        if c then H.extra_on[k] = v end
    end
    imgui.text("    The 9+ options hook more of the game and may crash it: tick ONE, press 9, and tell me what happened.")
    if tracer.previous then imgui.text("    " .. tracer.previous) end
end


do -- the recorder (button 11)
local R = H.rec
R.MAX_KEYS, R.MAX_SUBS, R.MAX_EVENTS, R.PER_KEY_LOG, R.SAMPLE_EVERY = 1600, 40, 900, 6, 0.1
R.PRIM = { ["System.Boolean"] = true, ["System.Int32"] = true, ["System.UInt32"] = true, ["System.Int16"] = true,
    ["System.UInt16"] = true, ["System.Int64"] = true, ["System.UInt64"] = true, ["System.Byte"] = true,
    ["System.SByte"] = true, ["System.Single"] = true, ["System.Double"] = true, ["System.String"] = true }
-- animation getters worth reading (zero arguments, plain return type), and names never to call
R.GETTER_WORDS = { "motion", "frame", "node", "bank", "id", "name", "state", "speed", "blend", "weight", "current", "mode",
    "status", "priority", "loop", "play", "end", "guard", "heal" }
R.GETTER_SKIP = { "instance", "resource", "component", "joint", "transform", "gameobject", "owner", "parent", "child", "handle",
    "pointer", "address", "delegate", "callback" }

R.GUIDED = {
    { key = "prep", secs = 6, quiet = true, text = "Starting. Close this menu (Insert) and stand still in the game." },
    { key = "idle", secs = 4, text = "Stand still. Press nothing." },
    { key = "block1", secs = 4, text = "HOLD the block button now and keep holding it." },
    { key = "rest1", secs = 3, text = "Let go. Stand still." },
    { key = "block2", secs = 4, text = "HOLD the block button again." },
    { key = "rest2", secs = 3, text = "Let go. Stand still." },
    { key = "heal", secs = 45, heal = true, text = "Use a Herb / Chem Fluid now: open the inventory, use it, close it, wait for the animation to end. [F6] = done." },
    { key = "rest3", secs = 3, text = "Last moment: stand still." },
}
-- 9.28: the guided GUN recording. Each step with `vals` collects, for every field, which values it had in that step (after the first
-- second); the analysis then looks for fields whose values while the gun is out / while aiming never occur in the other steps.
R.GUN = {
    { key = "prep", secs = 6, quiet = true, text = "Starting. Close this menu (Insert) and stand still in the game. You need a gun you can aim and fire." },
    { key = "idle", secs = 4, vals = true, text = "Put the gun AWAY (empty hands) and stand still." },
    { key = "gun", secs = 5, vals = true, text = "Take the gun OUT. Do NOT aim. Stand still." },
    { key = "aim1", secs = 5, vals = true, text = "HOLD aim now and keep holding it." },
    { key = "rest1", secs = 4, vals = true, text = "Let go of aim. The gun stays out. Stand still." },
    { key = "aim2", secs = 5, vals = true, text = "HOLD aim again." },
    { key = "rest2", secs = 4, vals = true, text = "Let go of aim. Stand still." },
    { key = "shoot", secs = 40, vals = true, text = "AIM and fire THREE shots, one at a time, then press [F6]." },
    { key = "walk", secs = 6, vals = true, text = "Walk about with the gun out, NOT aiming." },
    { key = "rest3", secs = 3, quiet = true, text = "Last moment: stand still." },
}
R.GUN_POS = {
    gun = { "gun", "aim1", "rest1", "aim2", "rest2", "walk", "shoot" },
    aim = { "aim1", "aim2" },
}
R.GUN_NEG = {
    gun = { "idle" },
    aim = { "idle", "gun", "rest1", "rest2", "walk" },
}
R.GUN_WORDS = {
    gun = { "gun", "weapon", "equip", "hold", "draw", "ready", "arm" },
    aim = { "aim", "ads", "zoom", "reticle", "scope", "sight" },
}
R.FREE = {
    { key = "prep", secs = 6, quiet = true, text = "Starting. Close this menu (Insert) and stand still in the game." },
    { key = "idle", secs = 4, text = "Stand still for a moment (this learns what changes by itself)." },
    { key = "free", secs = 180, text = "Do it now. Press [F6] each time you START (it drops a numbered mark). Stop from the panel." },
}


function R.say(msg)
    local old = dbg.pin
    dbg.pin = true
    say(msg)
    dbg.pin = old
end

function R.fmt(v)
    if type(v) == "number" then
        if v == math.floor(v) and math.abs(v) < 1e9 then return string.format("%d", v) end
        return string.format("%.4g", v)
    elseif type(v) == "string" then
        return '"' .. v:sub(1, 40) .. '"'
    end
    return tostring(v)
end

function R.differs(a, b)
    if type(a) == "number" and type(b) == "number" then return math.abs(a - b) > 1e-4 end
    return a ~= b
end

-- "prim": read the value. "obj": an app.* object whose own plain fields are read too. nil: ignored (arrays, structs, ...).
function R.kind_of(ft)
    if not ft then return nil end
    local tn = ft:get_full_name()
    if R.PRIM[tn] then return "prim" end
    local isenum = false
    pcall(function() isenum = ft:is_a("System.Enum") == true end)
    if not isenum then
        pcall(function()
            local par = ft:get_parent_type()
            isenum = par ~= nil and par:get_full_name() == "System.Enum"
        end)
    end
    if isenum then return "prim" end
    if tn:find("^app%.") and not tn:find("[%[`<]") then
        local okv, isval = pcall(function() return ft:is_value_type() end)
        if okv and isval == false then return "obj" end
        if okv and isval == true then return "val" end -- an enum the checks above did not recognise, or a struct: only numbers / flags are kept
    end
    return nil
end

function R.type_fields(td)
    local tn = td:get_full_name()
    local list = R.field_cache[tn]
    if list then return list end
    tracer.crumb("recorder", "fields of " .. tn)
    list = {}
    pcall(function()
        local t = td
        while t and #list < 140 do
            local n = t:get_full_name()
            if n:find("^System%.") or n:find("^via%.Component") or n:find("^via%.Behavior") then break end
            for _, f in ipairs(t:get_fields() or {}) do
                if not f:is_static() and #list < 140 then
                    local kind = R.kind_of(f:get_type())
                    if kind then list[#list + 1] = { name = f:get_name(), kind = kind } end
                end
            end
            t = t:get_parent_type()
        end
    end)
    R.field_cache[tn] = list
    return list
end

-- Reads the plain fields of obj into cur[key]. `comp` is the component's type name, `parent` the field it was reached through.
function R.read_obj(obj, comp, parent, cur, budget)
    local where = parent and (comp .. "." .. parent) or comp
    if not R.crumbed[where] then
        R.crumbed[where] = true
        tracer.crumb("recorder", "reading " .. where) -- the first read of each object: a crash names it
    end
    local okt, td = pcall(function() return obj:get_type_definition() end)
    if not okt or not td then return end
    for _, f in ipairs(R.type_fields(td)) do
        if budget.n >= R.MAX_KEYS then return end
        local okv, v = pcall(function() return obj:get_field(f.name) end)
        if okv and v ~= nil then
            if f.kind == "prim" or f.kind == "val" then
                if f.kind == "prim" and R.is_obj(v) then v = as_text(v) end
                local tv = type(v)
                if tv == "number" or tv == "boolean" or (tv == "string" and f.kind == "prim") then
                    local key = parent and (comp .. "." .. parent .. "." .. f.name) or (comp .. "." .. f.name)
                    cur[key] = v
                    budget.n = budget.n + 1
                    if not R.meta[key] then R.meta[key] = { comp = comp, path = parent and { parent, f.name } or { f.name } } end
                end
            elseif f.kind == "obj" and not parent and R.is_obj(v) and budget.subs < R.MAX_SUBS then
                budget.subs = budget.subs + 1
                R.read_obj(v, comp, f.name, cur, budget)
            end
        end
    end
end

function R.getter_ok(low)
    for _, w in ipairs(R.GETTER_SKIP) do
        if low:find(w, 1, true) then return false end
    end
    for _, w in ipairs(R.GETTER_WORDS) do
        if low:find(w, 1, true) then return true end
    end
    return false
end

function R.layer_getters(td)
    local tn = td:get_full_name()
    local list = R.getter_cache[tn]
    if list then return list end
    list = {}
    pcall(function()
        for _, m in ipairs(td:get_methods() or {}) do
            local name = m:get_name()
            local low = name:lower()
            if #list < 40 and (low:find("^get") or low:find("^is") or low:find("^has")) and R.getter_ok(low) then
                local params = m:get_param_types() or {}
                local ret = m:get_return_type()
                if #params == 0 and ret and (R.PRIM[ret:get_full_name()] or R.kind_of(ret) == "prim") then list[#list + 1] = name end
            end
        end
    end)
    R.getter_cache[tn] = list
    return list
end

function R.read_getters(obj, prefix, cur)
    local okt, td = pcall(function() return obj:get_type_definition() end)
    if not okt or not td then return end
    local tn = td:get_full_name()
    for _, name in ipairs(R.layer_getters(td)) do
        local id = tn .. "." .. name
        if not R.getter_seen[id] then
            R.getter_seen[id] = true
            tracer.crumb("recorder", id) -- before the first call of each getter: a crash names it
        end
        local ok, v = pcall(function() return obj:call(name) end)
        if ok and v ~= nil then
            if R.is_obj(v) then v = as_text(v) end
            local tv = type(v)
            if tv == "number" or tv == "boolean" or tv == "string" then cur[prefix .. "." .. name] = v end
        end
    end
end

function R.read_motion(m, prefix, cur)
    local okc, cnt = pcall(function() return m:call("getLayerCount") end)
    if not okc or type(cnt) ~= "number" then return end
    for i = 0, math.min(cnt, 8) - 1 do
        local okl, layer = pcall(function() return m:call("getLayer", i) end)
        if okl and R.is_obj(layer) then R.read_getters(layer, prefix .. ".layer" .. i, cur) end
    end
end

function R.refresh_targets(now)
    R.targets_at = now
    local comps = H.player_components()
    local t, motions = {}, {}
    for _, c in ipairs(comps) do
        if c.full:find("^app%.Player") then
            t[#t + 1] = c
        elseif c.full == "via.motion.Motion" then
            motions[#motions + 1] = c.obj
        end
    end
    if #motions == 0 then
        for _, m in ipairs(R.child_motions or {}) do motions[#motions + 1] = m end
    end
    R.targets, R.motions = t, motions
end

-- The animation component may sit on a child object of Pl0000 instead of on Pl0000: look once, when a recording starts.
function R.find_child_motions()
    R.child_motions = {}
    local shown = 0
    pcall(each_gameobject, function(go, path)
        if path:find("/Pl0000", 1, true) and shown < 12 then
            shown = shown + 1
            local okc, names = pcall(component_names, go)
            R.say("   player object: " .. path .. "  [" .. (okc and table.concat(names, ", ") or "?") .. "]")
            pcall(function()
                for _, c in ipairs(go:call("get_Components"):get_elements()) do
                    if c:get_type_definition():get_full_name() == "via.motion.Motion" and #R.child_motions < 3 then
                        R.child_motions[#R.child_motions + 1] = c
                    end
                end
            end)
        end
    end, 20000)
end

function R.sample()
    local cur, budget = {}, { n = 0, subs = 0 }
    for _, c in ipairs(R.targets) do R.read_obj(c.obj, c.full, nil, cur, budget) end
    local nplain = budget.n
    for i, m in ipairs(R.motions) do R.read_motion(m, "motion" .. i, cur) end
    return cur, nplain
end

function R.begin_step(i, now)
    R.close_phase(now)
    R.step = i
    local st = R.steps[i]
    R.step_end = now + st.secs
    local hc = enemy.hit.hook.counts
    R.ph = { key = st.key, t0 = now, keys = {}, quiet = st.quiet, heal = st.heal, vals = st.vals and {} or nil,
        shot0 = (hc.shoot or 0) + (hc.shootStart or 0) }
    R.say(string.format("--- step %d/%d  %s: %s", i, #R.steps, st.key, st.text))
end

function R.close_phase(now)
    local ph = R.ph
    if not ph then return end
    ph.t1 = now
    do
        local hc = enemy.hit.hook.counts
        ph.shot_calls = (hc.shoot or 0) + (hc.shootStart or 0) - (ph.shot0 or 0)
    end
    R.phases[#R.phases + 1] = ph
    R.ph = nil
    if ph.key == "idle" then -- whatever changed by itself while you stood still is noise from here on
        local names = {}
        for key, rec in pairs(ph.keys) do
            if rec.n >= 2 then
                R.muted[key] = true
                R.muted_n = R.muted_n + 1
                names[#names + 1] = key
            end
        end
        table.sort(names)
        R.say(string.format("   idle: %d fields change by themselves and are ignored from now on%s", #names,
            #names > 0 and (": " .. table.concat(names, ", ", 1, math.min(#names, 25)) .. (#names > 25 and ", ..." or "")) or ""))
    elseif not ph.quiet then
        local busy = {}
        for key, rec in pairs(ph.keys) do
            if rec.n > R.PER_KEY_LOG and not R.muted[key] then busy[#busy + 1] = { key, rec } end
        end
        table.sort(busy, function(a, b) return a[1] < b[1] end)
        for i = 1, math.min(#busy, 20) do
            local key, rec = busy[i][1], busy[i][2]
            R.say(string.format("   %s changed %d times in total: %s -> %s", key, rec.n, R.fmt(rec.first_from), R.fmt(rec.last)))
        end
    end
end

function R.on_change(now, key, pv, v)
    local ph = R.ph
    if not ph or R.muted[key] then return end
    local rec = ph.keys[key]
    if not rec then
        rec = { n = 0, first_from = pv, first_to = v, last = v, t_first = now - ph.t0 }
        ph.keys[key] = rec
    end
    rec.n = rec.n + 1
    rec.last = v
    rec.t_last = now - ph.t0
    if ph.quiet or ph.key == "idle" then return end
    if rec.n <= R.PER_KEY_LOG and R.events < R.MAX_EVENTS then
        R.events = R.events + 1
        R.say(string.format("  +%.2f s  %s : %s -> %s", now - ph.t0, key, R.fmt(pv), R.fmt(v)))
        if R.events == R.MAX_EVENTS then R.say("  (too many changes: no more are listed, the summaries at the end of each step still count them)") end
    end
end

function R.mark(now)
    R.marks = R.marks + 1
    R.say(string.format("  MARK %d at +%.2f s of step %s", R.marks, R.ph and (now - R.ph.t0) or 0, R.ph and R.ph.key or "?"))
end

function R.key_pressed(now)
    if not R.on then return end
    R.mark(now)
    if R.mode ~= "free" or R.steps[R.step].key == "prep" or R.steps[R.step].key == "idle" then
        if R.step < #R.steps then R.begin_step(R.step + 1, now) else R.stop("finished") end
    end
end

function R.start(mode)
    if R.on then return end
    R.report = {}
    local now = os.clock()
    if not player_object() then
        R.report = { "Load into the game first: your player object (Pl0000) was not found." }
        say("recorder: " .. R.report[1])
        return
    end
    R.on, R.mode = true, mode
    R.steps = mode == "free" and R.FREE or (mode == "gun" and R.GUN or R.GUIDED)
    R.prev, R.last_n, R.last_sample = nil, 0, -10
    R.muted, R.muted_n, R.phases, R.events, R.marks, R.samples = {}, 0, {}, 0, 0, 0
    R.ph, R.step = nil, 0
    R.say("=== recorder started (" .. mode .. ") ===")
    tracer.crumb("recorder", "start")
    R.find_child_motions()
    R.refresh_targets(now)
    local names = {}
    for _, c in ipairs(R.targets) do names[#names + 1] = c.full end
    R.say(string.format("   reading %d components: %s", #R.targets, table.concat(names, ", ")))
    R.say(string.format("   animation components found: %d", #R.motions))
    for i, m in ipairs(R.motions) do
        pcall(function()
            local okc, cnt = pcall(function() return m:call("getLayerCount") end)
            R.say(string.format("   motion%d: %s, getLayerCount -> %s", i, m:get_type_definition():get_full_name(), okc and tostring(cnt) or "failed"))
            if okc and type(cnt) == "number" and cnt > 0 then
                local layer = m:call("getLayer", 0)
                if R.is_obj(layer) then
                    local ln = layer:get_type_definition():get_full_name()
                    R.say("   layer type: " .. ln .. ", getters read: " .. table.concat(R.layer_getters(layer:get_type_definition()), ", "))
                    dbg.pin = true
                    probe_type(ln, false, { "frame", "motion", "node", "bank", "speed", "blend", "weight", "state" }, 60)
                    dbg.pin = false
                end
            end
        end)
        dbg.pin = true
        probe_type("via.motion.Motion", false, { "layer", "node", "motion", "bank" }, 50)
        dbg.pin = false
    end
    R.begin_step(1, now)
end

-- The report: block candidates, then what happened while healing.
function R.analyse()
    local lines = {}
    local function add(t) lines[#lines + 1] = t end
    local by = {}
    for _, p in ipairs(R.phases) do by[p.key] = p end
    add(string.format("recorder: %d samples, %d fields tracked, %d ignored as noise, %d changes listed", R.samples, R.last_n, R.muted_n, R.events))

    local b1, b2, r1, r2 = by.block1, by.block2, by.rest1, by.rest2
    if b1 and b2 and r1 and r2 then
        local cands = {}
        for key, a in pairs(b1.keys) do
            local b, ra, rb = b2.keys[key], r1.keys[key], r2.keys[key]
            local meta = R.meta[key]
            if b and ra and rb and meta and a.last ~= a.first_from and a.first_from == b.first_from and a.last == b.last
                and ra.last == a.first_from and rb.last == a.first_from then
                local kind = type(a.last) == "boolean" and 3
                    or ((type(a.last) == "number" and a.last == math.floor(a.last) and math.abs(a.last - a.first_from) <= 16) and 2)
                    or (type(a.last) == "string" and 2) or 0
                if kind > 0 then
                    -- a field that ALSO flips to the same value while healing is not a block signal (isBothHands was one)
                    local hk = by.heal and by.heal.keys[key]
                    local heal_too = hk ~= nil and (hk.first_to == a.last or hk.last == a.last)
                    cands[#cands + 1] = { key = key, off = a.first_from, on = a.last, kind = kind, heal_too = heal_too,
                        changes = a.n + b.n + ra.n + rb.n, meta = meta }
                end
            end
        end
        table.sort(cands, function(x, y)
            if x.heal_too ~= y.heal_too then return not x.heal_too end
            local sx, sy = x.kind * 10 - x.changes, y.kind * 10 - y.changes
            if sx ~= sy then return sx > sy end
            return x.key < y.key
        end)
        if #cands == 0 then
            add("BLOCK: no field switched on in both holds and back off after. Did the block really happen both times?")
            add("   (the lines above show what did change; send me the debug file)")
        else
            add("BLOCK candidates (on in both holds, off after, still while idle):")
            for i = 1, math.min(#cands, 10) do
                local c = cands[i]
                add(string.format("   %d. %s : %s -> %s  (%d changes)%s", i, c.key, R.fmt(c.off), R.fmt(c.on), c.changes,
                    c.heal_too and "  [also does this while healing: not a block signal]" or ""))
            end
            local best = cands[1]
            -- 9.8: the stand-in's block pose uses the built-in signal (see H.POSE). The best candidate is kept for the panel's
            -- checkbox as an EXTRA signal, never switched on by itself.
            R.signal = { comp = best.meta.comp, path = best.meta.path, on = best.on, off = best.off, text = best.key }
            R.use_signal = false
            add("The block pose uses the built-in signal (IsGuardCancelAccepted). #1 is only kept as an optional extra: tick it in the panel to add it.")
        end
    else
        add("BLOCK: the guided steps were not all done, so no block signal was worked out.")
    end

    -- the built-in signals checked against what you really did (so a different game version or setup shows up here)
    local function share(p)
        local pc = p and p.pose
        if not pc or pc.n == 0 then return nil, 0 end
        return pc.g, pc.n
    end
    do
        local g1, n1 = share(by.block1)
        local g2, n2 = share(by.block2)
        local gr1, nr1 = share(by.rest1)
        local gr2, nr2 = share(by.rest2)
        local gi, ni = share(by.idle)
        if n1 > 0 or n2 > 0 then
            local rest_on = (gr1 or 0) + (gr2 or 0)
            local ok = (g1 or 0) >= 3 and (g2 or 0) >= 3 and rest_on <= 16 and (gi or 0) == 0
            add(string.format("BUILT-IN BLOCK SIGNAL (%s): on in %d/%d readings of block 1, %d/%d of block 2; on in %d/%d while resting, %d/%d while idle: %s",
                H.POSE.guard_src, g1 or 0, n1, g2 or 0, n2, rest_on, nr1 + nr2, gi or 0, ni, ok and "WORKS" or "CHECK THIS (it did not follow your blocks)"))
        end
    end

    local hp = by.heal
    if hp then
        local pc = hp.pose
        if pc and pc.h > 0 then
            add(string.format("HEAL ANIMATION (PlayerHands.actionID 16/17): from +%.2f s to +%.2f s, %.1f s long.",
                pc.heal_first or 0, pc.heal_last or 0, (pc.heal_last or 0) - (pc.heal_first or 0)))
        else
            add("HEAL ANIMATION: PlayerHands.actionID never became 16/17 during that step, so the heal pose would not show. Did the character really use an item?")
        end
        if hp.item_name then
            add(string.format("   item: %s taken out of the inventory %.2f s into the step (%s the animation).", hp.item_name, hp.item_at - hp.t0,
                (pc and pc.heal_last and (hp.item_at - hp.t0) >= pc.heal_last - 0.5) and "at the end of" or "during"))
        else
            add("   no healing item left the inventory during that step (use a Herb, Chem Fluid or Remedy, not a different item).")
        end
        local list = {}
        for key, rec in pairs(hp.keys) do list[#list + 1] = { key = key, rec = rec } end
        table.sort(list, function(a, b)
            if a.rec.t_first ~= b.rec.t_first then return a.rec.t_first < b.rec.t_first end
            return a.key < b.key
        end)
        add(string.format("   %d fields changed during the heal (in time order, the ones that came back to where they started marked *):", #list))
        for i = 1, math.min(#list, 22) do
            local e = list[i]
            local back = not R.differs(e.rec.first_from, e.rec.last)
            add(string.format("   %s +%.2f..%.2f s  %s : %s -> %s%s  (%d)", back and "*" or " ", e.rec.t_first, e.rec.t_last or e.rec.t_first, e.key,
                R.fmt(e.rec.first_from), back and (R.fmt(e.rec.first_to) .. " -> ") or "", R.fmt(e.rec.last), e.rec.n))
        end
    end
    return lines
end

-- 9.28: fields whose values in the `pos` steps never occur in the `neg` steps (a step is only used when it was recorded).
function R.gun_candidates(by, pos, neg, words)
    local out = {}
    for key, meta in pairs(R.meta) do
        if not R.muted[key] then
            local pv, nv, ok = {}, {}, true
            local function take(names, into)
                for _, nm in ipairs(names) do
                    local ph = by[nm]
                    if ph and ph.vals then
                        local set = ph.vals[key]
                        if not set or set.n == 0 or set.n >= 7 then ok = false return end
                        for i = 1, set.n do
                            local dup = false
                            for _, x in ipairs(into) do if not R.differs(x, set[i]) then dup = true break end end
                            if not dup then into[#into + 1] = set[i] end
                        end
                    else
                        ok = false
                        return
                    end
                end
            end
            take(pos, pv)
            take(neg, nv)
            if ok and #pv >= 1 and #pv <= 4 and #nv >= 1 and #nv <= 6 then
                local overlap = false
                for _, a in ipairs(pv) do
                    for _, b in ipairs(nv) do if not R.differs(a, b) then overlap = true end end
                end
                if not overlap then
                    local low = table.concat(meta.path, "."):lower() -- (the field's own name: every PlayerGun field would fit "gun" if the type name counted)
                    local hit = 0
                    for _, w in ipairs(words) do if low:find(w, 1, true) then hit = 1 break end end
                    local t1 = type(pv[1])
                    out[#out + 1] = { key = key, pos = pv, neg = nv, meta = meta, hit = hit, kind = t1 == "boolean" and 1 or (t1 == "number" and 2 or 3) }
                end
            end
        end
    end
    table.sort(out, function(a, b)
        if a.hit ~= b.hit then return a.hit > b.hit end
        if a.kind ~= b.kind then return a.kind < b.kind end
        if #a.pos ~= #b.pos then return #a.pos < #b.pos end
        if #a.neg ~= #b.neg then return #a.neg < #b.neg end
        return a.key < b.key
    end)
    return out
end

function R.fmt_list(t)
    local o = {}
    for _, x in ipairs(t) do o[#o + 1] = R.fmt(x) end
    return table.concat(o, ", ")
end

function R.analyse_gun()
    local lines = {}
    local function add(t) lines[#lines + 1] = t end
    local by = {}
    for _, p in ipairs(R.phases) do by[p.key] = p end
    add(string.format("gun recording: %d samples, %d fields tracked, %d ignored as noise", R.samples, R.last_n, R.muted_n))
    local G = H.GUN
    for _, what in ipairs({ "gun", "aim" }) do
        local label = what == "gun" and "GUN OUT" or "AIMING"
        local need = {}
        for _, k in ipairs(R.GUN_POS[what]) do need[#need + 1] = k end
        for _, k in ipairs(R.GUN_NEG[what]) do need[#need + 1] = k end
        local missing = {}
        for _, k in ipairs(need) do if what == "gun" and k == "shoot" then -- (the shooting step is allowed to be skipped for the gun-out signal)
            elseif not (by[k] and by[k].vals) then missing[#missing + 1] = k end end
        if what == "gun" and not (by.shoot and by.shoot.vals) then
            local pos = {}
            for _, k in ipairs(R.GUN_POS.gun) do if k ~= "shoot" then pos[#pos + 1] = k end end
            R.GUN_POS_USED = pos
        else
            R.GUN_POS_USED = R.GUN_POS[what]
        end
        if #missing > 0 then
            add(label .. ": these steps were not recorded: " .. table.concat(missing, ", ") .. ", so no signal was worked out.")
        else
            local cands = R.gun_candidates(by, R.GUN_POS_USED, R.GUN_NEG[what], R.GUN_WORDS[what])
            if #cands == 0 then
                add(label .. ": no field had values in the steps with it that it never had in the other steps. Did it really happen in each step?")
            else
                add(label .. " candidates (values with it / values without it):")
                for i = 1, math.min(#cands, 8) do
                    local c = cands[i]
                    add(string.format("   %d. %s : %s  /  %s%s", i, c.key, R.fmt_list(c.pos), R.fmt_list(c.neg), c.hit == 1 and "  [name fits]" or ""))
                end
                local best = cands[1]
                G.signals[what] = { comp = best.meta.comp, path = best.meta.path, vals = best.pos, text = best.key }
                add(string.format("   -> #1 is now used for the %s pose (untick 'use the learned gun signals' in the panel to go back).", what == "gun" and "gun-out" or "aiming"))
            end
        end
    end
    -- the shot
    local sp = by.shoot
    if sp then
        local calls = sp.shot_calls or 0
        local installed = #enemy.hit.hook.installed
        add(string.format("SHOT: the gun's own shoot call ran %d times in the shooting step (you fired three shots; a shot runs one or two calls)%s", calls,
            installed == 0 and "  [the shot hook is not installed: the shooting pose cannot work]" or (calls >= 3 and ": OK" or ": CHECK THIS (fewer calls than shots)")))
        if sp.vals and by.aim1 and by.aim2 then
            local extra = {}
            for key, set in pairs(sp.vals) do
                local a, b = by.aim1.vals and by.aim1.vals[key], by.aim2.vals and by.aim2.vals[key]
                if set.n > 0 and set.n < 7 and a and b and not R.muted[key] then
                    local novel = {}
                    for i = 1, set.n do
                        local known = false
                        for _, src in ipairs({ a, b }) do
                            for j = 1, src.n do if not R.differs(src[j], set[i]) then known = true end end
                        end
                        if not known then novel[#novel + 1] = set[i] end
                    end
                    if #novel > 0 and #novel <= 3 then extra[#extra + 1] = string.format("%s : %s", key, R.fmt_list(novel)) end
                end
            end
            table.sort(extra)
            if #extra > 0 then
                add("while shooting these fields had values they never had while only aiming (what a shot or reload looks like, for a later build):")
                for i = 1, math.min(#extra, 12) do add("   " .. extra[i]) end
            end
        end
    else
        add("SHOT: the shooting step was not reached.")
    end
    return lines
end

function R.stop(why)
    if not R.on then return end
    local now = os.clock()
    R.close_phase(now)
    R.on = false
    R.say("=== recorder " .. tostring(why or "stopped") .. " ===")
    local ok, lines = pcall(R.mode == "gun" and R.analyse_gun or R.analyse)
    if ok then
        R.report = lines
        for _, l in ipairs(lines) do R.say(l) end
    else
        R.report = { "recorder: analysis failed: " .. tostring(lines) }
        R.say(R.report[1])
    end
    R.say("=== recorder done: send me the debug file ===")
    tracer.crumb("clean", "recorder finished")
end

-- Every frame: the F6 key, the steps, the ten-per-second reading.
function pstat.rec_update(now)
    local okk, down = pcall(function() return reframework:is_key_down(R.hotkey) end)
    down = okk and down == true
    if down and not R.key_was_down then R.key_pressed(now) end
    R.key_was_down = down
    if not R.on then return end

    local st = R.steps[R.step]
    if st then
        local ended = now >= R.step_end
        local P = H.POSE
        H.pose_read(now)
        if P.reads ~= R.pose_reads_seen then -- a new reading of my block / heal signals: count it against the step it happened in
            R.pose_reads_seen = P.reads
            local ph = R.ph
            if ph then
                local pc = ph.pose
                if not pc then
                    pc = { n = 0, g = 0, h = 0 }
                    ph.pose = pc
                end
                pc.n = pc.n + 1
                if P.guard then pc.g = pc.g + 1 end
                if P.heal_raw then
                    pc.h = pc.h + 1
                    pc.heal_first = pc.heal_first or (now - ph.t0)
                    pc.heal_last = now - ph.t0
                    ph.last_event_at = now
                    if not ph.anim_seen then
                        ph.anim_seen = true
                        R.say(string.format("  MARK heal animation started (PlayerHands.actionID %s) at +%.2f s", tostring(P.hands_id), now - ph.t0))
                    end
                elseif ph.anim_seen and not ph.anim_end_said then
                    ph.anim_end_said = true
                    R.say(string.format("  MARK heal animation over (PlayerHands.actionID %s) at +%.2f s", tostring(P.hands_id), now - ph.t0))
                end
            end
        end
        if st.heal and R.ph then
            local ph = R.ph
            if ph.item_name and not ph.item_said then
                ph.item_said = true
                R.say(string.format("  MARK item used: %s at +%.2f s (the game takes it at the END of the animation)", ph.item_name, ph.item_at - ph.t0))
            end
            if ph.item_at and (not ph.last_event_at or ph.item_at > ph.last_event_at) then ph.last_event_at = ph.item_at end
            -- the animation and the gun coming back up have had their time: 6 s after the last sign of the heal
            if ph.last_event_at and now >= ph.last_event_at + 6 then ended = true end
        end
        if ended then
            if R.step < #R.steps then R.begin_step(R.step + 1, now) else R.stop("finished") end
            if not R.on then return end
        end
    end

    if now - R.last_sample < R.SAMPLE_EVERY then return end
    R.last_sample = now
    if not player_object() then R.prev = nil return end
    if now - R.targets_at > 3 then R.refresh_targets(now) end
    local cur, nplain = R.sample()
    local n = 0
    for _ in pairs(cur) do n = n + 1 end
    R.samples = R.samples + 1
    if R.last_n > 0 and n < R.last_n * 0.5 then -- the player object was replaced (a loading screen): start over rather than log everything as changed
        R.prev = nil
        R.last_n = n
        R.refresh_targets(now)
        R.say("  (player objects changed at +" .. string.format("%.1f", R.ph and (now - R.ph.t0) or 0) .. " s: skipped a reading)")
        return
    end
    R.last_n = math.max(R.last_n, n)
    local vph = R.ph
    if vph and vph.vals and now - vph.t0 >= 1.0 then -- (9.28) the values each field has in this step, once the pose has settled
        for key, v in pairs(cur) do
            if R.meta[key] then
                local set = vph.vals[key]
                if not set then
                    set = { n = 0 }
                    vph.vals[key] = set
                end
                if set.n < 7 then
                    local seen = false
                    for i = 1, set.n do
                        if not R.differs(set[i], v) then seen = true break end
                    end
                    if not seen then
                        set.n = set.n + 1
                        set[set.n] = v
                    end
                end
            end
        end
    end
    local prev = R.prev
    R.prev = cur
    if not prev then return end
    local changed = {}
    for key, v in pairs(cur) do
        local pv = prev[key]
        if pv ~= nil and R.differs(pv, v) then changed[#changed + 1] = key end
    end
    table.sort(changed)
    for _, key in ipairs(changed) do R.on_change(now, key, prev[key], cur[key]) end
end

function pstat.rec_draw(now)
    if not R.on then return end
    local st = R.steps[R.step]
    if not st then return end
    pcall(draw.text, string.format("RE7MP RECORDER (%s)  step %d/%d", R.mode, R.step, #R.steps), 24, 120, 0xFF3030FF)
    pcall(draw.text, st.text, 24, 140, 0xFF00FFFF)
    pcall(draw.text, string.format("%.0f s left   [F6] %s", math.max(0, R.step_end - now), R.mode == "free" and "mark" or "next step"), 24, 160, 0xFFFFFFFF)
end


function CFG.research.rec_panel()
    local now = os.clock()
    if R.on then
        local st = R.steps[R.step]
        imgui.text(string.format("    RECORDING (%s): step %d/%d  %s", R.mode, R.step, #R.steps, st and st.text or ""))
        if imgui.button("    11. " .. (R.mode == "free" and "Mark now" or "Next step") .. "   [F6]##recnext") then R.key_pressed(now) end
        if imgui.button("    11. Stop and write the report##recstop") then R.stop("stopped from the panel") end
    else
        if imgui.button("11. Record my player, guided (block twice, then use a Herb)") then R.start("guided") end
        if imgui.button("11. Record my player, free (you mark what you do with F6)") then R.start("free") end
        if imgui.button("11. Record my player with a GUN (gun out, aim twice, fire three shots)") then R.start("gun") end
        imgui.text("    Only reads fields and writes down what changed: no hooks, so it can't crash the game like tracing can.")
    end
    for i = math.max(1, #R.report - 30), #R.report do imgui.text("    " .. R.report[i]) end
end
end -- the recorder

do
local T = CFG.tgt
local function probe_plain(v)
    local tv = type(v)
    if tv == "number" then
        if v ~= v then return "nan" end
        return math.floor(v * 1000 + 0.5) / 1000
    end
    if tv == "boolean" then return v end
    if tv == "string" then return (v:gsub("[%c|]", "_")):sub(1, 40) end
    if v == nil then return "nil" end
    local ok, n = pcall(function() return v:get_type_definition():get_full_name() end)
    if ok and n then return "<" .. tostring(n):sub(1, 50) .. ">" end
    return tostring(v):sub(1, 30)
end
-- the no-argument getters of a component's type and its parent types: { "Name=value", ... }
function T.probe_getters(c)
    local out = {}
    local okt, t = pcall(function() return c:get_type_definition() end)
    if not okt or not t then return out end
    local seen, depth = {}, 0
    while t and depth < 5 and #out < T.PROBE_MAX_GETTERS do
        local okn, tn = pcall(function() return t:get_full_name() end)
        tn = okn and tostring(tn) or "?"
        if tn:find("^via%.") or tn:find("^System%.") then break end
        local okm, ml = pcall(function() return t:get_methods() end)
        for _, m in ipairs(okm and ml or {}) do
            if #out >= T.PROBE_MAX_GETTERS then break end
            local okname, mname = pcall(function() return m:get_name() end)
            if okname and type(mname) == "string" and not seen[mname] and (mname:find("^get_") or mname:find("^[Ii]s%u") or mname:find("^[Hh]as%u")) then
                local okp, np = pcall(function() return m:get_num_params() end)
                if okp and np == 0 then
                    seen[mname] = true
                    local okc, v = pcall(function() return c:call(mname) end)
                    if okc then out[#out + 1] = string.format("%s=%s", (mname:gsub("^get_", "")), tostring(probe_plain(v))) end
                end
            end
        end
        local okpar, par = pcall(function() return t:get_parent_type() end)
        t = okpar and par or nil
        depth = depth + 1
    end
    return out
end
-- the components of the enemy's object, each with its type and whether it is switched on
function T.probe_components(root)
    local out = {}
    local okc, comps = pcall(function() return root.go:call("get_Components") end)
    if not okc or not comps then return out end
    for _, c in ipairs(CFG.mold.items(comps) or {}) do
        if #out >= T.PROBE_MAX_COMPONENTS then break end
        local okn, tn = pcall(function() return c:get_type_definition():get_full_name() end)
        local oke, en = pcall(function() return c:call("get_Enabled") end)
        out[#out + 1] = tostring(okn and tn or "?") .. ((oke and type(en) == "boolean") and (en and ": on" or ": OFF") or "")
    end
    return out
end
function T.probe_due(now)
    local M = T.mia
    return M.taken < T.PROBE_MAX and now - M.last_at >= T.PROBE_EVERY_S
end
function T.probe_ai(root, now, who, dm, dt)
    local M = T.mia
    M.last_at = now
    local wrote = tracer.crumb_idle("miaprobe", "reading Mia's AI (get_* only)")
    local name = root.name
    local snap = { at_s = math.floor(now), name = name, targets = who or "?", m_from_me = dm and math.floor(dm * 10) / 10 or nil, m_from_them = dt and math.floor(dt * 10) / 10 or nil,
        role = state.role, quiet_check = CFG.guard and CFG.guard.last_why or nil }
    local okc, ch = pcall(function() return CFG.story and CFG.story.my_chapter and CFG.story.my_chapter() end)
    if okc and ch ~= nil then snap.chapter = ch end
    if state.role == "host" then
        snap.run_by = (CFG.own and CFG.own.peer[name]) and "the joiner (handed over)" or "me, the host"
    elseif state.role == "join" then
        if CFG.own and CFG.own.mine[name] then snap.run_by = "me, for the host (handed over)"
        elseif enemy.driven[name] then snap.run_by = "a copy driven from the host's enemy"
        else snap.run_by = "my own AI" end
    end
    local think = T.think_of(root)
    if think then
        local okn, tn = pcall(function() return think:get_type_definition():get_full_name() end)
        snap.think = okn and tostring(tn) or "?"
        local oke, en = pcall(function() return think:call("get_Enabled") end)
        if oke and type(en) == "boolean" then snap.think_enabled = en end
        snap.getters = T.probe_getters(think)
    else
        snap.think = "no think component found"
    end
    snap.components = T.probe_components(root)
    M.samples[#M.samples + 1] = snap
    while #M.samples > T.PROBE_KEEP do table.remove(M.samples, 1) end
    M.taken = M.taken + 1
    if wrote then pcall(tracer.crumb, "clean", "Mia's AI read") end
end
end

do
local A = CFG.aim
function A.attack_study(r, pk, think, dm, dt, now)
    local S = A.att
    if #S.recs >= A.ATT_MAX then return end
    local oka, act = pcall(function() return think:call("get_MyAction") end)
    local attacking = false
    if oka and act ~= nil then
        local oki, v = pcall(function() return act:call("get_IsAttack") end)
        attacking = oki and v == true
    end
    local d = pk.who == "them" and dt or dm
    if d > A.ATT_NEAR_M then pk.att_close = nil return end
    if not pk.att_close or pk.att_close.who ~= pk.who then pk.att_close = { who = pk.who, since = now, swung = false } end
    if attacking then pk.att_close.swung = true end
    local kind
    if pk.who == "them" and not pk.att_close.swung and now - pk.att_close.since >= A.ATT_WAIT_S then kind = "stands at the stand-in without attacking"
    elseif pk.who == "me" and attacking then kind = "attacks the host" end
    if not kind then return end
    local key = tostring(r.name) .. "|" .. kind
    if S.last[key] and now - S.last[key] < A.ATT_EVERY_S then return end
    S.last[key] = now
    local rec = { name = r.name, kind = kind, at_s = math.floor(now * 10) / 10, dist_m = math.floor(d * 100) / 100, for_s = math.floor((now - pk.att_close.since) * 10) / 10,
        think_type = A.gs_val(think), think = A.gs_reads(think, 70) }
    if oka and act ~= nil then rec.action_type, rec.action = A.gs_val(act), A.gs_reads(act, 50) end
    S.recs[#S.recs + 1] = rec
    A.note(string.format("%s %s (%.1f m, %.1f s): written down for the attack study", r.name, kind, d, now - pk.att_close.since))
end
end

do
local S = CFG.carsync
function S.timer_probe(now)
    if S.timer_probed then return end
    S.timer_probed = true
    S.n.timer_looks = S.n.timer_looks + 1
    local found = {}
    S.crumb("looking for the 150 s timer machine")
    local ok, err = pcall(each_gameobject, function(go, path)
        local nm = (path:match("[^/]*$") or ""):lower()
        for _, w in ipairs(S.TIMER_WORDS) do
            if nm:find(w, 1, true) then
                local row = { path = path:sub(-100) }
                local okf, fsm = pcall(function() return go:call("getComponent(System.Type)", sdk.typeof("via.fsm.Fsm")) end)
                row.has_fsm = okf and fsm ~= nil
                if row.has_fsm then
                    row.state = (S.ask_state(fsm))
                    local okp, paused = pcall(function() return fsm:call("get_Paused") end)
                    row.paused = okp and paused or nil
                end
                found[#found + 1] = row
                break
            end
        end
        return #found >= 8
    end, 30000)
    S.clean()
    S.timer_look = { at = math.floor(now * 10) / 10, found = found, error = (not ok) and tostring(err):sub(1, 80) or nil }
    S.note(string.format("the 150 s timer machine: %d object(s) named like it%s", #found, found[1] and (" (first: " .. found[1].path .. ", state " .. tostring(found[1].state) .. ")") or ""))
end
end

-- What an enemy's Motion holds: the counts of its dynamic, active and indexed banks and, for each, the bank id and the .motlist path (at most 40 rows). READS ONLY. Asked only
-- after the quick tries failed, once per try.
function CFG.eanim.search_dump(m, bank, now)
    local A = CFG.eanim
    local get = CFG.door.get
    local out = { wanted = bank, at = math.floor(now), dynamic = tonumber(get(m, "getDynamicMotionBankCount")), active = tonumber(get(m, "getActiveMotionBankCount")),
        indexed = tonumber(get(m, "getMotionBankCount")), rows = {} }
    local function row(kind, i, bo, path)
        if #out.rows >= 40 then return end
        local id = bo ~= nil and tonumber(get(bo, "get_BankID")) or nil
        out.rows[#out.rows + 1] = { kind, i, id, path }
    end
    for i = 0, math.min(out.dynamic or 0, 12) - 1 do
        local bo = get(m, "getDynamicMotionBank", i)
        local hd = bo ~= nil and get(bo, "get_MotionList") or nil
        row("dynamic", i, bo, hd and CFG.mot.path_text(get(hd, "get_ResourcePath")) or nil)
    end
    for i = 0, math.min(out.active or 0, 12) - 1 do
        local bo = get(m, "getActiveMotionBank", i)
        local hd = bo ~= nil and get(bo, "get_MotionList") or nil
        row("active", i, bo, hd and CFG.mot.path_text(get(hd, "get_ResourcePath")) or nil)
    end
    for i = 0, math.min(out.indexed or 0, 16) - 1 do
        local bo = get(m, "getMotionBank", i)
        if bo ~= nil and (type(bo) == "table" or type(bo) == "userdata") then
            row("index", i, bo, CFG.mot.bank_object_path(bo) or CFG.mot.tool_path(m, i)) -- (12.43)
        end
    end
    pcall(function() out.probe = A.bank_probe(m, bank) end) -- (12.40)
    return out
end

-- (12.40, 3 Dec) WHERE ARE MIA'S BANKS 1 AND 3? The owner's enemy prober (3 Dec, the axe fight and the stairs scene) lists Em2000's banks: 0, 22, 23, 25, 26, 27, 28, 32, 35, 42, 45 (the WoodChip and
-- Chainsaw sets, all paths known) and 1000 (23 scene clips c01_em2050_1099 to 2510, no .motlist path: the cutscene's own bank). No bank 1 and no bank 3, yet the host's Mia plays clips of bank 1 (0, 1, 2, 3, 6,
-- 12, 31 ... 91, 110) and bank 3 (3, 10, 20 ...) thousands of times in the 12.35 / 12.36 files, and none of those clips matches a clip of any listed bank by number AND length (checked all of them). So the layer's
-- bank number is NOT a bank id the Motion lists: most likely a bank TYPE / slot of the motion tree. This reads (get_ calls with no arguments, and getMotionInfo on a MotionInfo object) what could say which:
-- the methods of the Motion with "Bank" in their name, the layer's getters with "Bank" or "Type" in theirs, and for the wanted bank the MotionInfo of a few clip numbers. At most once per bank.
function CFG.eanim.bank_probe(m, bank)
    local A = CFG.eanim
    A.probed = A.probed or {}
    if A.probed[bank] then return A.probed[bank] end
    local out = { methods = {}, layer = {}, info = {} }
    A.probed[bank] = out
    local function getters(obj, words, into, cap)
        local okt, td = pcall(function() return obj:get_type_definition() end)
        local n = 0
        while okt and td and n < cap do
            local okm, ms = pcall(function() return td:get_methods() end)
            for _, mm in ipairs(okm and ms or {}) do
                local nm = mm:get_name()
                if nm:sub(1, 4) == "get_" and mm:get_num_params() == 0 then
                    for _, w in ipairs(words) do
                        if nm:find(w, 1, true) then
                            local okv, v = pcall(function() return obj:call(nm) end)
                            local t = type(v)
                            into[nm] = okv and ((t == "number" or t == "boolean" or t == "string") and v or t) or "error"
                            n = n + 1
                            break
                        end
                    end
                end
            end
            local okp, par = pcall(function() return td:get_parent_type() end)
            td = okp and par or nil
        end
    end
    pcall(function()
        local td = m:get_type_definition()
        for _, mm in ipairs(td:get_methods()) do
            local nm = mm:get_name()
            if nm:find("Bank", 1, true) and #out.methods < 40 then out.methods[#out.methods + 1] = nm .. "/" .. tostring(mm:get_num_params()) end
        end
    end)
    local layer = CFG.door.get(m, "getLayer", 0)
    if layer ~= nil then getters(layer, { "Bank", "Type" }, out.layer, 24) end
    if A.info ~= nil and A.info ~= false then
        for _, mid in ipairs({ 0, 1, 10, 31 }) do
            local ok, r = pcall(function() return m:call("getMotionInfo(System.UInt32, System.UInt32, via.motion.MotionInfo)", bank, mid, A.info) end)
            local row = { found = ok and r == true }
            if row.found then getters(A.info, { "Name", "Bank", "ID", "Frame" }, row, 12) end
            out.info[tostring(mid)] = row
        end
    end
    out.motion_components = nil
    pcall(function()
        local go = m:call("get_GameObject")
        local n = 0
        for _, cn in ipairs(component_names(go)) do if cn:find("motion.Motion", 1, true) then n = n + 1 end end
        out.motion_components = n
    end)
    return out
end

function CFG.jack.probe_gimmick(path, who, now)
    local J = CFG.jack
    local sm = tostring(path):match("SetModel/(sm%d+)/")
    if not sm then return end
    local G = J.gim
    if G.seen[sm] and now - G.seen[sm] < 60 then return end
    G.seen[sm] = now
    G.n.probes = G.n.probes + 1
    local lp = state.local_pos
    local found = {}
    local ok, err = pcall(each_gameobject, function(go, p)
        local okn, nm = pcall(function() return go:call("get_Name") end)
        if okn and type(nm) == "string" and nm:sub(1, #sm + 1) == sm .. "_" then
            local rec = { name = nm, path = p:sub(1, 110) }
            pcall(function()
                local pos = go:call("get_Transform"):call("get_Position")
                rec.pos = string.format("%.1f,%.1f,%.1f", pos.x, pos.y, pos.z)
                rec.far = lp and math.sqrt((pos.x - lp.x) ^ 2 + (pos.y - lp.y) ^ 2 + (pos.z - lp.z) ^ 2) or 1e9
            end)
            pcall(function() rec.components = table.concat(component_names(go), ","):sub(1, 260) end)
            pcall(function()
                local fsm = go:call("getComponent(System.Type)", sdk.typeof("via.fsm.Fsm"))
                if fsm then rec.fsm_state = tostring(fsm:call("getCurrentState(System.UInt32)", 0)) end
            end)
            found[#found + 1] = rec
        end
        return false
    end, 20000)
    if not ok then G.n.errors = G.n.errors + 1 G.last_error = tostring(err):sub(1, 100) end
    table.sort(found, function(a, b) return (a.far or 1e9) < (b.far or 1e9) end)
    while #found > 6 do table.remove(found) end
    for _, r in ipairs(found) do r.far = r.far and math.floor(r.far * 10) / 10 or nil end
    G.list[#G.list + 1] = { at = string.format("%.1f", now % 100000), prop = sm, who = who, objects = found }
    while #G.list > 6 do table.remove(G.list, 1) end
    J.note(string.format("the prop of that move (%s): %d object(s) named %s_* found, the nearest %s", sm, #found, sm, found[1] and (found[1].path .. " " .. tostring(found[1].components):sub(1, 80)) or "none"), true)
end

-- the menu: what was under "Developer tools" in the main script
function CFG.research.panel()
                if imgui.tree_node("Game and items (1, 2, 7, 10)##dbggame") then
                    if imgui.button("1. Collect game info") then collect_info() end
                    if imgui.button("2. Start tracing items (then pick up and drop an item)") then
                        for _, n in ipairs({ "app.ItemManager", "app.Inventory", "app.Item" }) do trace_type(n, "", false) end
                    end
                    if imgui.button("7. Highlighted item details (open the inventory, click an item to select it)") then CFG.research.dump_item() end
                    imgui.tree_pop()
                end
                if imgui.tree_node("Enemies (3, 5, 6, 12, 13)##dbgenemy") then
                    if imgui.button("3. Scan for enemies (stand where one is visible)") then scan_enemies() end
                    if imgui.button("5. Enemy details (stand near Jack or any enemy)") then enemy_details() end
                    if imgui.button("6. Enemy damage trace (press, then shoot an enemy once)") then trace_enemy_damage() end
                    imgui.tree_pop()
                end
                if imgui.tree_node("Player and events (4, 8, 9, 11)##dbgplayer") then
                    if imgui.button("4. Watch for death (then let something kill you once)") then
                        trace_type("app.GameManager", "", false)
                    end
                    if imgui.button("8. Player details and trace (press, then get hit, block, use a Herb)") then pstat.details() end
                    if imgui.button("9. Cutscene / event trace (press, then trigger a cutscene, open a door)") then pstat.events_trace() end
                    pstat.extras_panel()
                    CFG.research.rec_panel()
                    imgui.tree_pop()
                end
        if imgui.tree_node("Find item hooks (tracer)") then
            local ok, err = pcall(function()
                imgui.text("Logs which methods fire (with arguments) while you pick up, drop or use items.")
                imgui.text("Hooks stay until the scripts are reloaded; calls are rate limited.")
                local ce, ve = imgui.checkbox("Tracing on", tracer.enabled)
                if ce then tracer.enabled = ve end
                if imgui.button("Trace app.ItemManager") then trace_type("app.ItemManager", "", false) end
                if imgui.button("Trace app.Inventory (what a pickup, drop, use or combine calls)") then trace_type("app.Inventory", "", false) end
                local c1, v1 = imgui.input_text("Type to trace", tracer.type_name)
                if c1 then tracer.type_name = v1 end
                local c2, v2 = imgui.input_text("Only methods containing", tracer.filter)
                if c2 then tracer.filter = v2 end
                local c3, v3 = imgui.checkbox("Include get_ methods (noisy)", tracer.include_getters)
                if c3 then tracer.include_getters = v3 end
                if imgui.button("Trace that type") then trace_type(tracer.type_name, tracer.filter, tracer.include_getters) end
                imgui.text("Hooked methods: " .. tostring(tracer.hook_count))
                for i = math.max(1, #tracer.lines - 20), #tracer.lines do imgui.text(tracer.lines[i]) end
            end)
            if not ok then imgui.text("UI error: " .. tostring(err)) end
            imgui.tree_pop()
        end
        if imgui.tree_node("Model probe (Mia, Ethan, enemies)") then
            local ok, err = pcall(function()
                local MP = CFG.mprobe
                imgui.text("Read-only. Stand near the character you want me to look at (Mia in her cutscene, the headless Mia on the")
                imgui.text("shipwreck, Ethan if he is on screen, an enemy), press the button, then send me the debug file.")
                local c, text = imgui.input_text("Look for names containing (separate with ;)", MP.filter)
                if c then MP.filter = text end
                local c2, v2 = imgui.checkbox("Only meshes under Character/ (leaves out plants and props)", MP.characters_only)
                if c2 then MP.characters_only = v2 end
                if imgui.button("Scan the characters here") then MP.scan() end
                imgui.text(MP.status)
                local r = MP.result
                for i = 1, math.min(8, r and #r.found or 0) do
                    local e = r.found[i]
                    imgui.text(string.format("    %s  mesh %s  joints %s  %s m", e.name, tostring(e.mesh), tostring(e.joint_count or "?"), tostring(e.dist or "?")))
                end
                imgui.text("The engine's methods for making and drawing a mesh object (for the next step; no model is made):")
                if imgui.button("List the engine's model methods") then MP.dump_types() end
                imgui.text(MP.types_status)
            end)
            if not ok then imgui.text("UI error: " .. tostring(err)) end
            imgui.tree_pop()
        end
    if imgui.button("Probe the walls here (stand next to a wall, a door or the car, then send the debug file)") then pcall(state.occ.probe) end
                if state.occ.probe_note then imgui.text("    " .. state.occ.probe_note) end
end

end
local attached = false
re.on_frame(function()
    if attached then return end
    local api = rawget(_G, "re7mp_api")
    if type(api) ~= "table" then return end
    attached = true
    local ok, err = pcall(research, api)
    pcall(api.say, ok and "developer probe: the research tools are attached" or ("developer probe: the research tools could not attach: " .. tostring(err):sub(1, 300)))
end)
end
