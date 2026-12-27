# 13.9999, the main house list: the cut leg glides, chainsaw Jack's burst comes at the burst (once), his weapon stays put away, his scissors can hurt, the shelf is cleared after the scene.
# The real functions out of lua/re7mp.lua against made-up objects. py -3.12 tools/lua_1399b_jack.py
import os, re, lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), encoding="utf-8").read()
def fn(name):
    a = src.index("\nfunction " + name + "(") + 1
    return src[a:src.index("\nend\n", a) + 5]
L = lupa.LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(what, v):
    global bad
    print("ok   " if v else "FAIL ", what); bad += not v
clock = {"t": 100.0}
L.globals().now_ = lambda: clock["t"]
L.execute('os.clock = function() return now_() end LC = { EASE_LEAST_S = 0.05, EASE_MOST_S = 0.15, EASE_GAP_S = 1.0, EASE_JUMP_M = 1.0 }')
L.execute(fn("LC.ease"))
L.execute('''c = {} function G(x, pj) return { pj = pj or "-", p = { x = x, y = 0, z = 0 }, q = { w = 1, x = 0, y = 0, z = 0 } } end
g0, g1, g2 = G(0), G(0.1), G(5)
function at(g, t) return LC.ease(c, g, t).x end''')
at, g = L.globals().at, L.globals()
ok("the first place is shown at once", at(g.g0, 0.0) == 0)
xs = [at(g.g1, 0.1 + k / 60) for k in range(8)]
ok("it glides to the next one in the time between two words", xs[0] == 0 and all(b >= a for a, b in zip(xs, xs[1:])) and 0 < xs[3] < 0.1 and abs(xs[-1] - 0.1) < 1e-9)
ok("a jump of 5 m is not glided", at(g.g2, 0.3) == 5)
ok("another holder: put there at once", L.eval('at(G(1, "Em3000/R_Wep"), 0.32)') == 1)

L.execute('''J = { n = {}, q = {}, lines = {}, bad = {} } calls = {} state = {}
tracer = { crumb = function() end } CFG = { jackvis = { applied = { x = 1 } }, own_hurt_at = nil }
sdk = { typeof = function(t) return t end }
function J.note(t) J.lines[#J.lines + 1] = t end
parts = { [2] = true, [3] = false }
mesh = { call = function(_, m, i, v) if m == "getPartsEnableCount" then return 16 elseif m == "getPartsEnable" then return parts[i] elseif m == "setPartsEnable" then parts[i] = v end end }
go = { call = function(_, m) return mesh end }
prefab = { call = function() end }
ac = { call = function(_, m, a) calls[#calls + 1] = m .. (a ~= nil and tostring(a) or "") if m == "get_deadBodyPrefab" then return prefab end end }
J.go = go function J.copy() return ac end function J.get_core() return { call = function() end } end''')
for f in ("J.splash", "J.run", "J.splash_tick", "J.hands", "J.scissors_hurt"): L.execute(fn(f))
names = lambda: list(L.globals().calls.values())
L.eval('J.run("parts", 0)')
ok("his death begins: no burst of flesh yet", "deadSplashEmtrue" not in names() and "deadPartsActivate" in names())
L.eval('J.run("core", 4)'); n = names()
ok("the burst: the flesh first, then the bomb", n.index("deadSplashEmtrue") < n.index("deadBomb"))
L.eval('J.run("splash", 1)')
ok("the host's own word after it: not twice", names().count("deadSplashEmtrue") == 1)
L.execute('J.mode = 3 J.host_e = { go = go } parts[2], parts[3] = false, true J.splash_tick(1) parts[2], parts[3] = true, false J.splash_tick(2) J.splash_tick(3)')
ok("the host tells the tearing once", list(L.eval("J.q").values()) == ["splash|1"])

L.execute('''J.splashed, J.torn_go, J.burst_go = nil, nil, nil J.armed, J.armed_go = 3, go
function thing(name) return { name = name, drawn = true, go = { call = function(_, m, v) hidden = name end } } end
CFG.ewpn = { list = function() return { thing("FireAxe"), thing("Scissors") } end } function J.under_him() return true end
hidden = nil J.hands(10)
flag = false J.ws = { get_field = function() return { call = function(_, m, v) if m == "setAttackColliderEnable" then flag = v end return flag end } end }
J.scissors_hurt(10) CFG.own_hurt_at = 11 J.scissors_hurt(11)''')
ok("the axe goes, the scissors stay", L.eval("hidden") == "FireAxe" and L.eval("J.n.hands_emptied") == 1)
ok("his scissors can hurt, and a hit is counted", L.eval("flag") is True and L.eval("J.n.hurt_me_with_scissors") == 1)
L.execute('flag = false J.splashed = true J.scissors_hurt(20)')
ok("not any more once he has burst", L.eval("flag") is False)

L.execute('''cleared = nil CFG.story = { shelf_due = { id = "c03e21_00", at = 0 }, clear_shelf = function(id) cleared = id end } playing = false CFG.guard = { cutscene = function() return playing end }''')
L.execute(fn("CFG.story.shelf_tick"))
L.execute('CFG.story.shelf_tick(1) playing = true CFG.story.shelf_tick(2) during = cleared playing = false CFG.story.shelf_tick(3)')
ok("the shelf is cleared after the scene, not during it", L.eval("during") is None and L.eval("cleared") == "c03e21_00")
L.execute('cleared = nil CFG.story.shelf_due = { id = "c03e21_00", at = 0 } CFG.story.shelf_tick(5) CFG.story.shelf_tick(21) CFG.story.shelf_tick(22)')
ok("a scene that never began leaves the head there", L.eval("cleared") is None and L.eval("CFG.story.shelf_due") is None)
raise SystemExit(1 if bad else 0)
