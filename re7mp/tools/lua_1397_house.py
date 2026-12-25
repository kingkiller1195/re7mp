# Checks of 13.97 (guest house and main house: CFG.house and its rows in GS.RUN_ON) against machines built like the level files' own: py -3.12 tools/lua_1397_house.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
new = L.execute
new('''NOW = 100 os.clock = function() return NOW end SENT = {} NOTES = {} JOBS = {} HERE = true OBJ = {} TP = {} WHY = nil MOVE = false CH = 7 STEP = nil
  CFG = { DEFAULT_NAME = "they", npcwalk = { MSG = 41 }, marg = { jobs = JOBS }, solo = { c01_step = function() return STEP end }, story = { my_chapter = function() return CH end }, guard = { why = function() return WHY end, cutscene = function() return false end },
    jack = { mine = function() return MOVE end, s = {} }, tp = { why_not = function() return WHY end, go = function(_, w) TP[#TP + 1] = w end }, molded = { machine_with = function(go) return go.fsm end } }
  state = { role = "joiner", local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 1, y = 0, z = 1 } }
  tracer = { crumb = function() end } say = function() end peer_present = function() return HERE end net_send = function(k, t) SENT[#SENT + 1] = t end as_text = function(v) return v end
  sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_method = function() return { call = function(_, _, o, u, d) o.up, o.drawn = u, d end } end } end }
  scene_object = function() return { call = function(_, m, n) return OBJ[n] end } end player_object = function() return nil end
  function RUN(s) for i = 1, math.floor(s / 0.05 + 0.5) do NOW = NOW + 0.05 CFG.house.update(NOW) local q = {} for k, f in ipairs(JOBS) do q[k] = f end for k = #JOBS, 1, -1 do JOBS[k] = nil end for _, f in ipairs(q) do f() end end end
  -- steps: name > what follows by itself; been: the states it was put in or ran through
  function M(at, steps) local f = { at = at, steps = steps, been = {} }
    function f:call(m, n) if m:find("^hasState") then return f.steps[n] ~= nil elseif m:find("^setCurrent") then if f.steps[n] ~= nil then f.at = n f.been[#f.been + 1] = n end else return f.at end end
    function f:run() while f.steps[f.at] do f.at = f.steps[f.at] f.been[#f.been + 1] = f.at end return table.concat(f.been, ">") end return f end
  -- an object with a place in a tree
  function O(name, fsm, kids) local o = { name = name, fsm = fsm, up = true, drawn = true, kids = kids or {}, comp = {} } o.t = { o = o }
    for i, k in ipairs(o.kids) do k.t.par, k.t.nxt = o.t, o.kids[i + 1] and o.kids[i + 1].t end
    function o:call(m, a) if m == "get_Transform" then return o.t elseif m == "get_Name" then return name elseif m == "get_DrawSelf" then return o.drawn elseif m:find("^getComponent") then return o.comp[a] end end
    function o.t:call(m) if m == "get_Parent" then return self.par elseif m == "get_GameObject" then return o elseif m == "get_Child" then return o.kids[1] and o.kids[1].t elseif m == "get_Next" then return self.nxt end end return o end''')
new(cut("CFG.house = {", "\n-- (12.82, 10 Dec, the owner: \"the gimmick is forcing"))
H = "CFG.house"

# Pete's script: the second player is not near him
P = '{ ["new state D99F7503"] = false, ["キッチンでの移動"] = "アンドレだけ地下に消える", ["アンドレだけ地下に消える"] = "new state AFFDB1F3", ["new state AFFDB1F3"] = false, ["アンドレがいなくなった後のピート"] = "new state AFFDB1F3", ["キッチン出口からリビングまで"] = "new state AFFDB1F3", ["暖炉まで"] = "new state 480F37DF", ["new state 480F37DF"] = false }'
new(f'F = M("new state D99F7503", {P}) OBJ["300_KitchenAndLiving"] = O("300_KitchenAndLiving", F) RUN(0.3) {H}.pete_heard("K1") RUN(0.2)')
ok(L.eval('F.at') == "キッチンでの移動", "Pete: their first walk is done by my script too"); new("RUN(2)")
ok(L.eval('#F.been') == 1, "not a second time while it walks"); new(f'F:run() RUN(1.2) {H}.pete_heard("K4") RUN(0.2)')
ok(L.eval('F.at') == "アンドレがいなくなった後のピート", "behind by two: one step at a time, Andre's own step not again"); new("F:run() RUN(1.2)")
ok(L.eval('F.at') == "キッチン出口からリビングまで" and L.eval("#SENT") == 0, "then the next; nothing of it is told back")
new('F:run() RUN(0.2) F.at = "暖炉まで" RUN(0.2)'); ok(L.eval('SENT[1]') == "Em9200L|step|K5||", "my own next step is told")
ok(L.eval(f'{H}.pete_covers("CorridorWalk") and not {H}.pete_covers("LadderWalk")'), "its walk is not told a second time by itself; the ladder's still is")
new("CH = 5 RUN(0.2)"); ok(L.eval(f"{H}.PETE.k") == 0, "out of the tape: forgotten")

