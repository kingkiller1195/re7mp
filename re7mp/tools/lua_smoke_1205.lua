-- Checks of build 12.5 (release 0.12, alpha 2) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1205_file) with that file's helpers in one table.
--   RE7MP_ONLY_1205=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds, not minutes)
-- What the build changed in the SCRIPT (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. THE SHADOW PUZZLE SYNC (message kind 23): a stand that changes into a solved state is told to the other player, whose stand is put into the same state; nothing is told back.
--   2. the VR BODY PROBE and the MELEE PROBE (read only, from Developer tools; they write re7mp/vr_body_probe.json and re7mp/melee_probe.json)
--   The walk direction, the Move tree node and the head kept under their camera are checked in lua_smoke.lua (next to the 10.2 game-motion checks, which need that file's fake
--   body); the Dictionary read of the lost parts is in lua_smoke_1021.lua; the actor probe that no longer asks for a missing component is in lua_smoke_1019.lua.
--   V. the version label: release 0.12, build 12.5, alpha 2 (checked in the older files, next to the older label checks)
local H = ...
local check, Obj, make_go, vec = H.check, H.Obj, H.make_go, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, log_has, bump_remote, push_msgs, messages_of_kind = H.run_frames, H.run_ui, H.log_has, H.bump_remote, H.push_msgs, H.messages_of_kind

local BOX_PUZZLE = "Shadow puzzle sync: a solved shadow puzzle stand is solved for the other player too##puzzlesync"
local BTN_VR = "VR body probe (reads only), all bases: the VR API, the Lua side of the VR mod, the game's VR types, every joint, VR objects, then 16 samples over 12 s (wave the controllers, turn, crouch, aim), to re7mp/vr_body_probe.json##vrprobe"
local BOX_MELEE = "Melee probe (reads only): watch the swing / attack objects under my player while I use the knife, axe or chainsaw, to re7mp/melee_probe.json (not remembered)##meleeprobe"

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do
        run_frames(env, 0.05)
        bump_remote(env)
    end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function world(role, setup, settings)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
    if settings then env.files["re7mp/settings.json"] = settings end
    load_script(env)
    host_role_files(env, role, "tcp")
    for _ = 1, 30 do
        run_frames(env, 0.05)
        bump_remote(env)
    end
    return env
end
local function tick(env, label, on)
    env.check_override[label] = on
    run_ui(env)
    run_ui(env)
end

local NAME = "sm9091_ShadowPuzzle02A_Gimmick"
local MSG_OPEN = "s|" .. NAME .. "|-7|3|Open" -- (the stand is at -7.5, 0.4, 2.9: rounded to the metre, -7 and 3)

-- a stand of the shadow puzzle: an app.InteractShadowPuzzle and a state machine whose state the test sets; spec.refuses = the game takes no setCurrentState
local function stand_setup(spec)
    return function(env)
        local st = { v = spec.state or "StateCheck_Open_PauseStart", sets = {} }
        local fsm = Obj.new("via.fsm.Fsm", {
            ["getCurrentState(System.UInt32)"] = function() return st.v end,
            ["setCurrentState(System.String)"] = function(_, n)
                st.sets[#st.sets + 1] = n
                if not spec.refuses then st.v = n end
            end })
        local comps = {}
        local go = make_go(spec.name or NAME, vec(-7.5, 0.4, 2.9), comps)
        local inter = Obj.new("app.InteractShadowPuzzle", { get_GameObject = function() return go end })
        comps[1], comps[2] = inter, fsm
        env.stand = st
        local orig = env.scene.m["findComponents(System.Type)"]
        env.scene.m["findComponents(System.Type)"] = function(self, t)
            if t == "app.InteractShadowPuzzle" and not spec.absent then return { get_elements = function() return { inter } end } end
            return orig(self, t)
        end
    end
end

-- 1a. solved HERE: the change into Open is told once, and again after 30 s (a late joiner)
do
    local env = world("host", stand_setup({ state = "StateCheck_Open_PauseStart" }))
    live(env, 3)
    check(#messages_of_kind(env, 23) == 0, "(12.5 puzzle) a stand that is not solved tells nothing: " .. #messages_of_kind(env, 23))
    env.stand.v = "SelectSuccess"
    live(env, 1.5)
    check(#messages_of_kind(env, 23) == 0, "(12.5 puzzle) ...a piece put on (SelectSuccess) is not the solution: " .. #messages_of_kind(env, 23))
    env.stand.v = "Open"
    live(env, 2)
    local m = messages_of_kind(env, 23)
    check(#m == 1 and m[1] == MSG_OPEN, "(12.5 puzzle) the change into Open is told once: " .. #m .. " " .. tostring(m[1]))
    local d = health(env).puzzle_sync
    check(d and d.counts.solved_here == 1 and d.counts.told == 1 and d.stands[1] and d.stands[1].state == "Open", "(12.5 puzzle) the debug file counts it: " .. tostring(d and d.counts.solved_here) .. " / " .. tostring(d and d.counts.told))
    live(env, 32)
    check(#messages_of_kind(env, 23) >= 2, "(12.5 puzzle) a stand that stays solved is told again after 30 s, for a late joiner: " .. #messages_of_kind(env, 23))
    env.stand.v = "StateCheck_Open"
    local n = #messages_of_kind(env, 23)
    live(env, 2)
    check(#env.stand.sets == 0, "(12.5 puzzle) nothing is ever written to the stand that was solved here: " .. #env.stand.sets)
    check(not log_has(env, "script error"), "(12.5 puzzle) no script error")
end

-- 1b. solved THERE (as the joiner and as the host): the stand is put into the same state, and not told back
for _, role in ipairs({ "join", "host" }) do
    local env = world(role, stand_setup({ state = "SelectSuccess_End" }))
    live(env, 3)
    push_msgs(env, { { 23, MSG_OPEN } })
    live(env, 4)
    check(#env.stand.sets == 1 and env.stand.sets[1] == "Open" and env.stand.v == "Open", "(12.5 puzzle/" .. role .. ") the other player's solved stand is put into Open: " .. table.concat(env.stand.sets, ","))
    live(env, 3)
    check(#messages_of_kind(env, 23) == 0, "(12.5 puzzle/" .. role .. ") ...and it is not told back: " .. #messages_of_kind(env, 23))
    local d = health(env).puzzle_sync
    check(d.counts.heard == 1 and d.counts.applied == 1 and d.counts.told == 0, "(12.5 puzzle/" .. role .. ") the debug file: heard " .. tostring(d.counts.heard) .. ", set " .. tostring(d.counts.applied) .. ", told " .. tostring(d.counts.told))
    check(not log_has(env, "script error"), "(12.5 puzzle/" .. role .. ") no script error")
end

-- 1c. a stand that is already solved here is left alone
do
    local env = world("join", stand_setup({ state = "Open_state00" }))
    live(env, 3)
    push_msgs(env, { { 23, MSG_OPEN } })
    live(env, 4)
    local d = health(env).puzzle_sync
    check(#env.stand.sets == 0 and d.counts.already == 1, "(12.5 puzzle) a stand already solved here is not written to: " .. #env.stand.sets .. " writes, already " .. tostring(d.counts.already))
end

-- 1d. the game refuses: 3 tries, then given up (and said); a room that is not loaded waits
do
    local env = world("join", stand_setup({ state = "SelectSuccess_End", refuses = true }))
    live(env, 3)
    push_msgs(env, { { 23, MSG_OPEN } })
    live(env, 14)
    local d = health(env).puzzle_sync
    check(#env.stand.sets == 3 and d.counts.gave_up == 1, "(12.5 puzzle) a stand that does not take the state: 3 tries then given up: " .. #env.stand.sets .. " tries, gave up " .. tostring(d.counts.gave_up))
    local env2 = world("join", stand_setup({ absent = true }))
    live(env2, 3)
    push_msgs(env2, { { 23, MSG_OPEN } })
    live(env2, 6)
    local d2 = health(env2).puzzle_sync
    check(d2.counts.waiting >= 1 and d2.counts.errors == 0 and not log_has(env2, "script error"), "(12.5 puzzle) a stand in a room that is not loaded: it waits, no error: waiting " .. tostring(d2.counts.waiting))
end

-- 1e. things that are not a solved stand are ignored; the box (and settings.json) switch it off
do
    local env = world("join", stand_setup({ state = "SelectSuccess_End" }))
    live(env, 3)
    push_msgs(env, { { 23, "s|" .. NAME .. "|-7|3|SelectSuccess" }, { 23, "garbage" }, { 23, "s|" .. NAME .. "|x|3|Open" }, { 23, "q|" .. NAME .. "|-7|3|Open" } })
    live(env, 4)
    check(#env.stand.sets == 0, "(12.5 puzzle) a state that is not a solved one, and malformed messages, change nothing: " .. #env.stand.sets)
    tick(env, BOX_PUZZLE, false)
    push_msgs(env, { { 23, MSG_OPEN } })
    live(env, 4)
    check(#env.stand.sets == 0, "(12.5 puzzle) with the box off nothing is set: " .. #env.stand.sets)
    local env2 = world("join", stand_setup({ state = "SelectSuccess_End" }), { puzzle_sync = false })
    live(env2, 3)
    push_msgs(env2, { { 23, MSG_OPEN } })
    live(env2, 4)
    check(#env2.stand.sets == 0, "(12.5 puzzle) puzzle_sync false in settings.json: nothing is set: " .. #env2.stand.sets)
end

-- 2. the probes: read only, one writes its file after two samples, the other after the first look
do
    local env = world("host", nil)
    live(env, 2)
    env.ui_press[BTN_VR] = true
    run_ui(env)
    live(env, 18) -- (12.43) six scan steps and 16 samples now: about 14 s
    local f = env.files["re7mp/vr_body_probe.json"]
    check(f and f.vr_api and f.lua_world and type(f.types) == "table" and f.skeleton and f.objects and f.game_vr and #(f.samples or {}) == 16, "(12.43 vr probe) the file has every part (api, lua world, types, skeleton, objects, game vr) and 16 samples: " .. tostring(f and #(f.samples or {})))
    check(f and f.sample_1 and f.sample_2 and f.build == "12.61", "(12.5 vr probe) the file has both samples: " .. tostring(f and f.sample_1 ~= nil) .. " " .. tostring(f and f.sample_2 ~= nil))
    check(f and f.sample_1 and f.sample_1.vrmod and f.sample_1.vrmod.exists == false and f.sample_1.joints and f.sample_1.joints.Head ~= nil, "(12.5 vr probe) no VR mod in the fake: the file says so, and the joints are listed")
    local d = health(env).probes_12_5
    check(d and tostring(d.vr_body):find("written", 1, true) ~= nil, "(12.5 vr probe) the debug file says where it wrote: " .. tostring(d and d.vr_body))
    tick(env, BOX_MELEE, true)
    live(env, 4)
    local m = env.files["re7mp/melee_probe.json"]
    check(m and m.build == "12.61" and type(m.found) == "table" and type(m.changes) == "table", "(12.5 melee probe) the file is written with what it found and what changed")
    tick(env, BOX_MELEE, false)
    check(not log_has(env, "script error"), "(12.5 probes) no script error")
end

-- V. the labels
do
    local env = world("host", nil)
    live(env, 1)
    local d = health(env)
    local dbg = env.files["re7mp/debug.json"]
    check(dbg.release == "0.12" and dbg.build == "12.61", "(12.5) release 0.12, build 12.9: " .. tostring(dbg.release) .. " / " .. tostring(dbg.build))
    local fh = io.open("lua/re7mp.lua", "rb")
    local head = fh and fh:read(16384) or ""
    if fh then fh:close() end
    check(head:find('BUILD = "12.61"', 1, true) and head:find('ALPHA = "15"', 1, true) and head:find('RELEASE = "0.12"', 1, true), "(12.5) the labels re7mp.exe reads are in the first 16 KB: RELEASE 0.12, BUILD 12.9, ALPHA 2")
end
