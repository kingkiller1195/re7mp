# Checks of 13.97's ship and mine part (the visions' scripts, the backpack, the second filter, the lift, the shorter wait, crates) against small stand-ins: py -3.12 tools/lua_1397_ship.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
new = L.execute
new('''NOW = 100 os.clock = function() return NOW end WHY = nil CFG = { guard = { why = function() return WHY end }, tp = { go = function() MOVED = true end } } tracer = { crumb = function() end } sdk = { typeof = function(t) return t end }
  state = { role = "host", local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 30, y = 0, z = 1 } } function as_text(v) return v end
  function M(at, steps) local f = { at = at, steps = steps, been = {} }
    function f:call(m, n) if m:find("^hasState") then return f.steps[n] ~= nil elseif m:find("^setCurrent") then if f.steps[n] ~= nil then f.at = n f.been[#f.been + 1] = n end else return f.at end end
    function f:run() while f.steps[f.at] do f.at = f.steps[f.at] f.been[#f.been + 1] = f.at end return table.concat(f.been, ">") end return f end
  GS = { n = {}, m = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, note = function(t) LAST = t end, tv_tick = function() end } CFG.gsync = GS''')
new(cut("GS.RUN_ON = {", "\n-- (13.54) the safe's door")); new(cut("function GS.ran_out(", "\n-- the player's parts under the TV chair")); new(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine"))
new(cut("function GS.full(", "\n-- (13.51) WHICH UNNAMED")); new(cut("function GS.state(fsm)", "\nlocal function release(r)"))
new('''function told(name, from, to) local u = GS.run_on(name) return u ~= nil and GS.told_step(u, from, to) end
  function hear(name, fsm, from, to, wait) local r = GS.m[name] if not r or r.fsm ~= fsm then r = { fsm = fsm, name = name, since = NOW - 5, st = GS.state(fsm) } GS.m[name] = r end r.st = GS.state(fsm)
    local l = { { from = from, to = to, d = 10, at = NOW } } for i = 1, 4 do NOW = NOW + (wait or 0.1) if #l > 0 then GS.serve_run(name, r, l, NOW, GS.run_on(name)) end end return fsm:run() end''')

fb1 = '{ Trigger = false, ["new state D1E6362D"] = "FlashBackStart", FlashBackStart = "GUI_State", GUI_State = "FlashBack", FlashBack = "new state CC530D30", ["new state CC530D30"] = false, ["new state A91670A4"] = "new state FC9A521F", ["new state FC9A521F"] = "GUIEndState", GUIEndState = "StateEnd", StateEnd = false }'
n = "10_FB_StartEffect_UgSafeRoom"
ok(L.eval(f'told("{n}", "Trigger", "FlashBackStart")') and L.eval(f'told("{n}", "newstateCC530D30", "newstateA91670A4")') and not L.eval(f'told("{n}", "FlashBack", "newstateCC530D30")'), "the first vision: its beginning and its end are told, nothing between")
new(f'F1 = M("Trigger", {fb1})')
ok(L.eval(f'hear("{n}", F1, "Trigger", "FlashBackStart")').endswith("new state CC530D30") and L.eval("MOVED == nil"), "theirs begins: mine runs the same script to its own wait, nobody is moved")
ok(L.eval(f'(function() F1.been = {{}} return hear("{n}", F1, "newstateCC530D30", "newstateA91670A4") end)()').endswith("new state FC9A521F>GUIEndState>StateEnd"), "theirs is over: mine does its own end (the door, the filter)")
fb3 = '{ Trigger = false, FlashBackStart = "GUI_State", GUI_State = "FlashBack", FlashBack = "Light", Light = "new state 22CD1390", ["new state 22CD1390"] = false, ["new state CAEE52E4"] = "EventEnd", EventEnd = false }'
n = "30_FB_StartEffect_3ndBattle"
for at in ("Trigger", "new state 22CD1390"):
    ok(L.eval(f'hear("{n}", M("{at}", {fb3}), "newstate22CD1390", "newstateCAEE52E4")') == "new state CAEE52E4>EventEnd", f"the third vision: they are at Eveline, mine asks for the scene too (from {at})")
ok(L.eval(f'hear("{n}", M("EventEnd", {fb3}), "newstate22CD1390", "EventEnd")') == "", "mine is there already: not twice")
ok(L.eval('told("40_P0_MiaBorn", "Trigger", "MiaBorn")') and L.eval('hear("40_P0_MiaBorn", M("Trigger", { Trigger = false, MiaBorn = false }), "Trigger", "MiaBorn")') == "MiaBorn", "Mia with the chainsaw comes in both games")
ok(L.eval('hear("40_P2_MiaBattle", M("new state B807F1F", { ["new state B807F1F"] = false, Think = false }), "newstateB807F1F", "Think")') == "Think", "her attack too")
p1 = '{ ["new state 86F319BA"] = false, EvelynBorn = "new state 3240C4F9", ["new state 3240C4F9"] = false, ["new state 27F1DC61"] = "MiaBorn", MiaBorn = false }'
new(f'P1 = M("new state 86F319BA", {p1})'); n = "40_P1_EvelynBorn_NextScenario"
ok(L.eval(f'hear("{n}", P1, "newstate86F319BA", "EvelynBorn")') == "EvelynBorn>new state 3240C4F9", "the living room: Eveline first")
ok(L.eval(f'(function() P1.been = {{}} return hear("{n}", P1, "newstate3240C4F9", "newstate27F1DC61") end)()') == "new state 27F1DC61>MiaBorn", "then the scene and Mia, by the script itself")
ok(L.eval('hear("200_Eveline_Stairs_LeftRun", M("Check_EventLine_A", { Check_EventLine_A = false, Activate_Eveline = "Check_EventLine_B", Check_EventLine_B = false }), "Check_EventLine_A", "Activate_Eveline")') == "Activate_Eveline>Check_EventLine_B", "the ship: Eveline at the stairs in both")
new('WHY = "loading"'); ok(L.eval('hear("40_MiaVoice1_Mes", M("TriggerCheck", { TriggerCheck = false, Wait = false }), "TriggerCheck", "Wait")') == "", "not while a game loads"); new("WHY = nil")
bag = '{ InteractTest = false, ["new state 614E8F2E"] = "StateCheck", StateCheck = false }'; n = "sm1857_InventoryExpansionItem_Get"
ok(L.eval(f'told("{n}", "InteractTest", "newstate614E8F2E")') and L.eval(f'told("{n}", "InteractTest", "StateCheck")') and L.eval(f'hear("{n}", M("InteractTest", {bag}), "InteractTest", "StateCheck")') == "new state 614E8F2E>StateCheck", "the backpack: my bag grows, my backpack goes")
ok(L.eval(f'hear("{n}", M("StateCheck", {bag}), "InteractTest", "StateCheck")') == "", "I had mine already: nothing more")

# the second filter keeps its last picture (state 4), the first is a loop
new('''CFG.flash = { on = true, BEAT_S = 2, MOVED_S = 10, START_S = 3, HOLD_S = 90, LOOPS = { ["1"] = "a", ["2"] = "b" }, n = { own_left_on = 0 } } local F = CFG.flash PLAY = 1
  function F.tell(o) o.told_at = NOW end function F.part() return { get_field = function() return { call = function() return PLAY end } end } end function F.steps() return STEPS end function F.note() end
  function F.own_end(w) OVER = w F.own = nil end function F.normal(_, w) NORMAL = w end STEPS = { c04_3_Main = 20 } ''')
new("do local F = CFG.flash\n" + cut("function F.running(o)", "\nfunction F.look_theirs(now)") + "end")
new('''function look(code, key, play, n) OVER, NORMAL = nil, nil PLAY = 1 CFG.flash.own = { code = code, key = key, at = NOW, steps = { c04_3_Main = 20 }, n = 1 } CFG.flash.look_own(NOW) PLAY = play
  for i = 1, n do NOW = NOW + 0.25 if CFG.flash.own then CFG.flash.look_own(NOW) end end return OVER end''')
ok(L.eval('look("2", "10_FB_StartEffect_UgSafeRoom", 4, 20)') is None, "the mine's filter has run through: the vision still goes on")
ok(L.eval('look("2", "10_FB_StartEffect_UgSafeRoom", 2, 5)') is not None and L.eval('look("1", "100_FlashBack01_StartEffect", 4, 5)') is not None, "stopped by its script, or the ship's loop ended: over")
new('STEPS = { c04_3_Main = 30 } GS.m = { a = { name = "20_FB_StartEffect_2ndBattleA", st = "StateEnd" } } scene_object = function() return { call = function() return nil end } end')
ok(L.eval('look("2", "20_FB_StartEffect_2ndBattleA", 4, 80)') is None and L.eval("NORMAL == nil"), "the second vision goes on after its first script and step 30")
new('GS.m.a.st = "newstateCC530D30"'); ok(L.eval('look("2", "20_FB_StartEffect_2ndBattleA", 4, 80)') is not None and L.eval("NORMAL ~= nil"), "cut off by the other player's step: put back after 10 s")

# the lift
new('''X = { FORCE_NEAR_M = 3, n = {}, event = function(t) LAST = t end, BRING_NAMES = { "shipelevatorcontrolpanel", "guillotinedoor" } } Y = 0 player_object = function() return {} end give = { player_pose = function() return 0, Y, 0 end } CFG.marg = { jobs = {} }''')
new(cut("X.LIFT_LOW_M, X.LIFT_HIGH_M", "\nfunction X.door_name(all)")); new(cut("X.LIFT_NAMES = {", "\n-- (13.45) NOT WHILE")); new(cut("function X.bring_name(all)", "\nfunction X.force_name"))
k = "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push_B2F@75.2,26.7,20.4"
at = "{ x = 76.6, y = 31, z = 18.6 }"
new("Y = 29.4"); ok(L.eval(f'X.not_there("{k}", {at})'), "2.3 m beside the panel and 2.7 m above it (the 23 Dec file): brought")
new("Y = 25.1"); ok(not L.eval(f'X.not_there("{k}", {at})') and L.eval(f'X.not_there("{k}", {{ x = 82, y = 26, z = 18 }})'), "in the cage: not moved; 7 m away: brought")
new("Y = 60"); ok(not L.eval('X.not_there("sm1719_GuillotineDoorButton@75.2,26.7,20.4", { x = 76.6, y = 31, z = 18.6 })'), "other buttons: as before, by the map only")
new('''CFG.story = { my_chapter = function() return 6 end } CFG.mold = { items = function(l) return l end } LIFT = { mv = false, closed = false, resets = 0, opened = 0 }
  TIMER = { call = function() LIFT.resets = LIFT.resets + 1 end } AREA = { call = function() return { call = function() return { call = function() return { x = 10, y = 0, z = 10 } end } end } end }
  EL = { get_field = function(_, f) return f == "InsideCheckArea" and AREA or TIMER end, call = function(_, m) if m == "get_IsMove" then return LIFT.mv elseif m == "checkClose" then return LIFT.closed elseif m:find("^openDoor") then LIFT.opened = LIFT.opened + 1 return true end return false end }
  scene_object = function() return { call = function() return { EL } end } end function cage(x, y) LIFT.resets, LIFT.opened, CFG.marg.jobs = 0, 0, {} state.render_pos = { x = x, y = y, z = 10 } NOW = NOW + 10 X.cage_tick(NOW) for _, j in ipairs(CFG.marg.jobs) do j() end return LIFT.resets * 10 + LIFT.opened end''')
ok(L.eval("cage(10.5, 1.6)") == 10 and L.eval("cage(14, 1.6)") == 0 and L.eval("cage(10.5, 12)") == 0, "the other player in the cage: its door stays open here; beside it or on another floor: not")
new("LIFT.closed = true"); ok(L.eval("cage(10.5, 1.6)") == 11, "shut here with them inside: opened"); new("LIFT.mv = true"); ok(L.eval("cage(10.5, 1.6)") == 0, "a moving lift is left alone")

# the wait after a move
new('S = { recent = {}, FORCE_REPEAT_S = 60, LEVEL_FIRST = { c03e22_00 = 3 }, last_settle = { result = "still there" } } CFG.story = S CFG.guard.cutscene = function() return false end ' + cut("function CFG.story.force_after_settle(now)", "\n-- A transform for the game"))
ok(abs(L.eval('(function() S.last_move = { id = "c03e21_00", at = NOW - 0.5 } S.force_pending = { id = "c03e21_00" } S.force_after_settle(NOW) return S.force_wait.untilt - NOW end)()') - 0.1) < 1e-6, "played 0.6 s after the move, not 1.1")
ok(L.eval('(function() S.last_move = { id = "c03e22_00", at = NOW - 0.5 } S.force_pending = { id = "c03e22_00" } S.force_after_settle(NOW) return S.force_wait.untilt - NOW end)()') == 3, "a scene its level must start keeps its 3 s")

# crates under the short hold
new('P = { pend_at = -1, PEND_EVERY = 0, hold_rounds = {}, PENDING_S = 60, hold = function() return HOLD end, hold_light = function() return LIGHT end, apply_one = function(e) DONE = e.kind return true end } HOLD = "FORCE played a cutscene a moment ago" ' + cut("function P.apply_pending(now)", "\n-- the machine of a locker's parent"))
new('P.pend = { a = { kind = "b", t = NOW } } P.apply_pending(NOW)'); ok(L.eval("DONE") == "b", "a crate bursts here although a scene was played a moment ago")
new('DONE = nil LIGHT = "a cutscene is playing" P.pend = { a = { kind = "b", t = NOW } } P.apply_pending(NOW)'); ok(L.eval("DONE == nil"), "not during a scene")
print("all ok" if bad == 0 else f"{bad} FAILED"); raise SystemExit(bad != 0)