# brought along
new('STEP = 1200 RUN(0.5) STEP = 1300 state.local_pos = { x = 0, y = 6.6, z = 0 } state.render_pos = { x = 3, y = 6.6, z = 0 } RUN(4)'); ok(L.eval("#TP") == 0, "the attic: they are not up yet")
new('state.render_pos = { x = 3, y = 8.9, z = 0 } MOVE = true RUN(1)'); ok(L.eval("#TP") == 0, "I am on the ladder: left alone"); new("MOVE = false RUN(0.5)"); ok(L.eval("#TP") == 1, "still downstairs: put with them, once")
new('RUN(5) STEP = nil RUN(1) STEP = 1300 RUN(5)'); ok(L.eval("#TP") == 1, "a save loaded in the attic moves nobody")
new(f'state.local_pos = {{ x = 0, y = 1, z = 0 }} state.render_pos = {{ x = 20, y = 1, z = 0 }} {H}.hold("Em2000", "Chapter1Battle1_ThrowStairs_EM:x", 21, 0) RUN(0.5)'); ok(L.eval("#TP") == 2, "Mia throws them down the stairs, I am 20 m off: brought")
new(f'{H}.hold("Em2000", "Chapter1Battle1_ThrowStairs_EM:y", 21, 0) {H}.hold("Em2000", "Chapter1Battle1_Mount_EM:x", 21, 0) {H}.hold("Em3000", "Chapter1Battle1_Finish_EM:x", 21, 0) RUN(1)'); ok(L.eval("#TP") == 2, "the same hold again, another hold, another enemy: no")
new(f'{H}.hold("Em2000", "Chapter1Battle1_Finish_EM:x", 1, 0) RUN(1)'); ok(L.eval("#TP") == 2, "it is me she holds: nobody is moved here")

# the shutter
new('GS = { state = function(f) return f.at end, put = function(f, n) f:call("setCurrentState", n) return f.at == n end } CFG.gsync = GS SH = M("StartState_End", { StartState_End = false, GimmickOpen = false }) OBJ["sm9011_Shutter01D_Open"] = O("sm9011", SH) R = { fsm = M("InteractTest", {}) } '
    'L0 = { { from = "InteractTest", to = "SwitchOnCheck", at = NOW }, { from = "SwitchOnCheck", to = "OpenEndCheck", at = NOW + 1.7 } } function sh(s) for i = 1, s * 10 do CFG.house.shutter("k", R, L0, NOW) RUN(0.1) end return SH.at end')
ok(L.eval("sh(4)") == "StartState_End" and L.eval("R.fsm.at") == "InteractTest", "the shutter: none of the script's steps is set, my own press gets its time"); ok(L.eval("sh(2)") == "GimmickOpen", "3 s after theirs was open mine opens")
new('SH.at = "GimmickOpen" SH.been = {} L0 = { { from = "SwitchOnCheck", to = "OpenEndCheck", at = NOW } }'); ok(L.eval("sh(5)") == "GimmickOpen" and L.eval("#SH.been") == 0, "opened by my own press: left alone")
new('SH.at = "StartState_End" L0 = { { from = "SwitchOnCheck", to = "OpenEndCheck", at = NOW - 20 } }'); ok(L.eval("sh(5)") == "StartState_End" and L.eval("#L0") == 0, "20 s old: not in the middle of the fight")

