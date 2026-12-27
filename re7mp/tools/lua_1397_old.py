# Checks of 13.97 (old house, Lucas's part; stand-ins for the game, nothing of it was run in one): py -3.12 tools/lua_1397_old.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
E = L.eval
L.execute('''NOW = 0 os.clock = function() return NOW end SAID = {} say = function(t) SAID[#SAID + 1] = t end CFG = { gsync = { m = {} }, marg = { jobs = {} }, molded = { want = {} }, mold = {}, busy = {} } enemy = {} state = { role = "host" } SENT = {} net_send = function(_, t) SENT[#SENT + 1] = t end
function O(f) f.call = function(s, m, ...) m = m:match("^[%w_]+") local v = s[m] if type(v) == "function" then return v(s, ...) end return v end f.get_field = function(s, n) return s[n] end f.set_field = function(s, n, v) s[n] = v end return f end''')
# Marguerite's throw in the old house
L.execute(cut("enemy.GRAPPLE_NO = 19", "-- (13.86) A HOLD THAT LEAVES ME UNDER THE MAP") + cut("function enemy.grabber(name)", "\n-- WHO IS HELD is the host's word"))
L.execute('''ACT = { 23, 1 } local cc = O{ get_currentActionNo = function() return ACT[1] end, get_currentActionType = function() return ACT[2] end }
local ac, gr = O{ ["<myCommandActionController>k__BackingField"] = cc }, O{ get_isGrapple = true } sdk = { typeof = function(t) return t end }
R = { name = "Em3100", go = O{ getComponent = function(_, t) return t == "app.Em3100Grapple" and gr or ac end } }''')
ok(E('enemy.grab_word(R, "x")') == "FallDownGrapple_EM" and E("enemy.GRABBERS.em3100.kinds.FallDownGrapple") == 1, "her throw (action 23, kind 1) is a hold the joiner's game can do")
ok(E('(function() ACT[2] = 0 return enemy.grab_word(R, "x") == nil and enemy.GRAB_KINDS["FFDeathGrapple"] == nil end)()'), "the tape's death hold (kind 0) is not: that one stays with A.ff")
L.execute("G = {} " + cut("function G.gone(name, now)", "\n-- JOINER: is Em3600"))
ok(E('(function() G.left_at = 100 return G.gone("Em3100", 105) and not G.gone("Em3100", 130) and not G.gone("Em3600", 105) end)()'), "after it she is put away at once, for 20 s")
# the fire I lit
L.execute("HIT = { R = { n = {} } } " + cut("function HIT.my_fire(name, d, now)", "\n-- (12.136) my copy's health"))
L.execute('ON = true CFG.burn = { ac = function() return O{ slipWorks = O{ get_Item = function() return O{ get_isActive = function() return ON end } end } } end }')
ok(E('HIT.my_fire("n", { go = 1 }, 10) and (function() ON = false return HIT.my_fire("n", { go = 1 }, 10.2) and not HIT.my_fire("n", { go = 1 }, 11) and not HIT.my_fire("other", { go = 1 }, 10.1) end)()'), "a burning body that loses health burns by my fire; a fire for the look only does not count")
# an insect the host's zone puts to sleep beside the joiner
L.execute("S = { want = {}, note = function() end } CFG.molded.apart = function() return false end CFG.molded.is_bug = function(n) return n:match('^Em5') ~= nil end " + cut("S.near = { M = 10", "\nfunction S.update(now)"))
L.execute('''function P(id, name, x) return { id = id, s = O{ EnemyInstance = O{ get_Name = name, get_Transform = O{ get_Position = { x = x, y = 0, z = 0 } } }, IsSpawned = true, IsAlive = true, suspendType = 0 } } end
a, b, c = P("a", "Em5400", 5), P("b", "Em5400", 30), P("c", "Em4000", 5) CFG.mold.points = { a, b, c } state.remote = { pos = { x = 0, y = 1.6, z = 0 } } S.near.look(100)
function off(p, k) p.s.EnemyInstance = nil p.s.suspendType = k end off(a, 1) off(b, 1) off(c, 1) S.near.look(101)''')
ok(E("S.want.a ~= nil and S.want.b == nil and S.want.c == nil"), "brought back: the insect 5 m from the joiner; not one 30 m away, not a Molded")
ok(E('(function() for i = 1, 5 do S.want.a = nil a.s.EnemyInstance = O{ get_Name = "Em5400", get_Transform = O{ get_Position = { x = 5, y = 0, z = 0 } } } S.near.look(101 + i * 2) off(a, 1) S.near.look(102 + i * 2) end return S.near.n.resumed == 4 and S.want.a == nil end)()'), "four times a minute at the most (13.9999: was twice)")
ok(E('(function() a.s.EnemyInstance = O{ get_Name = "Em5400", get_Transform = O{ get_Position = { x = 5, y = 0, z = 0 } } } S.near.look(300) off(a, 0) a.s.IsAlive = false S.near.look(301) return S.want.a == nil end)()'), "a dead one stays dead")
# Lucas's video and the guard
L.execute("U = {} " + cut("U.TV_S, U.TV_STEPS", "\nfunction U.update(now)"))
ok(E('(function() CFG.gsync.m = { x = { name = "sm1763_Char12A_Sit", st = "VideoStart" } } local a = U.at_the_tv() CFG.gsync.m.x.tv = 5 local b = U.at_the_tv() CFG.gsync.m.x.tv = nil CFG.gsync.m.x.st = "Wait" return a and not b and not U.at_the_tv() and U.TV_S > 135 end)()'), "in the chair during the video: not a hang; the one who only watches has the old guard")
# the candle on the cake
L.execute("CFG.bday = { n = {}, note = function() end } CFG.tp = { why_not = function() return WHY end, go = function() MOVED = (MOVED or 0) + 1 end } " + cut("CFG.bday.BRING_S, CFG.bday.BRING_M", "\n-- a level script of the room by its name"))
L.execute("B = CFG.bday state.local_pos = { x = 20, y = 0, z = 0 } state.render_pos = { x = 0, y = 0, z = 0 }")
ok(E('(function() B.bring = { at = 10 } B.bring_tick(10.2) local early = MOVED WHY = "a cutscene" B.bring_tick(11) B.bring_tick(12.5) local held = MOVED WHY = nil B.bring_tick(14) return early == nil and held == nil and MOVED == 1 and B.bring == nil end)()'), "brought to the cake once nothing is in the way, once")
ok(E('(function() state.local_pos.x = 1 B.bring = { at = 20 } B.bring_tick(21) local near = B.bring == nil and MOVED == 1 WHY = "x" state.local_pos.x = 20 B.bring = { at = 30 } B.bring_tick(51) return near and B.bring == nil and MOVED == 1 end)()'), "not when I stand there already; given up after a while")
# a fallen Molded
L.execute("tracer = {} enemy_is_dead = function() return true end CFG.deadhide = { HIDE_S = 6, list = {}, n = { hidden = 0, failed = 0, alive = 0 }, free_bug = function() return true end, free_molded = function() end } CFG.molded.fall = function() end FALLS = true CFG.molded.find_comp = function() return O{ get_IsDeadAction = function() return FALLS end } end "
    + cut("function CFG.mold.molded(name)", "\nfunction CFG.mold.items(arr)") + "\n" + cut("CFG.deadhide.FELL_S = 20", "\nfunction CFG.deadhide.report()"))
