-- re7mp_probe.lua (12.52, 4 Dec; 12.56: the car, story flags, gimmick machines, hitches; 12.57: VR and IK; 12.62: Jack's eyes, the item box, objects near me, the probes moved out of re7mp.lua; 12.63: interaction trace, enemy targets, events, crash tail, 12000-line journal; 12.64: enemy motion banks, Mia leads the way, the eye probe on the boathouse Jack only; 12.65: item box contents, model collection and the car types moved in, the Nightmare Molded; 12.66: the movies and their skip call; 12.67: the choice menus): a READ-ONLY probe for Resident Evil 7, separate from the co-op mod.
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
