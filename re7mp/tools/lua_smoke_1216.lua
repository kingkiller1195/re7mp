-- Checks of build 12.16 (release 0.12, alpha 3) for lua/re7mp.lua, run by tools/lua_smoke.lua (run_1216_file).
--   RE7MP_ONLY_1216=1 luarun tools/lua_smoke.lua lua/re7mp.lua      runs only this file (seconds)
-- What the build changed in the SCRIPT (all of it AS THE FAKE GAME ANSWERS; nothing here has been seen in the real game):
--   1. A box under Invincible in Developer tools > Testing tools: three lines at the bottom of the screen say who the host is and who runs the enemies.
--   2. The texts that name the exe's boxes say "Label co-op saves" and "Sync story events"; a save entry of the new kind "with" is tagged "[CO-OP: with <name>]".
-- (The exe's own change, the labelling instead of sending, is checked by tests/core_tests.cpp.)
local H = ...
local check = H.check
local new_environment, build_world, load_script = H.new_environment, H.build_world, H.load_script
local run_frames, run_ui, ui_has, texts_have = H.run_frames, H.run_ui, H.ui_has, H.texts_have
local host_role_files, bump_remote = H.host_role_files, H.bump_remote

local BOX = "Show who is the host and who runs the enemies (bottom of the screen)"
local INVINCIBLE = "Invincible (testing with enemies; off at every start): any hit is undone at once"

local function live(env, secs) for _ = 1, math.floor(secs / 0.05 + 0.5) do run_frames(env, 0.05) if env.files["re7mp_in.json"] then bump_remote(env) end end end
local function world(role, files)
    local env = new_environment()
    build_world(env)
    for k, v in pairs(files or {}) do env.files[k] = v end
    if role then host_role_files(env, role) end
    load_script(env)
    live(env, 1.5)
    run_ui(env)
    return env
end

-- 1. THE BOX: in Testing tools, directly under Invincible, off at the start
do
    local env = world("host")
    local order, path, where = {}, {}, {}
    local im = env.G.imgui
    local node, pop, cb = im.tree_node, im.tree_pop, im.checkbox
    im.tree_node = function(label) local r = node(label) path[#path + 1] = tostring(label) return r end
    im.tree_pop = function() path[#path] = nil return pop() end
    im.checkbox = function(label, v) order[#order + 1] = label where[label] = table.concat(path, " > ") return cb(label, v) end
    run_ui(env)
    local at_inv, at_box
    for i, l in ipairs(order) do if l == INVINCIBLE then at_inv = i elseif l == BOX then at_box = i end end
    check(at_box ~= nil and where[BOX] and where[BOX]:find("Developer tools", 1, true) and where[BOX]:find("Testing tools", 1, true), "(12.16) the host/enemy display box is in Developer tools > Testing tools: " .. tostring(where[BOX]))
    check(at_inv and at_box and at_box == at_inv + 1, "(12.16) ...directly underneath the Invincible box: invincible at " .. tostring(at_inv) .. ", box at " .. tostring(at_box))
    check(env.seen_checks[BOX] == false, "(12.16) it starts off")
    for _ = 1, 20 do run_frames(env, 0.05) end
    check(not texts_have(env, "HOST:"), "(12.16) off: nothing is drawn")
end

-- 2. THE LINES: the host's view, the joiner's view, and what happens with nobody connected
do
    local env = world("host")
    env.check_override[BOX] = true
    run_ui(env)
    env.texts = {}
    live(env, 2)
    check(texts_have(env, "HOST: this PC (you host)   joiner: Bob"), "(12.16) the host's first line says it hosts and names the joiner: " .. table.concat(env.texts, " / "))
    check(texts_have(env, "Enemy AI:"), "(12.16) the second line is about the enemy AI")
    run_ui(env) -- (the panel is drawn again now that the lines have been built)
    check(ui_has(env, "HOST: this PC (you host)"), "(12.16) the panel shows the same text under the box")
    local rects = #(env.rect_list or {})
    check(rects > 0, "(12.16) a dark strip is drawn behind the text")
    env.ui_press["Clear the debug log"] = true
    run_ui(env)
    live(env, 3)
    local t = env.files["re7mp/debug.json"] and env.files["re7mp/debug.json"].health and env.files["re7mp/debug.json"].health.testing
    check(t and t.hostline_display and t.hostline_display.on == true and #t.hostline_display.lines >= 2, "(12.16) the debug file says the display is on and keeps its lines")
    check(env.files["re7mp/settings.json"] and env.files["re7mp/settings.json"].hostline_on == true, "(12.16) the box is remembered (settings.json hostline_on)")

    local again = world("host", { ["re7mp/settings.json"] = env.files["re7mp/settings.json"] })
    again.texts = {}
    live(again, 2)
    check(texts_have(again, "HOST: this PC (you host)"), "(12.16) a new start with it remembered draws it at once")
end
do
    local env = world("join", { ["re7mp/settings.json"] = { hostline_on = true } })
    env.texts = {}
    live(env, 2)
    check(texts_have(env, "HOST: Bob (the other PC)   this PC is the joiner"), "(12.16) the joiner's first line names the host: " .. table.concat(env.texts, " / "))
    check(texts_have(env, "Bob runs the rest"), "(12.16) the joiner's second line says the host runs the rest (nothing handed over)")
end
do
    local env = world(nil, { ["re7mp/settings.json"] = { hostline_on = true } })
    env.texts = {}
    live(env, 2)
    check(texts_have(env, "HOST: nobody"), "(12.16) with no partnership the first line says nobody hosts: " .. table.concat(env.texts, " / "))
    check(texts_have(env, "each PC runs its own"), "(12.16) ...and that each PC runs its own enemies")
end

-- 3. THE NUMBERS: how many enemies each PC runs, and whom the nearest ones are going for (a fake ordinary enemy built on the world's Jack, as in the 10.18 checks)
do
    local Obj, make_scene, vec = H.Obj, H.make_scene, H.vec
    local function comp_of(go, typename)
        for _, c in ipairs(go.m.get_Components().get_elements()) do if c._type == typename then return c end end
        return nil
    end
    local rec = { x = 20, z = 0 }
    local env = new_environment()
    build_world(env)
    local go = env.jack
    env.scene = make_scene({ env.player, go })
    local think = comp_of(go, "app.Em2000.Em2000Think") or comp_of(go, "app.Em2000Think")
    local dc = comp_of(go, "app.Em2000.Em2000DamageController")
    go.m.get_Name = function() return "Em4100" end
    dc.m.get_maxHealth = function() return 1000 end
    think.m.get_Target = function() return rec.target end
    go.xf:call("set_Position", vec(rec.x, 0, rec.z))
    env.files["re7mp/settings.json"] = { hostline_on = true }
    load_script(env)
    host_role_files(env, "host", "tcp")
    env.camera_pos = vec(0, 1.6, 0)
    env.files["re7mp_in.json"].x, env.files["re7mp_in.json"].z = 18, 0
    env.texts = {}
    live(env, 3)
    check(texts_have(env, "this PC runs 1, Bob runs 0"), "(12.16) the host's second line counts the enemy it runs: " .. table.concat(env.texts, " / "))
    check(texts_have(env, "Nearest enemies are going for: this PC 0, Bob 0, nobody 1"), "(12.16) the third line: an enemy with no target counts as nobody")
    rec.target = env.player
    env.texts = {}
    live(env, 3)
    check(texts_have(env, "Nearest enemies are going for: this PC 1, Bob 0, nobody 0"), "(12.16) ...and one that is going for my player counts for this PC")
end

-- 4. THE EXE'S BOX NAMES in the script's own text
do
    local env = world("host")
    local found_old = {}
    for _, t in ipairs(env.ui_texts) do
        if t:find("Share saves", 1, true) or t:find("story cutscenes", 1, true) then found_old[#found_old + 1] = t:sub(1, 80) end
    end
    check(#found_old == 0, "(12.16) no panel text still calls the exe's boxes 'Share saves' or 'Sync story cutscenes': " .. table.concat(found_old, " | "))
end