L.execute('''D = CFG.deadhide function die(t, name) D.list = { { rec = { name = name or "Em4000_a" }, go = O{ get_Valid = true, set_DrawSelf = function(s, v) DRAWN = v end }, at = t } } DRAWN = true end
function run(t) D.update(t) for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end''')
ok(E("CFG.mold.falls('Em7800_2f8b7fe5ad44') == '7800' and CFG.mold.FALLS['7800'] == false and CFG.mold.FALLS['7700'] == 0 and CFG.mold.falls('Em6400') == nil"), "End of Zoe's Molded are asked for their fall, the swamp man is not")
ok(E("CFG.mold.molded('Em7700Blade') and CFG.mold.small('Em5400_a') and not CFG.mold.molded('Em5400_a') and not CFG.mold.small('Em3000') and not CFG.mold.small('Em6400CH92Battle')"), "who is a Molded, who comes from a spawn point, who is neither")
ok(E("(function() die(0) run(1) run(7) local a = DRAWN run(19) local b = DRAWN run(21) return a and b and DRAWN == false end)()"), "a Molded that fell lies there 20 s, not 6")
ok(E("(function() die(0) run(1) CFG.molded.want.x = 1 run(7) CFG.molded.want.x = nil return DRAWN == false end)()"), "a new one waits for a body: gone after 6 s as before")
ok(E("(function() FALLS = false die(0) run(1) run(7) local a = DRAWN FALLS = true die(0, 'Em5400_a') run(1) run(7) return a == false and DRAWN == false end)()"), "one that still stands, and an insect: after 6 s as before")
# the straw doll
L.execute("A = { n = {}, go = O{}, xf = O{ getJointByName = function(_, n) return n == 'R_Wep' and 'joint' or nil end } } cc = function(o, m, ...) return o:call(m, ...) end player_object = function() end "
    + cut("A.PIN, A.pinned = ", "\nfunction A.hide_tools()"))
ok(E('(function() local g = O{} local no = A.pin(O{}, "R_Wep", "InteractEvent_wp1250", 1) local yes = A.pin(g, "R_Wep", "InteractEvent_Interact_Doll_Fire_sm1816", 1) A.event = {} A.unpin(5) local kept = g.RootObjTemp == A.go and g.RootJoint == "joint" A.event = nil A.unpin(6) return not no and yes and kept and g.RootObjTemp == nil and A.pinned == nil end)()'), "the doll hangs on the stand-in's hand during its move and is given back after it")
i = src.index('pat = "^40_EmGen4100_Bossbeyamae00$"'); ok('setExecute(System.Boolean)' in src[i:i + 900], "the crawler's wall: its machine is started before it is put on the wall step")
print("ALL OK" if not bad else "%d FAILED" % bad); raise SystemExit(bad)
