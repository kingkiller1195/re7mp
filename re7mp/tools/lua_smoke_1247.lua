-- Checks of build 12.47 (release 0.12, alpha 10) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1247_file).
--   RE7MP_ONLY_1247=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- AS THE FAKE GAME ANSWERS; none of it has been seen in the real game. What the build added (4 Dec):
--   * a pose that has not changed is written to the pose file at most every 0.25 s; a moving player still every 40 ms
--   * the "Slow disk mode" box (remembered) keeps the slow pace (80 ms) on; a bridge file READ of 40 ms or more counts as a stall
--   * the guest house door locks behind the first player through it: the player left OUTSIDE is moved to the one inside
--   * the "Mia's wall throw" box is remembered, and its panel line says what it waits for
local H = ...
local check, vec = H.check, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, bump_remote, log_has, calls_have, ui_has = H.run_frames, H.run_ui, H.bump_remote, H.log_has, H.calls_have, H.ui_has
local function reset_calls() H.set_calls({}) end
local Obj, make_go, weapons_by_type = H.Obj, H.make_go, H.weapons_by_type

local OUT = "re7mp_out.json"
local SLOW_BOX = "Slow disk mode (hard drive): fewer file reads and writes##disk_slow"
local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function writes(env) return (env.files_written or {})[OUT] or 0 end
local function world(setup)
    local env = new_environment()
    build_world(env)
    if setup then setup(env) end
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
-- walk 0.4 m every frame for `secs` seconds (the pose file is written from the camera)
local function walk(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do
        env.camera_pos.x = env.camera_pos.x + 0.4
        run_frames(env, 0.05) bump_remote(env)
    end
end

-- 1. standing still: the pose file is a heartbeat (every 0.25 s), walking: every 40 ms
do
    local env = world()
    local w0 = writes(env)
    live(env, 4)
    local still = writes(env) - w0
    check(still >= 10 and still <= 22, "(12.47 disk) standing still, 4 s: about 16 pose writes, not 80: " .. still)
    local w1 = writes(env)
    walk(env, 2)
    local moving = writes(env) - w1
    check(moving >= 30, "(12.47 disk) walking, 2 s: still a write every frame (40 frames): " .. moving)
    local h = health(env)
    check(h.disk_stalls and h.disk_stalls.counts.idle_skipped > 100, "(12.47 disk) the debug file counts the skipped writes: " .. tostring(h.disk_stalls and h.disk_stalls.counts.idle_skipped))
end

-- 2. the Slow disk mode box: remembered, and the walking pose is written at the slow pace (80 ms: every second 50 ms frame)
do
    local env = world()
    env.check_override[SLOW_BOX] = true
    run_ui(env)
    live(env, 3)
    local w1 = writes(env)
    walk(env, 2)
    local moving = writes(env) - w1
    check(moving >= 15 and moving <= 25, "(12.47 disk) the box on, walking 2 s: the slow pace, about 20 writes: " .. moving)
    local h = health(env)
    check(h.disk_stalls and h.disk_stalls.slow_now == true and h.disk_stalls.forced_by_the_box == true, "(12.47 disk) the report says the slow pace is on, forced by the box")
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].disk_slow == true, "(12.47 disk) ...and the box is remembered (settings disk_slow)")
end

-- 3. the body on a ladder: 0.5 m back by default, a slider that is remembered
do
    local env = world()
    env.slider_override["Friend's body on a ladder: how far back (m)##ladder_back"] = 0.8
    run_ui(env)
    live(env, 3)
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].ladder_back_m == 0.8, "(12.47 ladder) the slider is remembered (settings ladder_back_m): " .. tostring(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].ladder_back_m))
end

-- 4. the wall-throw box is remembered and says what it waits for
do
    local env = world()
    run_ui(env)
    local label
    for l in pairs(env.seen_checks or {}) do
        if l:sub(1, #"    Mia's wall throw (scene c01e04_00)") == "    Mia's wall throw (scene c01e04_00)" then label = l end
    end
    check(label ~= nil and label:find("Remembered##solowindow", 1, true) ~= nil, "(12.47 solo) the wall-throw box says it is remembered")
    check(ui_has(env, "OFF: Mia's wall throw is shared as usual"), "(12.47 solo) ...and the panel says what the off box does")
    if label then env.check_override[label] = true end
    run_ui(env)
    live(env, 3)
    check(ui_has(env, "ON, waiting: nothing changes until Mia's wall throw (c01e04_00) starts"), "(12.47 solo) ticked: the panel says it waits for the scene")
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].solo_wall == true, "(12.47 solo) ...and it is saved (settings solo_wall)")
end

