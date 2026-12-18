-- Checks of build 12.31 (release 0.12, alpha 8) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1231_file).
--   RE7MP_ONLY_1231=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. The owner's idea (28 Nov): death mode 3, "dead player spectates until the other saves at a tape recorder".
--   * a lethal hit: held at 1 health (or full health, unharmable), the player's controls locked, a free camera (only the camera moves), the other game told (health message 2 + "dead"),
--     my place sent is where I died, and "no position" flag;
--   * the other player saves (message "saved menu"): I come back (health after a revive, locks off, camera back) and am moved next to them; an autosave does not (unless ticked); a
--     Herb / F8 revive does not; a cutscene waits;
--   * the other player is dead: none of their bodies is drawn (green man, skeleton, tag); both dead = a real death; Ethan's friend as the other player = the plain downed mode;
--   * the exe's choices (re7mp_death.json) are applied once per "seq".
local H = ...
local check, Obj, make_td, make_go, vec, messages_of_kind = H.check, H.Obj, H.make_td, H.make_go, H.vec, H.messages_of_kind
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, push_msgs, texts_have, log_has, calls_have = H.run_frames, H.run_ui, H.bump_remote, H.push_msgs, H.texts_have, H.log_has, H.calls_have

local function live(env, secs, step)
    step = step or 0.05
    for _ = 1, math.floor(secs / step + 0.5) do run_frames(env, step, step) bump_remote(env) end
end
local function find_msg(env, pattern)
    for _, m in ipairs(messages_of_kind(env, 7)) do
        if m:match(pattern) then return m end
    end
    return nil
end
local function hit(env, new_hp) -- what the game does for a hit: set_health is called with the lowered value (the hook runs before and after it)
    local hi = env.player_hi
    env.hooks["app.HealthInfo.set_health"]({ 0, hi })
    hi.f._CurrentHealth = new_hp
    env.posthooks["app.HealthInfo.set_health"](nil)