# the cabinet
new(cut("function GS.child(go, name)", "\nfunction GS.state(fsm)"))
new('DR = O("InteractDrawer") do local old = DR.call DON, DDR = false, false function DR:call(n, v) if n == "get_UpdateSelf" then return DON elseif n == "set_UpdateSelf" then DON = v elseif n == "get_DrawSelf" then return DDR elseif n == "set_DrawSelf" then DDR = v else return old(self, n, v) end end end LOCK = M("Default", { Default = false, OpenInventory = false, End = false }) IR = O("ItemReaction") CAB = O("sm0250_ChainLocker01A_DrawerChainLock", nil, { DR, IR, O("Fsm_ChainLock", LOCK) }) C = { call = function() return IR end }')
ok("Default" in L.eval(f"{H}.cabinet(C)") and L.eval("LOCK.at") == "End" and L.eval("DON and DDR"), "the fuse cabinet: its lock is put at its end, and the drawer is really switched on (13.98: it was not)")
L.execute("DON = false"); ok("free" in L.eval(f"{H}.cabinet(C)") and L.eval("DON"), "its lock at the end already, the drawer still off: switched on")

# the attic's doors
new('DOOR = O("sm0001_WoodDoor01A_DynamicRigidBody") IN = O("sm9054_breakbleWooddoor01A") OUT = O("sm9054_breakbleWooddoor01A", nil, { IN }) OUT.up, OUT.drawn = false, false O("sm9054_BreakableDoor00A_Combined", nil, { OUT, DOOR }) '
    'BROKEN = nil RR = { name = "sm9054_breakbleWooddoor01A", c = { call = function(_, m) if m:find("^setBreak") then BROKEN = NOW else return IN end end } } T0 = NOW')
new(f"{H}.break_attic(RR, function() return BROKEN ~= nil end)"); ok(L.eval("DOOR.drawn == false and OUT.up == true and BROKEN == nil"), "Mia's door: the ordinary one goes, the breaking one comes")
new("RUN(0.5)"); ok(L.eval("BROKEN ~= nil and BROKEN - T0 >= 0.25"), "and breaks a moment later"); ok(L.eval(f'{H}.attic_part("sm9051_BreakableWall00A") and not {H}.attic_part("sm9056_BreakableWindow00A")'), "walls too; the window has its own way")

# the pictures
new('''SET = {} MC = { call = function(_, m, a, b, c) if m == "get_MaterialReady" then return READY elseif m == "get_MaterialNum" then return 1 elseif m == "getMaterialTextureNum" then return 3 elseif m == "getMaterialTextureName" then return ({ [0] = "Base", "RecordSys_rtt", "BloodFlow_rtt" })[b]
    elseif m == "setMaterialTexture" then SET[#SET + 1] = b .. c end end, get_address = function() return 1 end } CFG.body = { mc = MC, kids = {} } CFG.watch = { holder = function(_, p) return p:match("null_black") end, text = tostring } READY = false CFG.house.pictures(NOW)''')
ok(L.eval("#SET") == 0, "their clothes: not before the material is there"); new("READY = true CFG.house.pictures(NOW + 2) CFG.house.pictures(NOW + 4)"); ok(L.eval("#SET == 1 and SET[1]") == "1null_black", "the one shared picture is changed, once")

# ladders
new('has = function() return true end remote_flags_now = function() end CFG.POSE_SCENE = 1 CFG.guard.cutscene = function() return true end CFG.jack.active = function() return THEIRS ~= nil end ' + cut("CFG.scene_hide = {", "\n-- Why the other player is not being drawn"))
def hide(mine, theirs, step): new(f'MOVE = {"true" if mine else "false"} CFG.jack.s = {{ path = "{mine}" }} THEIRS = {repr(theirs) if theirs else "nil"} CFG.jack.remote = {{ path = THEIRS }} STEP = {step}'); return L.eval("CFG.scene_hide.check(NOW)")
lad = "Animation/Props/Ladder/motlist/Ladder.motlist"
ok(not hide(lad, lad, 1200) and not hide("", lad, "nil") and not hide(lad, lad, 100) and hide("Animation/Ingame/c03/a", "Animation/Ingame/c03/a", "nil"), "both on a ladder: seen; a real scene: hidden")
fall = "Animation/SetModel/sm0089/motlist/sm0089_PL.motlist" # (25 Dec, the owner: the fall from the breaking ladder is to be seen on the other player)
new("state.local_pos, state.render_pos = { x = 0, y = 0, z = 0 }, { x = 3, y = 0, z = 0 }")
ok(not hide(lad, fall, 100) and not hide(fall, fall, 100), "the ladder breaks under them: seen")
new("state.render_pos = { x = 0.3, y = 0, z = 0 }"); ok(hide(fall, fall, 100), "we both fall in one spot: hidden, no second Ethan in my own fall")

