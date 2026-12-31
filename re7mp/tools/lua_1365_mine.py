# Mia in the salt mine's visions and the mine's lift buttons (13.65), against a small stand-in of the game: py -3.12 tools/lua_1365_mine.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW, STEP, LOG = 0, 40, {}
CFG = { flow = { mine_ch = 6 }, slow = { story = function(f) return f == "c04_3_Main" and STEP or nil end }, eanim = { release = function() end }, marg = { jobs = {} } }
enemy = { driven = {}, let_go = function(n, d) d.freed = true end } state = {}
function enemy.in_ch4() return CFG.flow.mine_ch == 6 end function enemy_note(t) LOG[#LOG + 1] = t end
function thing(up, dr, a) return { up = up, dr = dr, a = a, call = function(s, m, v) if m == "get_UpdateSelf" then return s.up elseif m == "get_DrawSelf" then return s.dr elseif m == "set_DrawSelf" then s.dr = v end end,
    get_address = function(s) return s.a end } end
function mia(up, dr) go = thing(up, dr, 7) root = { name = "Em2000", go = go } enemy.driven.Em2000 = { go = go } end''')
L.execute(cut("enemy.vision = { own", "-- (12.11) END-STATE"))
E = L.eval
L.execute("HERE, AWAY = { alive = true }, { alive = true, inactive = 'parked' } mia(true, false) R = enemy.vision_step(root, HERE, 0)")
ok(E("R == false and go.dr == true"), "the host has her out: the copy, awake but not drawn, is drawn")
L.execute("mia(true, false) enemy.vision_step(root, AWAY, 0)"); ok(E("go.dr == false and enemy.driven.Em2000 ~= nil"), "the host's is away: not drawn")
L.execute("mia(false, false) enemy.vision_step(root, HERE, 0)"); ok(E("go.dr == false"), "asleep: left to enemy.wake")
L.execute("mia(true, false) enemy.driven.Em2000.parked_hidden = true R = enemy.vision_step(root, AWAY, 0)"); ok(E("R == true and enemy.driven.Em2000 == nil and go.dr == false"), "my game woke the one I had put away: my game runs her")
ok(E("enemy.vision_step(root, HERE, 10)"), "and keeps her when the host's comes out later"); L.execute("go.up = false"); ok(not E("enemy.vision_step(root, AWAY, 0)") and E("enemy.vision.own == nil"), "until my game takes her away")
for how, what in (("STEP = 5", "before the visions"), ("STEP = 100", "Eveline's last fight"), ("STEP = nil", "no such story here"), ("STEP = 40 CFG.flow.mine_ch = 1", "the guest house")):
    L.execute(how + " mia(true, false) R = enemy.vision_step(root, HERE, 0)"); ok(E("R == false and go.dr == false"), what + ": nothing is touched")
L.execute("CFG.flow.mine_ch, STEP = 6, 40 W = { n = { equipped = 0, equip_failed = 0 }, note = function() end, manager_of = function() return {} end, weapon_id = function() return 29 end, right_hand = function() return 0 end,"
    " equip_info = function() return { m = { call = function(_, _, id, h) PUT = id .. '/' .. h end } } end }")
L.execute(cut("W.VISION_TRIES", "-- (12.48, found by the fake-game test: \"attempt"))
L.execute("mia(true, true) SAW = { name = 'ChainSaw' } for t = 100, 111 do W.vision_equip('Em2000', root, SAW, t) end")
ok(E("PUT == nil and #CFG.marg.jobs == 3"), "the chainsaw: 3 tries, each in the game's own turn"); L.execute("CFG.marg.jobs[1]()"); ok(E("PUT == '29/0'"), "put in the right hand")
L.execute("PUT = nil enemy.driven.Em2000.parked_hidden = true CFG.marg.jobs[2]()"); ok(E("PUT == nil"), "not when she is away again")
# the lift
L.execute("X = {}"); L.execute(cut("X.BRING_NAMES = {", "-- (13.37, 22 Dec, the owner: \"if you use the gate"))
L.execute(cut("X.LIFT_NAMES = {", "-- (13.45) NOT WHILE")); L.execute(cut("function X.own_press_name", "function X.force_name"))
door, ride, ship = "InteractSendFsm<sm1909_SaltMineLiftSwitch01A_Push_1F@46.3,2.5,-75.1", "InteractSendFsm<sm1874_ShipElevatorControlPanel01A_Push@45.2,2.5,-79.3", "InteractSendFsm<sm1881_ShipElevatorSwitch01A_Push_B2F@75.3,9.3,19.9"
g = L.globals().X
for k, want in ((door, (True, False, False, True)), (door.replace("_1F", "_B1F"), (True, False, False, True)), (ride, (False, True, True, True)), (ship, (False, True, True, True))):
    ok((g.door_name(k), g.bring_name(k), g.own_press_name(k.lower()), g.lift_name(k)) == want, k.split("<")[1].split("@")[0] + ": door / brings / own Ethan / runs its machine = " + str(want))
f = cut("function X.apply_one(e, now)", "\nend\n") + "\nend"
L.execute('''COUNT, DONE = 0, {} X.n = setmetatable({}, { __index = function() return 0 end }) X.last_apply, X.REPEAT_NAMES, X.NEAR_PART, X.MUTE_S, X.GAP_S, X.NEAR_APPLY_M, X.FORCE_NEAR_M, X.LIFT_GAP_S = {}, {}, {}, 2, 2, 50, 3, 4 X.LIFT_LOOK_S, X.lift_unstick = 5, function() end CFG.zoe = { played = function() end }
function names_of() return "interactsendfsm" end function dist2d() return D end function no() return false end
X.lift_moving, X.force_name, X.is_cut, X.repeat_name, X.scripted_name, X.soft_name = no, no, no, no, no, no
X.reusable = function() end X.event = function(t) LOG[#LOG + 1] = t end X.count_of = function() return COUNT end X.reach = function() end tracer = { crumb = function() end }
C = { call = function(_, m) DONE[#DONE + 1] = m if m == "successInteract" then COUNT = COUNT + 1 end end }
CFG.tp = { go = function() MOVED = true end, why_not = function() end } READY, PARTS = true, 2
CFG.anchor = { on = true, buttons = true, n = {}, ready = function() return READY end, retarget = function() POINTED = true return PARTS, "none" end } state.local_pos = { x = 0, z = 0 } player_object = function() return nil end''')
L.execute(f); L.execute("X.not_there = function() return D > 3 end") # (13.97: lua_1397_ship.py has the place itself)
def press(key, d=20, setup=""):
    L.execute("COUNT, DONE, MOVED, POINTED, READY, PARTS, D, X.last_apply, X.lift_at = 0, {}, false, false, true, 2, %d, {}, nil %s" % (d, setup))
    L.globals().X.tracked = L.table_from({key: L.table_from({"c": L.globals().C, "x": 0, "z": 0})})
    r = g.apply_one(L.table_from({"key": key, "n": 1, "ch": "", "t": 100}), 100)
    return r, bool(E("MOVED")), bool(E("POINTED")), E("table.concat(DONE, ' ')")
ok(press(door) == (True, False, True, "successInteract FsmExecute()"), "the door switch, 20 m away: nobody moved, on the stand-in, its machine runs")
ok(press(door, setup="READY = false") == (False, False, False, ""), "no stand-in yet: waits, my Ethan does not press"); ok(press(door, setup="PARTS = 0") == (True, False, True, ""), "no player part: not pressed")
ok(press(ride) == (False, True, False, ""), "the ride, 20 m away: brought first"); ok(press(ride, 1) == (True, False, False, "successInteract FsmExecute()"), "beside it: pressed by my own Ethan")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
