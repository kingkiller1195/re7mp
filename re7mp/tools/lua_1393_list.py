# Checks of 13.93 (Zoe and the two parts, the winding key, ship flashbacks, power cable, reload speed) against machines built like the level files' own: py -3.12 tools/lua_1393_list.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
new = L.execute
new('''NOW = 100 os.clock = function() return NOW end CFG = { molded = { machine_with = function() return ANDRE end }, guard = { why = function() return nil end }, tp = { go = function() end } } NOTES = {} tracer = { crumb = function() end } sdk = { typeof = function(t) return t end }
  state = { role = "host", local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 1, y = 0, z = 1 } } function as_text(v) return v end
  -- steps: name > what follows by itself; the first is where it starts. DONE: the states it has been in.
  function M(at, steps) local f = { at = at, steps = steps, been = {} }
    function f:call(m, n) if m:find("^hasState") then return f.steps[n] ~= nil elseif m:find("^setCurrent") then if f.steps[n] ~= nil then f.at = n f.been[#f.been + 1] = n end else return f.at end end
    function f:run() while f.steps[f.at] do f.at = f.steps[f.at] f.been[#f.been + 1] = f.at end return table.concat(f.been, ">") end return f end
  function scene_object() return { call = function(_, m, name) return name == "Em6260" and { call = function() return ANDRE end } or nil end } end
  GS = { n = {}, m = {}, their_from = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, GRACE_S = 0.6, REST_S = 10, WAIT_S = 3, PACE_SLACK_S = 0.2, END_GRACE_S = 1.5, TRIG_NEAR_M = 8, LATER_S = 120, END_KEEP_S = 900, ADE_WAIT_S = 0.9, ADE_WAIT_JOINER_S = 0.5,
    note = function(t) NOTES[#NOTES + 1] = t end, tv_tick = function() end } CFG.gsync = GS
  setmetatable(GS.n, { __index = function() return 0 end })''')
