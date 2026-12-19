-- Checks of build 12.50 (release 0.12, alpha 10) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1250_file).
--   RE7MP_ONLY_1250=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. What the build added (4 Dec), and where each part is tested:
--   * the interaction log (every successInteract once per object: type, names, place, what the button sync does)    -> here
--   * the friend's body at a prop stands 0.15 m back (was 0.3), saved under a new key                               -> lua_smoke_1248.lua
--   * the joiner refuses a hand-over of a body that is asleep, one that froze here before, Jack's garage scene     -> lua_smoke_1221.lua ("12.50 ..."); the garage refusal is NOT tested (it calls
--                                                                                                                    CFG.pool.garage_rule, which lua_smoke_1204.lua tests)
local H = ...
local check, vec, Obj, make_go = H.check, H.vec, H.Obj, H.make_go
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has = H.run_frames, H.run_ui, H.bump_remote, H.log_has

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function world()
    local env = new_environment()
    build_world(env)
    load_script(env)
    host_role_files(env, "host", "tcp")
    live(env, 3)
    return env
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end

-- the game calls successInteract on a component: the hook (installed at start) is run with the component as the call's second argument, as REFramework does
local function interact(env, type_name, object, x, z)
    local go = make_go(object, vec(x, 0.5, z), {})
    local comp = Obj.new(type_name, { get_GameObject = function() return go end })
    local hook = env.hooks["app.InteractObjectBase.successInteract"]
    if hook then hook({ nil, comp }) end
    return hook ~= nil
end

do
    local env = world()
    check(interact(env, "app.InteractSendFsm", "sm2540_Crusher01B_PushOn", -34.1, 17.6), "(12.50 ilog) the hook on app.InteractObjectBase.successInteract is installed")
    interact(env, "app.InteractSendFsm", "sm2540_Crusher01B_PushOn", -34.1, 17.6) -- the same object again: counted, not listed twice
    interact(env, "app.InteractCraftTable", "sm2999_CraftTable01A_Open", -20.5, 8.2) -- a type the button sync does not know: the table of the Nightmare DLC would look like this
    local il = health(env).interaction_log
    check(il and il.status == "hooked" and il.counts.calls == 3 and il.counts.logged == 2 and il.counts.repeats == 1, "(12.50 ilog) 3 calls, 2 objects, 1 repeat: " .. tostring(il and il.counts and il.counts.calls) .. "/" .. tostring(il and il.counts and il.counts.logged) .. "/" .. tostring(il and il.counts and il.counts.repeats))
    local e1, e2 = il and il.entries and il.entries[1], il and il.entries and il.entries[2]
    check(e1 and e1.object == "sm2540_Crusher01B_PushOn" and e1.count == 2 and e1.button_sync == "shared as a button", "(12.50 ilog) a push button is listed with its count and 'shared as a button': " .. tostring(e1 and e1.button_sync))
    check(e2 and e2.type == "app.InteractCraftTable" and e2.place == "-20.5,0.5,8.2" and tostring(e2.button_sync):find("no sync path", 1, true), "(12.50 ilog) a craft table is listed with its place and 'no sync path': " .. tostring(e2 and e2.place) .. " / " .. tostring(e2 and e2.button_sync))
    check(log_has(env, "interaction: app.InteractCraftTable on sm2999_CraftTable01A_Open"), "(12.50 ilog) the journal says it once")
    check(not log_has(env, "script error"), "(12.50 ilog) no script error")
end

