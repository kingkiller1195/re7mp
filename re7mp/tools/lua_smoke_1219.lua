-- Checks of build 12.19 (release 0.12, alpha 4) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1219_file).
--   RE7MP_ONLY_1219=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build added (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. WEAPON SOUNDS (kind 28, CFG.snd): the sender tells the held weapon's sound files once (p|), its flash and smoke (x| / y|), each shot (s|) and each swing (w|); the receiver builds
--      one sound object from those files and plays the weapon's own trigger (shot 3908091806, swing 1824153269, reload 3551833905) from the other player's place; flash and smoke
--      through an effect player (kill, then start); swings through my own copy of the weapon (or my own knife). Bad paths are refused.
--   2. LOOSE PROPS (kind 29, CFG.phys): a chair I push (it moved while I stood within 2.5 m) is told; the other game moves its copy (body off, Transform, RigidBodySet, body on); a prop that
--      did not stay put is counted and the writing stops after 6 in a row; body parts, weapons and breakables are left alone.
--   Not run here: the real game's sound containers, effects and rigid bodies. The reload sender (my own reload overlay) is only exercised through the receiver.
local H = ...
local check, Obj, make_td, make_go, make_scene, vec = H.check, H.Obj, H.make_td, H.make_go, H.make_scene, H.vec
local new_environment, build_world, load_script, host_role_files = H.new_environment, H.build_world, H.load_script, H.host_role_files
local run_frames, run_ui, ui_has, texts_have, log_has, calls_have = H.run_frames, H.run_ui, H.ui_has, H.texts_have, H.log_has, H.calls_have
local messages_of_kind, push_msgs, bump_remote = H.messages_of_kind, H.push_msgs, H.bump_remote

local BOX_SND = "Weapon sounds: the other player's shots, reloads and knife / axe swings are heard from their body (their weapon's own sound files are sent once)##soundsync"
local BOX_FX = "Muzzle flash and gun smoke on the other player's shots##soundfx"
local BOX_PHYS = "Pushed props: a chair, bottle or bucket one of you kicks or pushes is moved for the other too##propsync"
local SHOT, SWING, RELOAD = 3908091806, 1824153269, 3551833905

local function live(env, secs)
    for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) bump_remote(env) end
end
local function health(env)
    live(env, 1.2)
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 0.6)
    return env.files["re7mp/debug.json"].health
end
local function holder_of(path) return Obj.new("via.render.MeshResourceHolder", { get_ResourcePath = function() return path end }) end

local GUN_FILES = { "Sound/Resource/snd_container/snd_container_wp1210.wcc", "Sound/Resource/snd_eventlist_wp1210.wel", "Sound/Resource/snd_SWITCH/snd_SWITCH_MT_TYPE_WP.wcmsw",
    "Sound/Resource/snd_SWITCH/snd_SWITCH_WP_CHARACTER_TYPE.wcsw", "Sound/Resource/snd_SWITCH/snd_SWITCH_WP_BULLET_CUSTOM.wcsw" }
local FLASH = "VFX/VFX_Resource/vfx_efd_capcom_muzzle_00_000_0000.efx"
local SMOKE = "VFX/VFX_Resource/vfx_efd_capcom_gunsmoke_00_000_0000.efx"