end
local function dw_report(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health.dead_wait
end
local function label_of(env, prefix)
    for l in pairs(env.seen_checks or {}) do if l:sub(1, #prefix) == prefix then return l end end
    return nil
end

-- the world: the game's two save methods (the hook of the other mod uses the same names), a camera that stays where it is put (or refuses to be put),
-- the menu manager's keyed player flag, and the settings
local function world(opts)
    opts = opts or {}
    local env = new_environment()
    build_world(env)
    H.set_calls({})
    make_td("app.SaveDataManager", { methods = { ["saveFileMenuRequestExecute()"] = {}, ["saveFileAutoRequestExecute()"] = {} } })
    local cam_go = make_go("Camera", vec(10, 1.6, 10))
    if opts.stuck_camera then cam_go:call("get_Transform").m.set_Position = function() end end
    env.cam_go = cam_go
    env.G.sdk.get_primary_camera = function() return Obj.new("via.Camera", { get_GameObject = function() return cam_go end }) end
    env.op_flags, env.st = {}, { playing = false, n = 0 }
    env.singletons["app.GameManager"] = Obj.new("app.GameManager", {}, { _CurrentChapter = 3, ["<IsSceneLoading>k__BackingField"] = false, RequestChapterJump = false, RequestPlayerChange = false,
        _GameEventMan = Obj.new("app.GameEventManager", {}, { RunningEventControllers = Obj.new("System.Collections.Generic.List`1<app.GameEventController>", { get_Count = function() return env.st.n end }) }) })
    env.singletons["app.MenuManager"] = Obj.new("app.MenuManager", { isPlayingEvent = function() return env.st.playing end,
        ["setPlayerOperatableFlag(System.Boolean, System.String)"] = function(_, on, key) env.op_flags[#env.op_flags + 1] = tostring(on) .. ":" .. tostring(key) end })
    env.files["re7mp/settings.json"] = opts.settings or { death_mode_choice = 3 }
    if opts.setup then opts.setup(env) end
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    return env
end
local function cam_pos(env)
    local p = env.cam_go:call("get_Transform"):call("get_Position")
    return p.x, p.y, p.z
end
local function flag_bit(env, bit) return math.floor((env.files["re7mp_out.json"].flags or 0) / bit) % 2 == 1 end
local function die(env)
    hit(env, 0)
    live(env, 1.2)
end

-- =============================================================================================
-- 1. a lethal hit: dead and spectating, held at 1 health, the controls locked, the other game told
-- =============================================================================================
local env = world()
local x0, y0, z0 = cam_pos(env)
die(env)
check(env.player_hi.f._CurrentHealth == 1000, "(12.53 dw) a lethal hit is put back to FULL health (always, since 12.53): " .. tostring(env.player_hi.f._CurrentHealth))
check(find_msg(env, "^h|1|1000|2$") ~= nil, "(12.31 dw) the health message says 2 (dead and spectating): " .. table.concat(messages_of_kind(env, 7), ","))
check(find_msg(env, "^e|dead||") ~= nil and find_msg(env, "^e|down||") == nil, "(12.31 dw) the other player is told 'dead', not 'down'")
check(env.op_flags[#env.op_flags] == "false:re7mp_dead", "(12.31 dw) the player's controls are locked through the keyed flag: " .. tostring(env.op_flags[#env.op_flags]))
check(flag_bit(env, 32), "(12.31 dw) my packets say 'no position' while I am dead")
check(texts_have(env, "YOU ARE DEAD and spectating"), "(12.31 dw) the dead player's banner is drawn")

-- the free camera: only the camera moves (W = forward = -z for the turned-off camera), never the player object
env.keys[0x57] = true
live(env, 1.0)
env.keys[0x57] = false
local x1, y1, z1 = cam_pos(env)
check(z1 < z0 - 2.5 and math.abs(x1 - x0) < 0.01, string.format("(12.31 dw) W flies the camera forward: z %.2f -> %.2f", z0, z1))
check(not calls_have("Pl0000.set_Position"), "(12.31 dw) the player object itself is never moved by the flying")
check(math.abs(env.files["re7mp_out.json"].z - z0) < 0.01 and math.abs(env.files["re7mp_out.json"].x - x0) < 0.01, "(12.31 dw) the place I send is where I died, not where the camera is: z " .. tostring(env.files["re7mp_out.json"].z))
env.keys[0x20] = true
live(env, 0.5)
env.keys[0x20] = false
local _, y2 = cam_pos(env)
check(y2 > y1 + 1, string.format("(12.31 dw) Space flies up: y %.2f -> %.2f", y1, y2))
local r = dw_report(env)
check(r and r.i_am_dead == true and r.camera.writes > 10 and r.camera.kept > 10 and r.camera.lost == 0 and r.camera.given_up == false, "(12.31 dw) the debug file counts the camera moves, all kept: " .. tostring(r and r.camera and r.camera.kept))
check(r and r.counts.died == 1 and r.held == "full health, unharmable" and tostring(r.controls):find("locked", 1, true), "(12.31 dw) ...and says how it holds the player and that the controls are locked")

-- 2. a Herb, Chem Fluid or the F8 revive does not bring a dead player back; an autosave does not either
push_msgs(env, { { 7, "e|revive||3.00|1.60|4.00" } })
live(env, 1.5)
push_msgs(env, { { 7, "e|saved|auto|3.00|1.60|4.00" } })
live(env, 1.5)
r = dw_report(env)
check(r.i_am_dead == true and r.counts.revived_by_save == 0 and r.counts.saves_seen == 1, "(12.31 dw) an F8 revive and an autosave leave a dead player dead: " .. tostring(r.counts.saves_seen))
check(find_msg(env, "^e|up||") == nil, "(12.31 dw) ...and nothing says they are up")

-- 3. the other player saves at a tape recorder: I come back next to them
push_msgs(env, { { 7, "e|saved|menu|3.00|1.60|4.00" } })
live(env, 1.5)
check(find_msg(env, "^e|up||") ~= nil, "(12.31 dw) the save brings me back: the other player is told 'up'")
check(env.player_hi.f._CurrentHealth == 300, "(12.31 dw) ...with the revive health (30 %): " .. tostring(env.player_hi.f._CurrentHealth))
check(calls_have("Pl0000.set_Position 3.00 0.05 4.00"), "(12.31 dw) ...and the player is moved to the other player's feet (the F4 move)")
check(env.op_flags[#env.op_flags] == "true:re7mp_dead", "(12.31 dw) ...the controls are given back: " .. tostring(env.op_flags[#env.op_flags]))
check(not flag_bit(env, 32), "(12.31 dw) ...and my packets carry a place again")
local zb = select(3, cam_pos(env))
env.keys[0x57] = true
live(env, 0.6)
env.keys[0x57] = false
check(math.abs(select(3, cam_pos(env)) - zb) < 0.01, "(12.31 dw) the camera is not flown any more once I am back")
r = dw_report(env)
check(r.i_am_dead == false and r.counts.revived_by_save == 1 and r.counts.moved_next_to_them == 1 and r.counts.stopped == 1, "(12.31 dw) the counts: revived by a save and moved next to them")

-- 4. an autosave brings them back when the panel box says so
do
    local e2 = world()
    die(e2)
    run_ui(e2)
    local lab = label_of(e2, "An autosave brings them back too")
    check(lab ~= nil, "(12.31 dw) the panel has the autosave box")
    if lab then
        e2.check_override[lab] = true
        run_ui(e2)
        e2.check_override[lab] = nil
        push_msgs(e2, { { 7, "e|saved|auto|3.00|1.60|4.00" } })
        live(e2, 1.5)
        check(find_msg(e2, "^e|up||") ~= nil, "(12.31 dw) with the box ticked an autosave brings them back")
    end
end

-- 5. a cutscene waits; then they come back
do
    local e3 = world()
    die(e3)
    e3.st.playing, e3.st.n = true, 1
    push_msgs(e3, { { 7, "e|saved|menu|3.00|1.60|4.00" } })
    live(e3, 3)
    check(find_msg(e3, "^e|up||") == nil, "(12.31 dw) a cutscene is running: the player stays dead for now")
    check(texts_have(e3, "Coming back when this is over"), "(12.31 dw) ...and the banner says it is waiting")
    e3.st.playing, e3.st.n = false, 0
    live(e3, 7)
    check(find_msg(e3, "^e|up||") ~= nil, "(12.31 dw) the cutscene is over: they come back")
end

-- 6. both dead: a real death (the 9.27 rule); and the other player dead hides all their bodies
do
    local e4 = world({ settings = { death_mode_choice = 3, show_skeleton = true } })
    e4.quads, e4.lines = 0, 0
    live(e4, 0.5)
    check(e4.quads > 0 and e4.lines > 0, "(12.31 dw) before they die the green man and the skeleton are drawn (" .. e4.quads .. " quads, " .. e4.lines .. " lines)")
    push_msgs(e4, { { 7, "e|dead||3.00|1.60|4.00" } })
    live(e4, 0.3)
    push_msgs(e4, { { 7, "h|700|1000|2" } })
    live(e4, 0.5)
    e4.quads, e4.lines, e4.texts = 0, 0, {}
    live(e4, 0.6)
    check(e4.quads == 0 and e4.lines == 0, "(12.31 dw) while they are dead nothing of them is drawn: " .. e4.quads .. " quads, " .. e4.lines .. " lines")
    check(texts_have(e4, "Bob is dead and spectating. Save at a tape recorder"), "(12.31 dw) ...and a note says to save at a tape recorder")
    check(log_has(e4, "Bob is dead (spectating)"), "(12.31 dw) ...and the log says so")
    hit(e4, 0)
    live(e4, 0.5)
    check(e4.player_hi.f._CurrentHealth == 0, "(12.31 dw) both dead: my lethal hit is NOT held (the game ends as usual)")
    check(find_msg(e4, "^e|dead||") == nil, "(12.31 dw) ...and I do not announce a spectator")
    push_msgs(e4, { { 7, "e|up||3.00|1.60|4.00" } })
    live(e4, 0.2)
    push_msgs(e4, { { 7, "h|700|1000|0" } })
    live(e4, 0.5)
    e4.quads, e4.lines = 0, 0
    live(e4, 0.6)
    check(e4.quads > 0 and e4.lines > 0, "(12.31 dw) when they are back their body is drawn again")
end

-- 7. my save is told to the other player
do
    local e5 = world()
    local menu, auto = e5.hooks["app.SaveDataManager.saveFileMenuRequestExecute()"], e5.hooks["app.SaveDataManager.saveFileAutoRequestExecute()"]
    check(menu ~= nil and auto ~= nil, "(12.31 dw) both save methods are hooked")
    if menu and auto then
        menu({})
        auto({})
        live(e5, 0.3)
        check(find_msg(e5, "^e|saved|menu|") ~= nil and find_msg(e5, "^e|saved|auto|") ~= nil, "(12.31 dw) a tape-recorder save and an autosave are told: " .. table.concat(messages_of_kind(e5, 7), ","))
    end
end

-- 8. held at full health, unharmable
do
    local e6 = world({ settings = { death_mode_choice = 3, dw_hold = 2 } })
    die(e6)
    check(e6.player_hi.f._CurrentHealth == 1000, "(12.31 dw hold) held at full health: " .. tostring(e6.player_hi.f._CurrentHealth))
    hit(e6, 400)
    check(e6.player_hi.f._CurrentHealth == 1000, "(12.31 dw hold) a hit is undone before the game looks: " .. tostring(e6.player_hi.f._CurrentHealth))
    local rr = dw_report(e6)
    check(rr.i_am_dead == true and rr.held == "full health, unharmable" and rr.unharmable_refills >= 1, "(12.31 dw hold) the debug file says how it is held: " .. tostring(rr.held) .. " dead=" .. tostring(rr.i_am_dead) .. " refills=" .. tostring(rr.unharmable_refills))
    check(find_msg(e6, "^h|1000|1000|2$") ~= nil, "(12.31 dw hold) the other player is told: 2 (dead) at full health")
    push_msgs(e6, { { 7, "e|saved|menu|3.00|1.60|4.00" } })
    live(e6, 1.5)
    check(e6.player_hi.f._CurrentHealth == 300, "(12.31 dw hold) a save brings them back with the revive health, not the full one: " .. tostring(e6.player_hi.f._CurrentHealth))
    -- (12.53, 4 Dec: "get rid of the 1hp option") an old saved dw_hold = 1 is ignored: full health, unharmable
    local e7 = world({ settings = { death_mode_choice = 3, dw_hold = 1 } })
    die(e7)
    hit(e7, 400)
    live(e7, 1)
    check(e7.player_hi.f._CurrentHealth == 1000, "(12.53 dw hold) an old saved '1 health' is ignored: a hit is undone at full health: " .. tostring(e7.player_hi.f._CurrentHealth))
end

-- 9. a camera that will not move: the flying is given up and says so
do
    local e8 = world({ stuck_camera = true })
    die(e8)
    e8.keys[0x57] = true
    live(e8, 5)
    e8.keys[0x57] = false
    local rr = dw_report(e8)
    check(rr.camera.given_up == true and tostring(rr.camera.status):find("could not be moved", 1, true), "(12.31 dw cam) a camera that does not take the position is given up: " .. tostring(rr.camera.status))
    check(rr.i_am_dead == true, "(12.31 dw cam) ...and the player stays dead and waits for the save")
end

-- 10. Ethan's friend as the other player: the plain downed mode (it revives by walking to you and never saves)
do
    local e9 = world({ setup = function(e) e.files["re7mp_in.json"] = nil end })
    e9.files["re7mp_in.json"] = { seq = 1000, x = 3, y = 1.6, z = 4, qx = 0, qy = 0, qz = 0, qw = 1, flags = 0, recv_count = 1, name = "Ethan's friend", transport = "tcp", role = "host", exe = "0.12", proto = 6 }
    live(e9, 2)
    die(e9)
    check(find_msg(e9, "^e|down||") ~= nil and find_msg(e9, "^e|dead||") == nil, "(12.31 dw) with Ethan's friend the player goes down, not dead")
    local rr = dw_report(e9)
    check(rr.i_am_dead == false and rr.in_use == false, "(12.31 dw) ...and the mode says it is not in use then")
end

-- 11. the exe's choices
do
    local e10 = world({ settings = { death_mode_choice = 4 } })
    e10.files["re7mp_death.json"] = { death_mode = 3, hold = 2, auto_revives = true, seq = 5 }
    live(e10, 3)
    local rr = dw_report(e10)
    check(rr.mode_chosen == true and rr.held == "full health, unharmable" and rr.autosave_revives == true and rr.exe_options.applied == 1, "(12.31 exe) the exe's three choices are applied once: " .. tostring(rr.exe_options and rr.exe_options.says))
    e10.files["re7mp_death.json"].death_mode = 4 -- the same seq: nothing new, the panel's own choice stands
    live(e10, 3)
    rr = dw_report(e10)
    check(rr.mode_chosen == true and rr.exe_options.applied == 1, "(12.31 exe) the same seq is not applied again")
    e10.files["re7mp_death.json"] = { death_mode = 4, hold = 1, auto_revives = false, seq = 6 }
    live(e10, 3)
    rr = dw_report(e10)
    check(rr.mode_chosen == false and rr.held == "full health, unharmable" and rr.exe_options.applied == 2, "(12.53 exe) a new seq is applied: back to Downed and revive; an exe's hold = 1 is ignored")
    local saved = e10.files["re7mp/settings.json"]
    check(type(saved) == "table" and saved.death_mode_choice == 4 and saved.dw_hold == 2 and saved.dw_auto_revives == false, "(12.31 exe) ...and remembered in the script's own settings")
end

-- 12. the labels and the version
do
    local f = io.open(H.SCRIPT, "rb")
    local text = f:read("*a")
    f:close()
    check(text:find('"Dead player spectates until the other saves at a tape recorder (EXPERIMENTAL)"', 1, true) ~= nil, "(12.31) the mode is labelled EXPERIMENTAL in the drop-down")
    local head = text:sub(1, 16384)
    check(head:find('BUILD = "12.67"', 1, true) and head:find('ALPHA = "119"', 1, true) and head:find('RELEASE = "0.12"', 1, true), "(12.31) build 12.31, alpha 8, release 0.12")
end

-- 13. the game's real path: the two phases run every frame (the harness does not run them by itself); the frame's fallback must stay out of the way
do
    local e11 = world()
    die(e11)
    local zs = select(3, cam_pos(e11))
    e11.keys[0x57] = true
    for _ = 1, 20 do
        run_frames(e11, 0.05, 0.05)
        bump_remote(e11)
        for _, ph in ipairs({ "pre:LockScene", "pre:PrepareRendering" }) do if e11.phase_cbs[ph] then e11.phase_cbs[ph]() end end
    end
    e11.keys[0x57] = false
    local moved = zs - select(3, cam_pos(e11))
    check(moved > 3.0 and moved < 4.6, string.format("(12.31 dw cam) with both phases running the camera flies at its own speed (about 4 m in 1 s), not double: %.2f m", moved))
    local rr = dw_report(e11)
    check(tostring(rr.camera.phases):find("LockScene", 1, true) and tostring(rr.camera.phases):find("PrepareRendering", 1, true), "(12.31 dw cam) both game phases are registered: " .. tostring(rr.camera.phases))
end
