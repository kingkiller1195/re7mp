# 13.171: 21 against each other: a retry is a new match; the other player's character sits opposite. Outside the game, with stand-ins. Run: py -3.12 tools/lua_13171.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the retry: the two tables of lua_13167.py
t = (root / "tools/lua_13167.py").read_text(encoding="utf-8").replace("\r\n", "\n")
g = {"__file__": str(root / "tools/lua_13167.py")}; exec(compile(t[:t.index("h, j = pair()\n# the decider")], "tables", "exec"), g)
pair, run, SEL, WHO = g["pair"], g["run"], g["SEL"], g["WHO"]
h, j = pair(); [L.execute("V.was_in = true deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); a = h if h.eval(WHO) == "me" else j; a.execute("me('d')"); run(h, j, 10); s0 = h.eval("V.seed")
h.execute("V.points.me = 2 V.game = 3")
for L in (h, j): L.execute("CLOCK = CLOCK + 9 V.again('both games restarted', CLOCK) OLD = V.f")
ok(all(L.eval("V.f == nil and V.deal == 0 and V.game == 1 and V.points.me == 0 and #V.moves == 0 and #V.eaten == 0 and V.waiting == nil") for L in (h, j)), "after a retry: no old table, 0 : 0, game 1, no moves")
ok(h.eval("V.seed") not in (0, s0) and j.eval("V.seed") == 0, "the host has a new deck, the joiner waits for it")
j.execute("V.heard('v|13.167|%d|1|1001||0|', CLOCK)" % s0); ok(j.eval("V.seed") == 0, "a late word of the old match is not taken for it")
for L in (h, j): L.execute("machines()")
h.execute("V.tell(CLOCK)"); g["carry"](h, j); j.execute("V.tell(CLOCK)"); g["carry"](j, h)
ok(h.eval("V.seed") == j.eval("V.seed") and h.eval("V.ready(CLOCK)") and j.eval("V.ready(CLOCK)"), "both are ready with the same new deck")
[L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 10)
ok({h.eval(WHO), j.eval(WHO)} == {"me", "they"} and (h.eval(SEL), j.eval(SEL)) == (h.eval(WHO) == "me", j.eval(WHO) == "me"), "and the first round is played as ever")
h.execute("V.was_in = false n = V.n.restarts V.again('x', CLOCK + 50)"); ok(h.eval("V.n.restarts == n"), "before the table was ever there: nothing")
i = src.index("    if V.f and V.go and now - (V.alive_at"); L = LuaRuntime(); L.execute("V = { f = {}, again = function(w) WHY = w end, go = { call = function() return ALIVE end } } function look(now) " + src[i:src.index("\n    if not V.f then", i)] + " end ALIVE = true look(1)")
ok(L.eval("WHY == nil"), "the table is there: nothing"); L.execute("ALIVE = false look(2)"); ok(L.eval("WHY") == "the table was made anew", "its machines are gone: noticed without a word from anybody")
# --- the man opposite
i = src.index("CFG.foe21 = { on = true"); block = src[i:src.index("end -- do (CFG.foe21)", i) + len("end -- do (CFG.foe21)")]
def table():
    L = LuaRuntime(); L.execute('''N, READY, JOINTS, PARKED = 0, true, 152, 0 function list_elements(l) return l end function scene_object() return { call = function() return IKS end } end
 function thing(name, mesh) N = N + 1 local o = { id = N, name = name, draw = true, en = true, kids = {} } local m = { call = function(_, w, v) if w == "get_Enabled" then return o.en elseif w == "set_Enabled" then o.en = v elseif w == "get_MaterialNum" then return 0 end end, get_address = function() return o.id end } m.add_ref = function() return m end
  o.get_address = function() return o.id end o.add_ref = function() return o end
  o.call = function(_, w, v) if w == "get_Name" then return o.name elseif w == "get_Valid" then return not o.gone elseif w == "get_DrawSelf" then return o.draw elseif w == "set_DrawSelf" then o.draw = v elseif w == "get_Transform" or w == "get_GameObject" then return o
   elseif w == "get_Parent" then return o.par elseif w == "set_Parent" then o.par = v elseif w == "get_Child" then return o.kids[1] elseif w == "get_Next" then return o.nxt elseif w == "createComponent" then return m elseif w:find("getComponent") then return mesh and m or nil elseif w == "set_SameJointsConstraint" then o.same = v end end return o end
 function man(name) local b, head, ik = thing(name, true), thing("Em9800Head", true), thing("IKHandR") b.kids, head.nxt, ik.par = { head }, nil, b b.head = head return b, ik end
 sdk = { typeof = function(t) return t end } Vector3f = { new = function() return {} end } Quaternion = { new = function() return {} end } MADE = {}
 CFG = { vs21 = { on = true, CHAPTER = 30, say = function(t) SAID = t end }, busy = {}, story = { my_chapter = function() return 30 end }, real = { model = "Pl2000" }, ids = { family = function(m) return m:lower() end },
  who = { applied = "mia", entry = function(k) return ({ mia = { label = "Mia", models = { "Pl2000" } }, jack = { label = "Jack", models = { "Em3000" }, files = true } })[k] end },
  load = { KNOWN = { em3000 = { body = "jack.mesh" } }, entry = function() return { body = "mia.mesh", parts = { "mia_head.mesh", "mia_hand.mesh" } } end, part = function(p) return { material = {}, holder = {}, path = p } end },
  body = { create = function(n) local o = thing(n, true) MADE[#MADE + 1] = o return o end, give_resource = function() return true end, part_ready = function() return READY end, shared_joints = function() return JOINTS, 158 end },
  myself = { leave = function(k) k.go.draw = false k.go.par = nil PARKED = PARKED + 1 end, no_extras = function() end } }
 A, IA = man("Em9803") B, IB = man("Em9804") B.draw = false IKS = { IA, IB } NOW = 0 function go(s) for _ = 1, s * 4 do NOW = NOW + 0.25 CFG.foe21.tick(NOW) end end
 function on(m) local n = 0 for _, o in ipairs(MADE) do if o.draw and o.par == m and o.same then n = n + 1 end end return n end''')
    L.execute(block); return L
L = table(); L.execute("go(2)"); ok(L.eval("on(A) == 0 and A.en"), "while the character's files load, the game's man sits there")
L.execute("go(4)"); ok(L.eval("on(A) == 3 and not A.en and not A.head.en and A.draw") and "Mia" in L.eval("SAID"), "then their character, body, head and hands, on his joints; only his own meshes are off")
L.execute("A.draw, B.draw = false, true go(4)"); ok(L.eval("on(B) == 3 and on(A) == 0 and A.en and A.head.en and not B.en"), "another man sits down for the next game: moved over, the first is as he was")
L.execute("CFG.who.applied, CFG.real.model = 'jack', 'Em3000' go(8)"); ok(L.eval("on(B) == 1 and not B.en"), "they choose another character: he sits there")
L.execute("CFG.busy.busy = true go(1) for _, o in ipairs(MADE) do o.gone = true end MADE = {} CFG.busy.busy = nil A, IA = man('Em9803') IKS = { IA } go(4)"); ok(L.eval("on(A) == 1"), "after a retry: again, on the new man")
L.execute("CFG.vs21.on = false go(1)"); ok(L.eval("on(A) == 0 and A.en and A.head.en"), "the match is over: the game's man is back")
L = table(); L.execute("JOINTS = 20 go(12)"); ok(L.eval("on(A) == 0 and A.en"), "a body that does not fit: the game's man stays")
L = table(); L.execute("READY = false go(60)"); ok(L.eval("on(A) == 0 and A.en and #MADE < 15"), "files that never come: he stays, and it is given up")
L = table(); L.execute("CFG.load.part = function() error('boom') end go(30)"); ok(L.eval("A.en and A.head.en and CFG.foe21.n.errors < 6"), "errors: he stays")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