-- 5. the guest house door locks behind the first player: the player left outside is moved to the one inside
do
    local ID = "46cfc6f8-de59-019d-2ad76e4bfcf296bc"
    local function make_door(env, o)
        local d
        local g = Obj.new("via.GUID", {}, { mData1 = 0x46cfc6f8, mData2 = 0xde59, mData3 = 0x019d, mData4_0 = 0x2a, mData4_1 = 0xd7, mData4_2 = 0x6e, mData4_3 = 0x4b,
            mData4_4 = 0xfc, mData4_5 = 0xf2, mData4_6 = 0x96, mData4_7 = 0xbc })
        local go = make_go("sm1050_GuestHouseDoor", vec(19.3, 0, 4.5))
        d = Obj.new("app.DoorPush", {
            get_doorState = function() return d.st end,
            get_isLocked = function() return d.locked end,
            get_GameObject = function() return go end,
            get_currentAngle = function() return 0 end,
            unlockDoor = function() d.locked = false end,
            set_pauseAutoMoving = function() end,
        }, { SaveGUID = g, IsAutoClosable = true, MaxOpenAngle = 90, CurrentMaxOpenAngle = 90, AutoOpenRotationSpeed = 50, AutoOpenEaseType = 0,
            AutoCloseRotationSpeed = 50, AutoCloseEaseType = 0, IsOpenFront = true })
        d.st, d.locked = 0, false
        d.addr = 0x7000
        return d
    end
    local function door_world(me_z, friend_cam_z, setup)
        local door
        local env = world(function(e)
            door = make_door(e)
            weapons_by_type["app.DoorPush"] = { door }
            e.player:call("get_Transform"):call("set_Position", vec(19.3, 0, me_z))
            if setup then setup(e) end
        end)
        env.files["re7mp_in.json"].x, env.files["re7mp_in.json"].y, env.files["re7mp_in.json"].z = 19.3, 1.6, friend_cam_z
        live(env, 2)
        return env, door
    end
    local function lock_and_report(env, door)
        reset_calls()
        door.locked = true
        live(env, 3)
        return health(env).doors
    end

    -- outside (z 1.0), the friend inside (feet at z 7.0): I am moved to their feet
    local env, door = door_world(1.0, 7.0)
    local r = lock_and_report(env, door)
    check(calls_have("Pl0000.set_Position 19.30 0.05 7.00"), "(12.47 door) the door locks, I am outside, the friend inside: I am moved to their feet")
    check(r and r.behind_door and r.behind_door.counts.locks == 1 and r.behind_door.counts.moved == 1, "(12.47 door) the debug file: one lock seen, one move: " .. tostring(r and r.behind_door and r.behind_door.counts.last))

    -- inside already: nothing moves
    local env2, door2 = door_world(7.0, 7.5)
    local r2 = lock_and_report(env2, door2)
    check(not calls_have("Pl0000.set_Position") and r2.behind_door.counts.not_outside == 1, "(12.47 door) I am already inside: nobody moves: " .. tostring(r2.behind_door.counts.last))

    -- the friend is outside too (not through yet): I wait, and nothing moves
    local env3, door3 = door_world(1.0, 2.0)
    local r3 = lock_and_report(env3, door3)
    check(not calls_have("Pl0000.set_Position") and r3.behind_door.waiting_now == true, "(12.47 door) the friend is not through yet: I wait, nothing moves")

    -- the box off: the lock is seen and nothing is done
    local env4, door4 = door_world(1.0, 7.0, function() end)
    env4.check_override["Move me to my friend when the guest house door locks me out##door_behind"] = false
    run_ui(env4)
    local r4 = lock_and_report(env4, door4)
    check(not calls_have("Pl0000.set_Position") and r4.behind_door.counts.locks == 0, "(12.47 door) with the box off nothing is watched")
end