new(cut("function GS.jack_follow(", "\n-- (12.147, the owner: \"when the second")); new(cut("GS.END_ONLY = {}", "\nfunction GS.jack_follow("))
new(cut("GS.VIA = {", "\n-- (13.50, 23 Dec, the owner: \"andres body")); new(cut("GS.VIA_STATE = {", "\nGS.ALWAYS")); new(cut("GS.RUN_ON = {", "\n-- (13.54) the safe's door"))
new(cut("function GS.ran_out(", "\n-- the player's parts under the TV chair")); new(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine")); new(cut("function GS.scene_door(name)", "\n")); new(cut("function GS.via_state(", "\nfunction GS.up_to_ok("))
new(cut("function GS.full(", "\n-- (13.51) WHICH UNNAMED")); new(cut("GS.UNNAMED_OK = {", "\nfunction GS.child(")); new(cut("function GS.state(fsm)", "\nlocal function release(r)")); new(cut("function GS.serve(key, list, now)", "\nfunction GS.apply(now)"))
new('''CORPSE = false function GS.corpse() return CORPSE end
  function told(name, from, to) local u = GS.run_on(name) return u ~= nil and GS.told_step(u, from, to) end
  function hear(name, fsm, from, to, stayed) GS.m[name] = { fsm = fsm, name = name, since = NOW - stayed } local l = { { from = from, to = to, d = stayed * 10, at = NOW } } NOW = NOW + 3 GS.serve(name, l, NOW) NOW = NOW + 0.5 if #l > 0 then GS.serve(name, l, NOW) end return fsm:run() end''')

new("CFG.bday = { key_theirs = function() KEY = (KEY or 0) + 1 end, n = {}, note = function() end }")
key = "sm1810_CoilSpring_DetailSearchItem"
coil = '{ Init = false, Rot = false, ["new state 92380FD4"] = "getCoilSpring", getCoilSpring = false }'
ok(L.eval(f'told("{key}", "Init", "Rot")') and L.eval(f'told("{key}", "newstate92380FD4", "getCoilSpring")') and not L.eval(f'told("{key}", "Rot", "newstate92380FD4")'), "the winding key: its turning and its end are told, the pickup step is not")
new(f'F = M("Init", {coil})')
ok(L.eval(f'hear("{key}", F, "Init", "Rot", 1)') == "Rot" and L.eval("CFG.bday.rot ~= nil and KEY == nil"), "it turns here too, nothing is taken yet")
new(f'R = GS.m["{key}"]')
ok(L.eval(f'(function() local l = {{ {{ from = "newstate92380FD4", to = "getCoilSpring", d = 1, at = NOW }} }} GS.serve("{key}", l, NOW) return F.at .. KEY end)()') == "getCoilSpring1", "then they have it: the same script goes to its end here")
ok(L.eval(f'hear("{key}", M("Init", {coil}), "newstate92380FD4", "getCoilSpring", 1)') == "getCoilSpring", "its turning was missed: the end alone, as before")
new(cut("CFG.bday.ROT_HOLD_FRAMES", "function CFG.bday.key_tick(") + """sdk = { typeof = function(t) return t end } HERE = true peer_present = function() return HERE end
  LAYER = { f = 0, e = 90, sp = 1 } function LAYER:call(m, v) if m == "get_Frame" then return self.f elseif m == "get_EndFrame" then return self.e else self.sp = v end end
  function rot(f, st, dt) LAYER.f = f CFG.bday.rot.r.fsm.at = st CFG.bday.rot_tick(CFG.bday.rot.at + dt) return LAYER.sp end
  CFG.bday.rot = { at = 0, r = { fsm = M("Rot", {}), go = { call = function() return { call = function() return LAYER end } end } } }""")
ok(L.eval('rot(20, "Rot", 0.4)') == 1 and L.eval('rot(85, "Rot", 1.4)') == 0, "the key's motion stops just before its end, not sooner")
new("HERE = false"); ok(L.eval('rot(85, "Rot", 3)') == 1 and L.eval("CFG.bday.rot == nil"), "they left: it goes on, the key is mine to take")
z = '{ HitCheck = false, ItemSelect = false, ZoeMessage = "Wait", Wait = "ControlFree", ControlFree = "Success", Success = "ItemReduce", ItemReduce = "SuccessEnd", SuccessEnd = false }'
new('state.render_pos = { x = 1, y = 0, z = 1 }')
ok(L.eval(f'hear("200_ZoeRescuedEvent2ndTime", M("HitCheck", {z}), "ItemSelect", "ZoeMessage", 1)') == "ZoeMessage>Wait>ControlFree>Success>ItemReduce>SuccessEnd", "Zoe: they give her the parts, the scene runs here too")
ok(L.eval(f'hear("200_ZoeRescuedEvent2ndTime", M("SuccessEnd", {z}), "ItemSelect", "ZoeMessage", 1)') == "", "mine is through already: not twice")
ok(not L.eval('told("200_ZoeRescuedEvent2ndTime", "ItemSelect", "Activate")'), "somebody without the parts looks at her: nothing is told")
new('state.render_pos = { x = 30, y = 0, z = 0 }'); ok(L.eval(f'hear("200_ZoeRescuedEvent2ndTime", M("HitCheck", {z}), "ItemSelect", "ZoeMessage", 1)') == "", "too far away: I am brought there first")
cab = '{ Code_Interact_ON = false, GetCode = "EndState", EndState = false }'
ok(L.eval(f'hear("sm2381_MedicalEquipmentShelf01A_GetCode", M("Code_Interact_ON", {cab}), "Code_Interact_ON", "GetCode", 1)') == "GetCode>EndState", "the power cable is gone from the cabinet here too")
new('CFG.biorand = { own = function() return true end }'); ok(L.eval(f'hear("sm2381_MedicalEquipmentShelf01A_GetCode", M("Code_Interact_ON", {cab}), "Code_Interact_ON", "GetCode", 1)') == "", "BioRand gives each their own: mine stays"); new("CFG.biorand = nil")
for name, at, to in (("100_FlashBack01_StartEffect", "StartState", "FlashBackStart"), ("200_FlashBack02_StartEffect", "Start", "StartSet"), ("200_FlashBack3OldChange", "new state 958023C1", "AdvancedEnd")):
    st = at.replace(" ", "")
    ok(L.eval(f'told("{name}", "{st}", "{to}")') and L.eval(f'hear("{name}", M("{at}", {{ ["{at}"] = false, {to} = false }}), "{st}", "{to}", 1)') == to, f"the ship: {name} begins here with theirs")
new('CFG.mbank = {} RATE = 1.4 player_object = function() return { call = function() return { get_field = function() return RATE end } end } end ' + cut("function CFG.mbank.reload_code(", "\n\n"))
ok(L.eval('CFG.mbank.reload_code("wp1210_Reload_Start")') == 28 and L.eval('CFG.mbank.reload_code("wp1210_Fire")') == 0, "three stabilisers: 1.40 goes out with a reload, nothing with a shot")
new("RATE = 1.0"); ok(L.eval('CFG.mbank.reload_code("wp1210_Reload_Start")') == 0, "no stabiliser: as before")
new('A = { phase = "ready", n = {}, xf = { call = function(_, m) if m == "get_Position" then return SP end return { x = 0, z = 1 } end }, mirror_active = function() return MIR end } SP = { x = 0.2, y = 0, z = 0 } MIR = true '
    + cut("A.NEAR_BODY_M,", "\n-- (13.59) every frame while a move") + ' function go(n) local x, z, w for i = 1, n do T = (T or 0) + 0.05 x, z, w = A.body_place(T, 0, 0, 0, 0.4) end return x, w end')
ok(L.eval("(function() local x, w = go(8) return math.abs(x - 0.2) < 1e-6 and math.abs(w) < 1e-6 end)()"), "the shelf: the body stands where the stand-in stands, facing the same way")
new("MIR = false"); ok(L.eval("(function() local x = go(2) return x > 0 and x < 0.2 and go(6) == nil end)()"), "over: back to the player's own place, eased")
new("MIR = true SP = { x = 3, y = 0, z = 0 }"); ok(L.eval("go(8) == nil"), "a stand-in that is somewhere else moves nobody")
i = src.index("CFG.tapejoin = { on = true"); j = src.index("function CFG.tapejoin.install_hold()"); a = src.index("function CFG.tapejoin.release_hold("); b = src.index("-- the deck's prompt while a tape is denied"); c = src.index("function CFG.tapejoin.quiet()"); d = src.index("-- on screen (top left, under the recorder's line): the question", c)
new("reframework = { is_drawing_ui = function() return false end, is_key_down = function() return false end } SENT = {} say, chat_add = function() end, function() end pstat = {} net_on = function() end net_send = function(_, t) SENT[#SENT + 1] = t end HERE = true LOADS = 0 "
    "sdk = { get_managed_singleton = function() return { call = function(_, m) LOADS = LOADS + 1 end } end } CFG.DEFAULT_NAME = 'they' CFG.story = { my_chapter = function() return 5 end } "
    "CFG.chap = { name = tostring, blockers = function(_, manual) return not manual and 'a cutscene' or nil end, go = function(ch) WENT = ch return true end }\n" + src[i:j] + src[a:b] + src[c:d] + "T = CFG.tapejoin T.hold_stat = { released = 0, denied = 0 }")
new('T.on_message("offer|FoundFootage040|11", 0) T.answer(true, 1) T.update(3)'); ok(L.eval("WENT == nil"), "the tape: I said yes during a cutscene, a moment is waited")
new("T.update(7)"); ok(L.eval('WENT == 11 and SENT[#SENT] == "reply|FoundFootage040|joined"'), "then my game loads it all the same, and tells them")
held = 'T.mine = { item = "FoundFootage040", chapter = 11, at = 20 } T.hold = { item = "FoundFootage040", chapter = 11, key = "k", at = 20 } LOADS = 0 '
new(held + 'T.on_message("reply|FoundFootage040|yes", 22) T.update(23)'); ok(L.eval("LOADS == 0"), "my tape waits for their game after the yes")
new('T.on_message("reply|FoundFootage040|joined", 25)'); ok(L.eval("LOADS == 1 and T.hold == nil"), "both load together")
new(held + 'T.on_message("reply|FoundFootage040|yes", 22) T.update(31)'); ok(L.eval("LOADS == 1"), "their game says nothing more: mine loads after 8 s")
new(held + 'T.on_message("reply|FoundFootage040|no", 22)'); ok(L.eval("LOADS == 0 and T.hold == nil"), "a no: not loaded")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