do -- the list stops at its maximum and says how many were dropped; a component that answers nothing is not an error
    local env = world()
    for i = 1, 85 do interact(env, "app.InteractSendFsm", "sm1000_Obj" .. i .. "_Push", i, i) end
    local hook = env.hooks["app.InteractObjectBase.successInteract"]
    hook({ nil, Obj.new("app.InteractSendFsm", {}) }) -- no GameObject at all
    local il = health(env).interaction_log
    check(il and #il.entries == 80 and il.counts.dropped >= 5 and il.counts.errors == 0, "(12.50 ilog) at most 80 are kept, the rest counted, and a body-less component is no error: " .. tostring(il and #il.entries) .. " kept, " .. tostring(il and il.counts.dropped) .. " dropped, " .. tostring(il and il.counts.errors) .. " errors")
end

-- (12.54, 4 Dec: "when someone presses the banned footage menu option it acts like a new dlc game is being started when it is just being put into a seperate menu") the first
-- newGameRequest_Chapter7 is the Banned Footage MENU: not held, nobody hidden; a second one within 10 minutes is the episode: held for both players as before
do
    local env = new_environment()
    build_world(env)
    H.make_td("app.GameManager", { methods = { newGameRequest = {}, newGameRequest_Chapter7 = {} } }) -- (only what this check needs)
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 3)
    local hk = env.hooks["app.GameManager.newGameRequest_Chapter7"]
    check(hk ~= nil, "(12.54 dlc) set-up: the DLC start call is hooked")
    local gm = Obj.new("app.GameManager", {})
    local r1 = hk and hk({ 0, gm })
    live(env, 1)
    check(r1 ~= 1 and log_has(env, "the Banned Footage menu opens"), "(12.54 dlc) the first call (pressing Banned Footage) is NOT held: " .. tostring(r1))
    check(not log_has(env, "Waiting for the other player"), "(12.54 dlc) ...no ready check starts and nobody is hidden")
    live(env, 30)
    local r2 = hk and hk({ 0, gm })
    live(env, 1)
    check(r2 == 1, "(12.54 dlc) the next call 30 s later (the episode picked in that menu) is held for both players: " .. tostring(r2))
    check(not log_has(env, "script error"), "(12.54 dlc) no script error")
end

-- (12.55, 4 Dec, the owner's probe runs) THE GAME FLOW DECIDES: flow 19 (the Banned Footage press, and Vol. 1 / Vol. 2's own menus) is a menu, never held, however soon it
-- follows another; flows 14 to 17 and 20 (the episodes) are held
do
    local env = new_environment()
    build_world(env)
    H.make_td("app.GameManager", { methods = { newGameRequest = {}, newGameRequest_Chapter7 = {} } })
    local st = { flow = 19 }
    env.singletons["app.GameFlowFsmManager"] = Obj.new("app.GameFlowFsmManager", { get_CurrentMainGameFlow = function() return st.flow end })
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 3)
    local hk = env.hooks["app.GameManager.newGameRequest_Chapter7"]
    local gm = Obj.new("app.GameManager", {})
    local r1 = hk and hk({ 0, gm }) -- the press on the title screen (chapter 3, flow 19)
    live(env, 4)
    local r2 = hk and hk({ 0, gm }) -- Vol. 1's menu, 4 s later (chapter 28, flow 19)
    live(env, 1)
    check(r1 ~= 1 and r2 ~= 1 and log_has(env, "a DLC menu opens (game flow 19)"), "(12.55 dlc) flow 19 twice in 4 s (the press, then Vol. 1's menu): neither is held: " .. tostring(r1) .. " " .. tostring(r2))
    check(not log_has(env, "Waiting for the other player"), "(12.55 dlc) ...no ready check")
    st.flow = 16 -- an episode of Vol. 1
    live(env, 20)
    local r3 = hk and hk({ 0, gm })
    live(env, 1)
    check(r3 == 1 and log_has(env, "an episode starts (game flow 16)"), "(12.55 dlc) flow 16 (an episode) is held for both players: " .. tostring(r3))
    local dl = health(env).dlc_starts
    check(dl and dl.calls and #dl.calls >= 3 and dl.calls[1].flow == 19 and dl.calls[1].treated_as_menu == true and dl.calls[#dl.calls].flow == 16, "(12.55 dlc) the debug file lists each call with its flow")
    check(not log_has(env, "script error"), "(12.55 dlc) no script error")
end