# the rows in GS.RUN_ON
new('CFG.guard.cutscene = function() return false end CFG.bday = { n = {} } GS = { n = {}, m = {}, their_from = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, note = function() end, state = function(f) return (f.at:gsub("[^%w_]", "")) end } CFG.gsync = GS setmetatable(GS.n, { __index = function() return 0 end })')
new(cut("GS.RUN_ON = {", "\n-- (13.54) the safe's door")); new(cut("function GS.ran_out(", "\n-- the player's parts under the TV chair")); new(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine")); new(cut("function GS.full(", "\n-- (13.51) WHICH UNNAMED"))
new('''function hear(name, fsm, from, to) local u = GS.run_on(name) if not GS.told_step(u, from, to) then return "not told" end local r, l = { fsm = fsm, name = name, since = NOW }, { { from = from, to = to, d = 1, at = NOW } }
  for i = 1, 5 do if #l > 0 then NOW = NOW + 1 GS.serve_run(name, r, l, NOW, u) end end return fsm:run() end''')
sit = '{ AreaCheck = false, State00 = false, EventStart = "ActiveOff", ActiveOff = "StateEnd", StateEnd = false }'
new("MOVE = false"); ok(L.eval(f'hear("400_Event_MiaSittingTalkInSafeRoom", M("AreaCheck", {sit}), "State00", "EventStart")') == "EventStart>ActiveOff>StateEnd", "Mia on the couch: the level's own script starts it here")
new("MOVE = true"); ok(L.eval(f'hear("400_Event_MiaSittingTalkInSafeRoom", M("AreaCheck", {sit}), "State00", "EventStart")') == "", "not into a move of my own Ethan"); new("MOVE = false")
ok(L.eval(f'hear("400_Event_MiaSittingTalkInSafeRoom", M("StateEnd", {sit}), "State00", "EventStart")') == "", "seen already: not again")
nxt = '{ CheckState = false, ["new state F8EBF7C3"] = false, ["new state D9DAD1B5"] = "State00", State00 = "AdvancedEnd", AdvancedEnd = false }'
ok(L.eval(f'hear("400_WalkIntoNextRoom", M("new state F8EBF7C3", {nxt}), "newstateF8EBF7C3", "newstateD9DAD1B5")') == "new state D9DAD1B5>State00>AdvancedEnd", "the doll: the wait, the noise and the flag here too")
mia = '{ ["new state 6E9CB5A5"] = false, ["new state 64EF69DF"] = "new state 5826AA6", ["new state 5826AA6"] = "CheckState", CheckState = "StateEnd", StateEnd = false }'
ok(L.eval(f'hear("MiaShadow_TriggerInAction_MiaON_FsmStateSet", M("new state 6E9CB5A5", {mia}), "newstate6E9CB5A5", "newstate64EF69DF")').endswith("CheckState>StateEnd"), "Mia crosses outside in both games")
# the garage car: whoever stands outside is not made the driver
new(cut("GS.OWN_STEPS = {", "\n-- (12.154, the owner: \"the joiners gate"))
ok(L.eval('GS.own_step("900_Fsm_GarageBattle", "EnableInteractInCar") and GS.own_step("900_Fsm_GarageBattle", "WaitPlayerInCar") and not GS.own_step("900_Fsm_GarageBattle", "EnemyGetInto")'), "the driver's steps stay in the driver's game, Jack's ride goes over")
new('CAR = M("WaitPlayerGetInto", { WaitPlayerGetInto = false, PlayerGetInto = false }) PRESSED = 0 OFF = 0 KID = { call = function(_, m, v) if m == "successInteract" then PRESSED = PRESSED + 1 elseif v == false then OFF = OFF + 1 end end } '
    'CFG.anchor = { on = true, ready = function() return true end } S = { car = { fsm = CAR, kids = { GetInto = KID, Out = KID } }, rs = { tries = 0 }, n = { ride_fired = 0 }, point_scene = function() return 1 end, crumb = function() end, clean = function() end, note = function() end, send = function() end } '
    + cut("function S.fire_get_in_stand_in(now)", "\n-- (12.128, 13 Dec"))
ok(L.eval('S.fire_get_in_stand_in(1) and CAR.at == "PlayerGetInto" and PRESSED == 0 and OFF == 2'), "the stand-in gets in by the car's own step: no press of mine is counted")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
