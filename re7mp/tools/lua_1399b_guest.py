"""13.9999, the guest house lines (wet clothes, leaning ladder, fridge, knocking), run outside the game.   py -3.12 tools/lua_1399b_guest.py"""
import math, lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(v, t):
    global bad
    print("ok   " if v else "WRONG", t); bad += 0 if v else 1
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
L.execute('''NOW, SENT, PEER = 0, {}, true  os.clock = function() return NOW end  as_text = function(v) return v end  txt = as_text
state, tracer = {}, {}  say = function() end  peer_present = function() return PEER end  net_send = function(k, t) SENT[#SENT + 1] = t end
Vector4f = { new = function(x, y, z, w) return { x = x, y = y, z = z, w = w } end }  Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
CFG = { marg = { jobs = {} }, npcwalk = { MSG = 1 }, low = {}, jack = { s = {} }, busy = {}, bday = {} }  H = { n = {}, lines = {} }  CFG.house = H
function H.bump(k) H.n[k] = (H.n[k] or 0) + 1 end  function H.note(t) H.lines[#H.lines + 1] = t end  function H.job(_, f) f() end''')
# water
L.execute(cut("H.WET = {", "\nfunction H.water_areas()"))
L.execute("A = { h = 1, o = { x = 0, y = 0.5, z = 0 }, axes = { { 1, 0, 0, 5 }, { 0, 1, 0, 0.6 }, { 0, 0, 1, 5 } } } function dep(x, y, z) return H.water_depth(A, { x = x, y = y, z = z }) end")
ok(E("dep(0, 0, 0)") == 1 and E("dep(4.9, 0, 0)") == 1, "standing in the water: 1 m deep")
ok(E("dep(6, 0, 0)") is None and E("dep(0, 0.8, 0)") is None and E("dep(0, 3, 0)") is None, "beside it, a puddle, or the floor above: dry")
L.execute('''SET = {} M = { get_address = function() return 7 end } function M:call(n, m, v, x) if n == "get_MaterialReady" then return true elseif n == "get_MaterialNum" then return 1 elseif n == "getMaterialVariableNum" then return 2
  elseif n == "getMaterialVariableName" then return v == 0 and "Roughness" or "BaseColor" else SET[v] = x end end
CFG.bday.getter = function() return { call = function() return 1 end } end  AT = { x = 0, y = 0, z = 0 }  CFG.body = { mc = M, go = { call = function() return { call = function() return AT end } end }, kids = {} }''')
L.execute(cut("function H.wet_parts(list)", "\n-- THE GARAGE'S SHUTTER"))
L.execute("H.water_areas = function() return { A } end H.wet_color = function() return { call = function() return { x = 1, y = 0.5, z = 1, w = 1 } end } end H.wet(100)")
ok(abs(E("SET[0]") - 0.4) < 1e-6 and abs(E("SET[1].y") - 0.275) < 1e-6 and E("SET[1].w") == 1, "in the water: shinier and darker, from the colour it was made with")
L.execute("AT.y = 3 for t = 101, 400 do H.wet(t) end")
ok(E("SET[0]") == 1 and E("SET[1].y") == 0.5 and E("next(H.WET.parts) == nil"), "two minutes later: dry, the numbers as made")
# the leaning ladder
L.execute(cut("CFG.low.LEAN_MIN,", "\nfunction CFG.low.on_remote_root("))
L.execute('''CFG.low.send = function(k, a) LEAN = a end CFG.jack.s.path = "Animation/Props/Ladder/motlist/Ladder.motlist" CFG.low.lean_tell({ x = -0.123, y = 0.696, z = 0.123, w = 0.696 }, 1)
CFG.low.on_remote_lean(LEAN, 1) X = { call = function(_, _, q) Q = q end } for t = 1, 100 do CFG.low.lean.got = t / 10 CFG.low.lean_put(X, 1.5708, t / 10) end''')
q = [E("Q." + k) for k in "wxyz"]
d = abs(sum(a * b for a, b in zip(q, (0.696, -0.123, 0.696, 0.123)))) / math.sqrt(2 * (0.696 ** 2 + 0.123 ** 2))
ok(d > 0.9995, "the ladder's own turn (its file) comes out again: %.5f" % d)
L.execute("Q = nil LEAN = nil CFG.low.lean_tell({ x = 0, y = 0.7, z = 0, w = 0.714 }, 9)"); ok(E("LEAN") is None, "an upright ladder: nothing is told")
# the fridge
L.execute('''P = { swings = {}, tracked = {}, n = {}, SWING_TILL_S = 12, event = function(t) EV = t end, parent_name = function() return "Refrigerator" end } local comp_of_type''')
L.execute('''CFG.anchor = { on = true, ready = function() return true end, retarget = function() POINTED = true end } DOOR, LOGIC = "interact_close_loop", "InteractTest_Open2nd"
R = { name = "InteractSwitch", c = {} } P.tracked.k = R''')
L.execute(cut("P.SWING_MINE_S = 5", "\nfunction P.run_checks(now)"))
L.execute('''P.swing_machine = function() return { call = function(_, _, s) DOOR = s end }, DOOR end P.swing_logic = function() return { call = function(_, _, s) LOGIC = s end }, LOGIC end
function jobs() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end''')
L.execute('P.swings.k = { want = true, t = 1, till = 9 } P.run_swings(1) jobs()'); ok(E("DOOR == 'interact_open' and LOGIC == 'InteractTest_Close' and POINTED == nil"), "theirs opened it: door and logic, nothing pointed at the stand-in")
L.execute('DOOR = "interact_open_loop" LOGIC = "InteractTest_Open2nd" P.swings.k = { want = true, t = 2, till = 9 } P.run_swings(2) jobs()'); ok(E("LOGIC == 'InteractTest_Close' and P.swings.k == nil"), "the door is open already, its logic is not: put right")
L.execute('DOOR = "interact_close_loop" P.swings.k = { want = true, t = 3, till = 9, mine = true } P.run_swings(3) jobs()'); ok(E("DOOR == 'interact_open' and P.n.swung_mine == 1"), "my own press that opened nothing: opened")
L.execute('EV = nil DOOR = "interact_open_loop" P.swings.k = { want = true, t = 4, till = 9, mine = true } P.run_swings(4) jobs()'); ok(E("EV == nil and P.swings.k == nil"), "my own press that worked: nothing")
# the knocking
L.execute(cut("H.KN = {", "\n-- BROUGHT TO MIA."))
L.execute('''local function part(run) local g = { on = true } g.go = { call = function(_, n, v) if n == "get_Update" then return g.on elseif n == "set_UpdateSelf" then g.on = v end end } g.fsm = { call = run } return g end
B, D, RUNS = false, false, "" S1, S2 = part(function() B = true RUNS = RUNS .. "start " end), part(function() D = true RUNS = RUNS .. "stop " end) H.kn_look = function() return B, D, S1, S2 end H.step = 500''')
L.execute('H.kn_heard("off") for t = 1, 20 do NOW = t if t == 1 then H.KN.want.off = 1 end H.knocking(t) end'); ok(E("RUNS") == "start stop " and E("S1.on == false and S2.on == false and #SENT == 0"), "theirs is over before mine began: begun, then ended, then the places are off, nothing told back")
L.execute('B, D, RUNS, SENT, H.KN.want, H.KN.idle, H.KN.said_on, H.KN.said_off = false, false, "", {}, {}, nil, nil, nil H.knocking(30) B = true H.knocking(31) D = true H.knocking(32) H.knocking(33)')
ok(E("RUNS") == "" and E("#SENT") == 2 and E("SENT[1]") == "KnockL|step|on||" and E("SENT[2]") == "KnockL|step|off||", "mine: told once each")
L.execute('B, D, SENT, H.KN.want, H.KN.idle, H.KN.said_on, H.KN.said_off = true, false, {}, {}, nil, nil, nil H.knocking(40) H.knocking(41)'); ok(E("#SENT") == 0, "a save in the middle of it: left alone")
print("ALL OK" if not bad else f"{bad} WRONG"); raise SystemExit(bad)