-- a weapon object as my player has it: a drawn mesh, a sound container with its files, app.Weapon, and (a gun) the flash and smoke lists
local function weapon_child(name, mesh, mdf, opts)
    opts = opts or {}
    local mc = Obj.new("via.render.Mesh", { getMesh = function() return holder_of(mesh .. ".mesh") end, get_Material = function() return holder_of(mdf .. ".mdf2") end })
    local comps = { mc }
    local files = opts.files or GUN_FILES
    local cont = Obj.new("app.WwiseContainerApp", {
        getContainableAssetCount = function() return #files end,
        getContainableAsset = function(_, i) return Obj.new("via.wwise.ContainableResourceHolder", { get_ResourcePath = function() return files[i + 1] end }) end,
        ["trigger(System.UInt32, via.GameObject)"] = function(_, id) opts.own_triggers[#opts.own_triggers + 1] = id end,
        ["trigger(System.UInt32, via.vec3)"] = function(_, id) opts.own_triggers[#opts.own_triggers + 1] = id end })
    comps[#comps + 1] = cont
    local weapon = Obj.new("app.Weapon", {}, { IsAttacking = false })
    comps[#comps + 1] = weapon
    if opts.gun then
        local function list_of(path)
            local el = Obj.new("app.EffectElement", { getResources = function() return holder_of(path) end }, { TargetID = "Handgun" })
            local elements = Obj.new("System.List", { get_Count = function() return 1 end, get_Item = function() return el end })
            local d = Obj.new("app.EffectData", {}, { Elements = elements })
            return Obj.new("System.List", { get_Count = function() return 1 end, get_Item = function() return d end })
        end
        comps[#comps + 1] = Obj.new("app.EPVExpertMuzzleFlush", {}, { DataList = list_of(FLASH) })
        comps[#comps + 1] = Obj.new("app.EPVExpertGunSmoke", {}, { DataList = list_of(SMOKE) })
    end
    local go = make_go(name, vec(0, 0, 0), comps)
    go.drawn = opts.drawn ~= false
    go.m.get_DrawSelf = function() return go.drawn end
    go.xf.m.get_LocalPosition = function() return vec(0.05, -0.02, 0.1) end
    go.xf.m.get_LocalRotation = function() return { w = 0.7071, x = 0, y = 0.7071, z = 0 } end
    go.xf.m.get_ParentJoint = function() return "R_Wep" end
    go.weapon = weapon
    return go
end
local function give_children(env, kids)
    local p = env.player
    for i, k in ipairs(kids) do k.xf._next = kids[i + 1] and kids[i + 1].xf or nil end
    p.xf.m.get_Child = function() return kids[1] and kids[1].xf or nil end
    env.kids = kids
end

-- the receiving half: new sound objects and effect players are made by via.GameObject.create in my player's folder and logged
local function sound_fakes(env)
    env.snd = { made = {}, log = {}, triggers = {}, fx = {}, knows = true }
    local folder = Obj.new("via.Folder", {})
    env.snd.folder = folder
    env.player.m.get_Folder = function() return folder end
    make_td("via.GameObject", { methods = { ["create(System.String, via.Folder)"] = { static = true, call = function(_, _, name, f)
        local comps = {}
        local go = make_go(name, vec(0, 0, 0), comps)
        go.snd_name, go.folder = name, f
        go.m["createComponent(System.Type)"] = function(_, t)
            local c
            if t == "via.wwise.WwiseContainer" then
                c = Obj.new(t, {}, { files = 0, assets = {} })
                c.m.setContainableAssetCount = function(_, n) c.f.files = n end
                c.m.setContainableAsset = function(_, i, h) c.f.assets[i + 1] = h end
                c.m.set_Enabled = function(_, v) env.snd.log[#env.snd.log + 1] = name .. " enabled " .. tostring(v) end
                c.m.awake = function() env.snd.log[#env.snd.log + 1] = name .. " awake" end
                c.m.start = function() env.snd.log[#env.snd.log + 1] = name .. " start" end
                c.m["exists(System.UInt32)"] = function(_, id) return (env.snd.knows == true and (id == SHOT or id == SWING or id == RELOAD)) or (env.snd.knows == "noshot" and (id == SWING or id == RELOAD)) end
                c.m["trigger(System.UInt32, via.GameObject)"] = function(_, id) env.snd.triggers[#env.snd.triggers + 1] = { id = id, name = name, via = "body" } end
                c.m["trigger(System.UInt32, via.vec3)"] = function(_, id, p) env.snd.triggers[#env.snd.triggers + 1] = { id = id, name = name, via = "place", pos = p } end
            elseif t == "via.effect.EffectPlayer" then
                c = Obj.new(t, {}, { res = nil })
                c.m.set_Resource = function(_, h) c.f.res = h end
                c.m.set_Action = function(_, a) env.snd.fx[#env.snd.fx + 1] = { name = name, action = a } end
            end
            if c then comps[#comps + 1] = c end
            return c
        end
        env.snd.made[#env.snd.made + 1] = go
        return go
    end } } })
    make_td("app.PlayerGun", { methods = { shoot = {}, shootStart = {}, reload = {} } })
end

local function world(role, opts)
    opts = opts or {}
    local env = new_environment()
    build_world(env)
    sound_fakes(env)
    if opts.kids then give_children(env, opts.kids(env)) end
    if opts.before_load then opts.before_load(env) end
    load_script(env)
    host_role_files(env, role or "host", "tcp")
    env.camera_pos = vec(0, 1.6, 0)
    live(env, opts.secs or 3)
    return env
end
local function count_trig(env, id) local n = 0 for _, t in ipairs(env.snd.triggers) do if t.id == id then n = n + 1 end end return n end
local function msgs28(env) return messages_of_kind(env, 28) end
local function starts(list, prefix) local n = 0 for _, m in ipairs(list) do if m:sub(1, #prefix) == prefix then n = n + 1 end end return n end

-- =============================================================================================
-- 1. the sender: files once, a shot, a swing
-- =============================================================================================
do
    local own = {}
    local env = world("host", { kids = function(e) return { weapon_child("wp1210_Handgun_Item", "Weapon/wp1210_Handgun/wp1210_Handgun", "Weapon/wp1210_Handgun/wp1210", { gun = true, own_triggers = own }) } end, secs = 5 })
    live(env, 3)
    local m = msgs28(env)
    check(starts(m, "p|wp1210|") >= 1, "(12.19 send) the held gun's sound files go out as p| messages: " .. starts(m, "p|wp1210|"))
    local joined = {}
    local longest = 0
    for _, t in ipairs(m) do
        longest = math.max(longest, #t)
        if t:sub(1, 2) == "p|" then
            local list = t:match("^p|wp1210|%d+|%d+|(.+)$")
            for p in (list or ""):gmatch("[^;]+") do joined[#joined + 1] = p end
        end
    end
    check(#joined == #GUN_FILES, "(12.19 send) all " .. #GUN_FILES .. " files are in the chunks, once: " .. #joined)
    check(longest <= 180, "(12.19 send) no message is over the wire limit: " .. longest)
    check(starts(m, "x|wp1210|" .. FLASH) == 1 and starts(m, "y|wp1210|" .. SMOKE) == 1, "(12.19 send) the flash and the smoke file are told once each")
    live(env, 4)
    check(starts(msgs28(env), "p|wp1210|") == starts(m, "p|wp1210|"), "(12.19 send) the files are not sent again while the weapon stays")
    check(starts(m, "s|") == 0, "(12.19 send) no shot told before a shot")
    env.hooks["app.PlayerGun.shoot"]({ 0 })
    live(env, 0.2)
    env.hooks["app.PlayerGun.shootStart"]({ 0 })
    live(env, 0.6)
    m = msgs28(env)
    check(starts(m, "s|wp1210|1") == 1, "(12.19 send) one bullet (shoot and shootStart together) is ONE shot told: " .. starts(m, "s|wp1210|1"))
    env.hooks["app.PlayerGun.shoot"]({ 0 })
    live(env, 1)
    check(starts(msgs28(env), "s|wp1210|1") == 2, "(12.19 send) the next bullet is another: " .. starts(msgs28(env), "s|wp1210|1"))
    check(starts(msgs28(env), "w|") == 0, "(12.19 send) a gun's app.Weapon turning on is no swing")
    local h = health(env).weapon_sound
    check(h and h.hash_matches_their_ids == true, "(12.19 send) my own hash of the three trigger names gives the ids their game was heard with")
    check(h and h.counts.shots_seen == 2 and h.held_weapon == "wp1210", "(12.19 send) the debug file: 2 shots seen, holding wp1210: " .. tostring(h and h.counts.shots_seen))
    check(not log_has(env, "script error"), "(12.19 send) no script error")
end

do -- a knife: a swing is IsAttacking turning on
    local own = {}
    local env = world("host", { kids = function(e) return { weapon_child("wp1190_Knife_Item", "Weapon/wp1190_Knife/wp1190_Knife", "Weapon/wp1190_Knife/wp1190", { own_triggers = own, files = { "Sound/Resource/snd_container/snd_container_wp1190.wcc" } }) } end, secs = 6 })
    check(starts(msgs28(env), "p|wp1190|") == 1 and starts(msgs28(env), "x|") == 0, "(12.19 swing) the knife's file goes out; it has no flash or smoke")
    env.kids[1].weapon.f.IsAttacking = true
    live(env, 0.6)
    check(starts(msgs28(env), "w|wp1190") == 1, "(12.19 swing) the swing is told once: " .. starts(msgs28(env), "w|wp1190"))
    live(env, 1)
    check(starts(msgs28(env), "w|wp1190") == 1, "(12.19 swing) ...not again while IsAttacking stays on")
    env.kids[1].weapon.f.IsAttacking = false
    live(env, 0.5)
    env.kids[1].weapon.f.IsAttacking = true
    live(env, 0.6)
    check(starts(msgs28(env), "w|wp1190") == 2, "(12.19 swing) the next swing is another one: " .. starts(msgs28(env), "w|wp1190"))
end

-- =============================================================================================
-- 2. the receiver: files, a shot, a swing
-- =============================================================================================
do
    local env = world("join")
    local chunk1 = "p|wp1210|1|2|" .. GUN_FILES[1] .. ";" .. GUN_FILES[2] .. ";" .. GUN_FILES[3]
    local chunk2 = "p|wp1210|2|2|" .. GUN_FILES[4] .. ";" .. GUN_FILES[5]
    push_msgs(env, { { 28, chunk2 }, { 28, chunk1 }, { 28, "x|wp1210|" .. FLASH }, { 28, "y|wp1210|" .. SMOKE } })
    live(env, 0.6)
    local h = health(env).weapon_sound
    check(h and h.weapons_known[1] and h.weapons_known[1]:find("wp1210 (5 files", 1, true), "(12.19 hear) the files of both chunks (in either order) are put together: " .. tostring(h and h.weapons_known[1]))
    check(#env.snd.made == 0, "(12.19 hear) nothing is built until there is something to play")
    push_msgs(env, { { 28, "s|wp1210|1" } })
    live(env, 2.5)
    local made = {}
    for _, r in ipairs(env.resources and env.resources.made or {}) do made[#made + 1] = r end
    local loaded = 0
    for _, r in ipairs(made) do if r:find("via.wwise.ContainableResource Sound/", 1, true) then loaded = loaded + 1 end end
    check(loaded == #GUN_FILES, "(12.19 hear) the five sound files are loaded as resources: " .. loaded)
    local snd_go
    for _, g in ipairs(env.snd.made) do if g.snd_name == "re7mp_snd_wp1210" then snd_go = g end end
    check(snd_go ~= nil and snd_go.folder == env.snd.folder, "(12.19 hear) a sound object is made in my player's folder")
    local flags = table.concat(env.snd.log, ";")
    check(flags:find("enabled false", 1, true) and flags:find("enabled true", 1, true) and flags:find("awake", 1, true) and flags:find("start", 1, true), "(12.19 hear) it is switched off and on, awake and started: " .. flags)
    check(count_trig(env, SHOT) == 1, "(12.19 hear) the shot trigger is played once: " .. count_trig(env, SHOT))
    check(env.snd.triggers[1] and env.snd.triggers[1].via == "place", "(12.19 hear) from the other player's place (no body made in this fake)")
    local fxs = {}
    for _, f in ipairs(env.snd.fx) do fxs[#fxs + 1] = f.name:sub(1, 12) .. f.action end
    local kills, starts_n = 0, 0
    for _, f in ipairs(env.snd.fx) do if f.action == 2 then kills = kills + 1 elseif f.action == 1 then starts_n = starts_n + 1 end end
    check(kills == 2 and starts_n == 2, "(12.19 hear) the flash and the smoke are each killed, then started: kill " .. kills .. ", start " .. starts_n)
    local made_fx = {}
    for _, r in ipairs(env.resources.made) do if r:find("EffectResource", 1, true) then made_fx[#made_fx + 1] = r end end
    check(#made_fx == 2, "(12.19 hear) their two effect files are loaded: " .. #made_fx)
    push_msgs(env, { { 28, "s|wp1210|2" } })
    live(env, 1.5)
    check(count_trig(env, SHOT) == 3 and #env.snd.made == 3, "(12.19 hear) two shots in one message are two plays on the SAME sound object (no new object): " .. count_trig(env, SHOT) .. " plays, " .. #env.snd.made .. " objects (1 sound + 2 effects)")
    h = health(env).weapon_sound
    check(h and h.counts.played_shot == 3 and h.counts.built == 1 and h.sound_objects[1] and h.sound_objects[1]:find("ready", 1, true), "(12.19 hear) the debug file: 3 shots played, 1 object built, ready: " .. tostring(h and h.counts.played_shot))
    check(not log_has(env, "script error"), "(12.19 hear) no script error")
end

do -- a shot of a weapon whose files never came: after the wait the handgun's files stand in; "-" is the stand-in at once
    local env = world("join")
    push_msgs(env, { { 28, "s|-|1" } })
    live(env, 2)
    check(count_trig(env, SHOT) == 1, "(12.19 hear) a shot of an unknown weapon is the stand-in's bang: " .. count_trig(env, SHOT))
    push_msgs(env, { { 28, "s|wp1030|1" } })
    live(env, 1)
    check(count_trig(env, SHOT) == 1, "(12.19 hear) a shotgun's files are waited for (they may be on the way)")
    live(env, 3)
    check(count_trig(env, SHOT) == 2, "(12.19 hear) ...and after 2.5 s the stand-in is used: " .. count_trig(env, SHOT))
end

do -- a gun whose files do not know the shot: the stand-in's bang
    local env = world("join")
    push_msgs(env, { { 28, "p|wp1030|1|1|" .. GUN_FILES[1] } })
    live(env, 0.5)
    env.snd.knows = "noshot"
    push_msgs(env, { { 28, "s|wp1030|1" } })
    live(env, 3)
    local h = health(env).weapon_sound
    check(count_trig(env, SHOT) == 0 and h.counts.no_trigger >= 1, "(12.19 hear) when no sound object knows the shot nothing is played and it is counted: " .. h.counts.no_trigger)
end

do -- swings: through my own copy of that weapon, else my own knife
    local own_axe, own_knife = {}, {}
    local env = world("join", { kids = function(e) return {
        weapon_child("wp0040_Axe_Item", "Weapon/wp0040_axe/wp0040_axe", "Weapon/wp0040_axe/wp0040", { drawn = false, own_triggers = own_axe }),
        weapon_child("wp1190_Knife_Item", "Weapon/wp1190_Knife/wp1190_Knife", "Weapon/wp1190_Knife/wp1190", { drawn = false, own_triggers = own_knife }) } end })
    push_msgs(env, { { 28, "w|wp0040" } })
    live(env, 1)
    check(#own_axe == 1 and own_axe[1] == SWING and #own_knife == 0, "(12.19 swing) the other player's axe swing is played through my own axe: " .. #own_axe)
    push_msgs(env, { { 28, "w|wp1190" } })
    live(env, 1)
    check(#own_knife == 1 and own_knife[1] == SWING, "(12.19 swing) their knife swing through my own knife: " .. #own_knife)
    push_msgs(env, { { 28, "w|wp1120" } })
    live(env, 1)
    check(#own_knife == 2, "(12.19 swing) a blade I do not have is played through my knife: " .. #own_knife)
    local h = health(env).weapon_sound
    check(h.counts.played_swing == 3 and h.counts.own_copy_swings == 2 and h.counts.knife_standin_swings == 1, "(12.19 swing) the debug file counts them: " .. h.counts.played_swing .. " / " .. h.counts.own_copy_swings .. " / " .. h.counts.knife_standin_swings)
end

do -- reloads play the reload trigger from the sound object
    local env = world("join")
    push_msgs(env, { { 28, "p|wp1210|1|1|" .. GUN_FILES[1] .. ";" .. GUN_FILES[2] .. ";" .. GUN_FILES[3] } })
    live(env, 0.5)
    push_msgs(env, { { 28, "r|wp1210" } })
    live(env, 3)
    check(count_trig(env, RELOAD) == 1, "(12.19 hear) a reload plays the reload trigger: " .. count_trig(env, RELOAD))
end

-- =============================================================================================
-- 3. what is refused, limited, switched off
-- =============================================================================================
do
    local env = world("join")
    push_msgs(env, { { 28, "p|wp1210|1|1|Sound/../../evil.wcc" }, { 28, "p|wp1210|1|1|C:/Windows/evil.wcc" }, { 28, "x|wp1210|VFX/a.txt" }, { 28, "x|wp1210|Props/a.efx" },
        { 28, "s|xx|1" }, { 28, "p|wp1210|3|2|Sound/a.wcc" }, { 28, "zzz" }, { 28, "w|../x" } })
    live(env, 2)
    local h = health(env).weapon_sound
    check(h.counts.bad_message >= 7, "(12.19 refuse) paths outside Sound/ and VFX/, '..', bad names and numbers are refused: " .. h.counts.bad_message)
    push_msgs(env, { { 28, "s|wp1210|1" } })
    live(env, 4)
    check(#env.snd.made == 0 or (env.snd.made[1] and env.snd.made[1].snd_name == "re7mp_snd_standin"), "(12.19 refuse) nothing the other player named is loaded: " .. tostring(env.snd.made[1] and env.snd.made[1].snd_name))
    local bad = 0
    for _, r in ipairs(env.resources and env.resources.made or {}) do if r:find("evil", 1, true) or r:find("Windows", 1, true) or r:find("a.txt", 1, true) then bad = bad + 1 end end
    check(bad == 0, "(12.19 refuse) no refused path was ever asked of the game's resource loader: " .. bad)
end

do -- a burst of shots is capped
    local env = world("join")
    local list = {}
    for _ = 1, 20 do list[#list + 1] = { 28, "s|-|3" } end
    push_msgs(env, list)
    live(env, 1)
    local h = health(env).weapon_sound
    check(h.counts.played_shot <= 8 + 8, "(12.19 limit) a burst is played at most " .. 8 .. " a second (plus the second after it): " .. h.counts.played_shot)
end

do -- no sound files can be loaded: counted, no error
    local env = new_environment()
    build_world(env)
    sound_fakes(env)
    env.resources = { made = {}, refuse = {}, none = false }
    for _, p in ipairs(GUN_FILES) do env.resources.refuse[p] = true end
    load_script(env)
    host_role_files(env, "join", "tcp")
    live(env, 3)
    push_msgs(env, { { 28, "p|wp1210|1|1|" .. GUN_FILES[1] .. ";" .. GUN_FILES[2] } })
    live(env, 0.5)
    push_msgs(env, { { 28, "s|wp1210|1" } })
    live(env, 3)
    local h = health(env).weapon_sound
    check(count_trig(env, SHOT) == 0 and h.counts.build_failed >= 1 and h.counts.errors == 0, "(12.19 refuse) files the game will not load: nothing played, counted, no error: " .. tostring(h.counts.build_failed))
    check(not log_has(env, "script error"), "(12.19 refuse) no script error")
end

do -- the box is off: nothing is sent, nothing is played; the choices are remembered
    local env = world("join")
    run_ui(env)
    env.check_override[BOX_SND] = false
    run_ui(env)
    run_ui(env)
    push_msgs(env, { { 28, "s|-|1" } })
    live(env, 2)
    check(count_trig(env, SHOT) == 0, "(12.19 off) with the sound box off nothing is played: " .. count_trig(env, SHOT))
    local s = env.files["re7mp/settings.json"]
    check(s and s.sound_sync == false and s.sound_fx == true and s.prop_sync == true, "(12.19 off) the choices are remembered: " .. tostring(s and s.sound_sync) .. " " .. tostring(s and s.sound_fx) .. " " .. tostring(s and s.prop_sync))
end

do -- the flash box off: the sound plays, the flash does not
    local env = world("join")
    run_ui(env)
    env.check_override[BOX_FX] = false
    run_ui(env)
    run_ui(env)
    push_msgs(env, { { 28, "p|wp1210|1|1|" .. table.concat(GUN_FILES, ";"):sub(1, 140) }, { 28, "x|wp1210|" .. FLASH } })
    live(env, 0.5)
    push_msgs(env, { { 28, "s|wp1210|1" } })
    live(env, 3)
    check(count_trig(env, SHOT) == 1 and #env.snd.fx == 0, "(12.19 off) the sound plays without the flash: " .. count_trig(env, SHOT) .. " " .. #env.snd.fx)
end

do -- a crash marker
    local env = world("join", { before_load = function(e) e.files["re7mp/lastcall.json"] = { stage = "snd", call = "build:wp1210", time = 1700000000, session = 1, clock = 1 } end })
    push_msgs(env, { { 28, "s|-|1" } })
    live(env, 3)
    local h = health(env).weapon_sound
    check(count_trig(env, SHOT) == 0 and h.crash_marker == true and h.status == "off after a crash", "(12.19 crash) after a crash inside it nothing is played and the marker is shown: " .. tostring(h.status))
    check(texts_have(env, "building or playing the other player's gun") or log_has(env, "building or playing the other player's gun"), "(12.19 crash) the journal says what the last session was doing")
end

do -- the panel
    local env = world("host")
    run_ui(env)
    check(env.seen_checks and env.seen_checks[BOX_SND] ~= nil and env.seen_checks[BOX_FX] ~= nil and env.seen_checks[BOX_PHYS] ~= nil, "(12.19 panel) the three boxes are on the panel")
end

-- =============================================================================================
-- 4. loose props
-- =============================================================================================
local function phys_world(role, specs, before_load)
    local env = new_environment()
    build_world(env)
    sound_fakes(env)
    local types = H.get_types()
    for _, tn in ipairs({ "app.Havok.RigidBodyDynamics", "app.Havok.RigidBodyDestruct", "app.ItemDropDestruct", "via.dynamics.RigidBodySet" }) do types[tn] = types[tn] or make_td(tn) end
    env.props, env.plog = {}, {}
    local list = {}
    for i, sp in ipairs(specs) do
        local p = { name = sp.name, writes = {} }
        local comps = {}
        local go = make_go(sp.name, vec(sp.x, sp.y or 0.1, sp.z), comps)
        p.go = go
        local c = Obj.new("app.Havok.RigidBodyDynamics", { get_GameObject = function() return go end,
            disable = function() env.plog[#env.plog + 1] = sp.name .. " disable" end, enable = function() env.plog[#env.plog + 1] = sp.name .. " enable" end })
        c.addr = 0x9000 + i
        local rbs = Obj.new("via.dynamics.RigidBodySet", {
            ["setPosition(System.Int32, via.vec3)"] = function(_, n, v) env.plog[#env.plog + 1] = string.format("%s rbs setPosition %d %.2f", sp.name, n, v.x) end,
            ["setRotation(System.Int32, via.Quaternion)"] = function() env.plog[#env.plog + 1] = sp.name .. " rbs setRotation" end,
            ["setLinearVelocity(System.Int32, via.vec3)"] = function() env.plog[#env.plog + 1] = sp.name .. " rbs setLinearVelocity" end,
            ["setAngularVelocity(System.Int32, via.vec3)"] = function() env.plog[#env.plog + 1] = sp.name .. " rbs setAngularVelocity" end,
            ["resetTransform()"] = function() env.plog[#env.plog + 1] = sp.name .. " rbs resetTransform" end })
        comps[1], comps[2] = c, rbs
        if sp.destruct then comps[3] = Obj.new("app.Havok.RigidBodyDestruct", {}) end
        if sp.sticky then go.xf.m.set_Position = function() env.plog[#env.plog + 1] = sp.name .. " set_Position (put back by the game)" end end
        p.c = c
        env.props[sp.name] = p
        list[#list + 1] = c
    end
    local orig = env.scene.m["findComponents(System.Type)"]
    env.scene.m["findComponents(System.Type)"] = function(self, t)
        if t == "app.Havok.RigidBodyDynamics" then return { get_elements = function() return list end } end
        return orig(self, t)
    end
    if before_load then before_load(env) end
    load_script(env)
    host_role_files(env, role, "tcp")
    env.camera_pos = vec(0, 1.6, 0)
    live(env, 4)
    return env
end
local function msgs29(env) return messages_of_kind(env, 29) end
local function move(env, name, x, y, z)
    local p = env.props[name]
    p.go.xf.m.set_Position(p.go.xf, vec(x, y, z))
end
local function plog_count(env, text) local n = 0 for _, s in ipairs(env.plog) do if s:find(text, 1, true) then n = n + 1 end end return n end

do -- the sender
    local env = phys_world("host", { { name = "chair_A", x = 1, z = 0 }, { name = "bucket_B", x = 8, z = 0 }, { name = "em4000_Head_RB", x = 1, z = 1 },
        { name = "crate_C", x = 1.5, z = 0.5, destruct = true }, { name = "wp1010_Handgun_Drop", x = 0.5, z = 1 } })
    local h = health(env).prop_sync
    check(h and h.props_known == 3 and h.counts.body_skipped == 1 and h.counts.destruct_skipped == 1, "(12.19 props) chair, bucket and the weapon are known; the body part and the breakable are left out: " .. tostring(h and h.props_known) .. " " .. tostring(h and h.counts.body_skipped) .. " " .. tostring(h and h.counts.destruct_skipped))
    check(#msgs29(env) == 0, "(12.19 props) nothing is told while nothing moves: " .. #msgs29(env))
    move(env, "chair_A", 1.6, 0.1, 0)
    live(env, 0.5)
    local m = msgs29(env)
    check(#m == 1 and m[1]:match("^chair_A@1%.0,0%.1,0%.0|1%.600|0%.100|0%.000|1%.0000|0%.0000|0%.0000|0%.0000|%d+$") ~= nil, "(12.19 props) a chair I push is told once, by name and first place: " .. #m .. " " .. tostring(m[1]))
    move(env, "bucket_B", 9, 0.1, 0)
    move(env, "wp1010_Handgun_Drop", 0.9, 0.1, 1)
    live(env, 1)
    check(#msgs29(env) == 1, "(12.19 props) a bucket nobody is standing at, and a weapon, are not told: " .. #msgs29(env))
    for i = 1, 4 do move(env, "chair_A", 1.6 + 0.4 * i, 0.1, 0) live(env, 0.3) end
    local n = #msgs29(env)
    check(n >= 3 and n <= 6, "(12.19 props) a chair that keeps being pushed is told at most 4 times a second: " .. n)
    local x = 3.2
    move(env, "chair_A", 20, 0.1, 0)
    live(env, 1)
    local after = #msgs29(env)
    check(after == n, "(12.19 props) a jump of more than 3 m is the game's doing, not a push: " .. (after - n) .. " more")
    check(not log_has(env, "script error"), "(12.19 props) no script error")
end

do -- the receiver: the move is made in the right order and checked
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0 } })
    push_msgs(env, { { 29, "chair_A@1.0,0.1,0.0|2.000|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1.8)
    local order = table.concat(env.plog, ",")
    local expect = { "chair_A disable", "chair_A rbs setPosition 0 2.00", "chair_A rbs setRotation", "chair_A rbs setLinearVelocity", "chair_A rbs setAngularVelocity", "chair_A rbs resetTransform", "chair_A enable" }
    local pos, ok = 0, true
    for _, e in ipairs(expect) do
        local at = order:find(e, pos + 1, true)
        if not at then ok = false break end
        pos = at
    end
    check(ok, "(12.19 props) the body is switched off, set (place, turn, both speeds, reset) and switched on: " .. order)
    local p = env.props.chair_A.go.xf.m.get_Position()
    check(math.abs(p.x - 2) < 0.01, "(12.19 props) the chair is at the other player's place: " .. tostring(p.x))
    local h = health(env).prop_sync
    check(h.counts.applied == 1 and h.counts.checks_moved == 1 and h.counts.checks_stuck == 0, "(12.19 props) the move was checked 0.5 s later and stayed: " .. tostring(h.counts.checks_moved))
    check(#msgs29(env) == 0, "(12.19 props) a chair the other player moved is never told back: " .. #msgs29(env))
    push_msgs(env, { { 29, "chair_Z@5.0,0.1,5.0|2.000|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0" }, { 29, "junk" }, { 29, "chair_A@1,2|x" } })
    live(env, 1)
    h = health(env).prop_sync
    check(h.counts.no_match == 1 and h.counts.bad_message == 2, "(12.19 props) a prop that is not here is counted; bad lines are refused: " .. h.counts.no_match .. " " .. h.counts.bad_message)
end

do -- the other game saw the chair somewhere else first: matched by name within 3 m, and the link is kept
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0 } })
    push_msgs(env, { { 29, "chair_A@2.5,0.1,1.0|2.500|0.100|1.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1.5)
    local h = health(env).prop_sync
    check(h.counts.matched_by_name == 1 and h.counts.applied == 1 and h.aliases == 1, "(12.19 props) the name matches the nearest chair within 3 m: " .. tostring(h.counts.matched_by_name))
    push_msgs(env, { { 29, "chair_A@2.5,0.1,1.0|3.000|0.100|1.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1.5)
    h = health(env).prop_sync
    check(h.counts.applied == 2 and h.counts.matched_by_name == 1, "(12.19 props) the next move of that name uses the kept link: " .. tostring(h.counts.applied))
    push_msgs(env, { { 29, "chair_A@40.0,0.1,40.0|3.000|0.100|1.000|1.0000|0.0000|0.0000|0.0000|0" } })
    -- (a chair of that name 40 m away is the same name, but the link already exists: this is a move of the linked chair)
    live(env, 1)
end

do -- a prop that is far from every chair of that name is not moved
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0 } })
    push_msgs(env, { { 29, "chair_A@30.0,0.1,30.0|31.000|0.100|30.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1.5)
    local h = health(env).prop_sync
    check(h.counts.applied == 0 and h.counts.no_match == 1, "(12.19 props) a chair of that name 40 m from the sender's is not mine: " .. tostring(h.counts.applied))
end

do -- the chair I am pushing is left alone
    local env = phys_world("host", { { name = "chair_A", x = 1, z = 0 } })
    move(env, "chair_A", 1.5, 0.1, 0)
    live(env, 0.5)
    push_msgs(env, { { 29, "chair_A@1.0,0.1,0.0|3.000|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1)
    local h = health(env).prop_sync
    check(h.counts.mine_skipped == 1 and h.counts.applied == 0 and plog_count(env, "disable") == 0, "(12.19 props) a move for the chair I am pushing is not applied: " .. tostring(h.counts.mine_skipped))
end

do -- a prop the game puts back: counted; after 6 in a row the writing stops by itself
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0, sticky = true } })
    for i = 1, 8 do
        push_msgs(env, { { 29, string.format("chair_A@1.0,0.1,0.0|%.3f|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0", 1.0 + i) } })
        live(env, 0.9)
    end
    local h = health(env).prop_sync
    check(h.counts.checks_stuck >= 6 and h.writing_stopped == true, "(12.19 props) moves that did not stay are counted and the writing stops: " .. tostring(h.counts.checks_stuck) .. " " .. tostring(h.writing_stopped))
    check(h.counts.applied <= 7, "(12.19 props) ...so the later messages write nothing: " .. tostring(h.counts.applied))
end

do -- the box off, and a crash marker
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0 } })
    run_ui(env)
    env.check_override[BOX_PHYS] = false
    run_ui(env)
    run_ui(env)
    push_msgs(env, { { 29, "chair_A@1.0,0.1,0.0|2.000|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env, 1.5)
    check(plog_count(env, "disable") == 0, "(12.19 props) with the box off nothing is moved")
    local s = env.files["re7mp/settings.json"]
    check(s and s.prop_sync == false, "(12.19 props) the choice is remembered")
    local env2 = phys_world("join", { { name = "chair_A", x = 1, z = 0 } }, function(e) e.files["re7mp/lastcall.json"] = { stage = "rbody", call = "chair_A@1.0,0.1,0.0", time = 1700000000, session = 1, clock = 1 } end)
    push_msgs(env2, { { 29, "chair_A@1.0,0.1,0.0|2.000|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0" } })
    live(env2, 1.5)
    local h = health(env2).prop_sync
    check(plog_count(env2, "disable") == 0 and h.crash_marker == true, "(12.19 props) after a crash inside it nothing is moved and the marker shows: " .. tostring(h.crash_marker))
end

do -- the crash markers are written at most every 2 s while moving props and playing
    local env = phys_world("join", { { name = "chair_A", x = 1, z = 0 } })
    local before = #(env.crumb_log or {})
    for i = 1, 6 do
        push_msgs(env, { { 29, string.format("chair_A@1.0,0.1,0.0|%.3f|0.100|0.000|1.0000|0.0000|0.0000|0.0000|0", 1.0 + i * 0.3) } })
        live(env, 0.4)
    end
    local rb = 0
    for i = before + 1, #(env.crumb_log or {}) do if env.crumb_log[i]:find("rbody:", 1, true) then rb = rb + 1 end end
    check(rb >= 1 and rb <= 2, "(12.19 props) six moves in 2.4 s write at most two crash markers (not six): " .. rb)
end

-- =============================================================================================
-- 5. the shot counter does not disturb the hit sync's own count
-- =============================================================================================
do
    local env = world("join")
    check(env.hooks["app.PlayerGun.shoot"] ~= nil, "(12.19 shots) the gun's shoot call is hooked as soon as the other player is here (the sound module needs it)")
    env.hooks["app.PlayerGun.shoot"]({ 0 })
    live(env, 0.3)
    env.hooks["app.PlayerGun.shootStart"]({ 0 })
    live(env, 0.3)
    local h = health(env).weapon_sound
    check(h.counts.shots_seen == 1, "(12.19 shots) shoot + shootStart of one bullet count once: " .. tostring(h.counts.shots_seen))
end
