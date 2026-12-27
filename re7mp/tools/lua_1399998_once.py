# 13.99998: Mia's wall throw and her stair throw once, the knife scene for both, the hand of a one-piece character. py -3.12 tools/lua_1399998_once.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
BASE = '''T0 = 100 os.clock = function() return T0 end sdk = { find_type_definition = function() return { get_method = function() return 1 end } end, hook = function(_, _, f) HOOK = f end, to_ptr = function(v) return v end, PreHookResult = {} }
CFG = { story = { ran_here = {} }, busy = {}, solo = { c01_step = function() return STEP end } } STEP = 600 '''
# the wall
L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE + '''GS = { VIA_STEP = { { "800_2ndBattle_EventStart_ADE_Event_Obj", "StateCheck", "state00" } }, m = {}, n = {}, note = function() end, state = function(f) return f.st end, has = function() return true end, put = function(f, s) f.st = s PUT = (PUT or 0) + 1 return true end }''')
L.execute(cut("GS.WALL = {", "\n-- (13.50, 23 Dec, the owner: \"andres body doesnt appear\")"))
L.execute("N = '800_2ndBattle_EventStart_ADE_Event_Obj' F = { st = 'newstateB1F2F05C' } GS.m.k = { name = N, fsm = F } a = GS.via_step(N, 'StateCheck', F.st, F) GS.wall_once(T0)")
ok(L.eval("a") == "state00" and L.eval("F.st") == "newstateB1F2F05C", "the scene has not run here: their throw starts mine, as before")
L.execute("CFG.story.ran_here.c01e04_00 = T0 T0 = T0 + 0.5 GS.wall_once(T0)"); ok(L.eval("F.st") == "newstateB1F2F05C", "it has only just begun: left for a second")
L.execute("T0 = T0 + 1 a, b = GS.via_step(N, 'StateCheck', F.st, F), GS.via_step(N, 'state00', F.st, F) GS.wall_once(T0)"); ok(L.eval("a") == "StateCheck" and L.eval("b") == "StateCheck" and L.eval("F.st") == "StateCheck", "it ran: never started again, and the starter no longer waits for me")
L.execute("GS.wall_once(T0 + 1) CFG.story.ran_here = {} F.st = 'newstateB1F2F05C' GS.wall_once(T0 + 2)"); ok(L.eval("PUT") == 1 and L.eval("F.st") == "newstateB1F2F05C", "after a load everything as at the beginning")
# the stairs
L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE + "H = { THROW = {} }" + cut("function H.throw_over()", "\nfunction H.throw_tell("))
L.execute("a = H.throw_over() H.throw_done() b = HOOK(1) STEP = 800 c = HOOK(1) STEP = 600 H.THROW.done = nil d = HOOK(1)")
ok((L.eval("a"), L.eval("b"), L.eval("c"), L.eval("d")) == (False, 0, 1, 1), "after the throw she no longer looks for one; the throws of the axe fight and a new try after a load stay")
ok('F = { tag = "Chapter1Battle1_Finish_EM", grab = "Finish_EM", no = 8, kind = 1' in src and "kind = GL.kind or 0" in src, "the knife scene is ordered with its own type")
# the hand
L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE + '''Vector3f = { new = function(x) return x end } J = { L_Hand = { s = 1 } } J.L_Hand.call = function(j, _, v) j.s = v end X = { call = function(_, _, n) return J[n] end } CFG.body = { go = 1, xf = X, kids = {} } AC = { note = function() end }''' + cut("function AC.shrink(", "\nif re.on_pre_application_entry then"))
L.execute("AC.joints() a = J.L_Hand.s AC.stump = true AC.joints() b = J.L_Hand.s AC.stump = nil AC.joints() c = J.L_Hand.s J.L_Hand.s = 5 AC.joints() d = J.L_Hand.s")
ok((L.eval("a"), L.eval("b"), L.eval("c"), L.eval("d")) == (1, 0.001, 1, 5), "the hand goes, comes back once, and is not touched otherwise")
# a Molded asked out again and again
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("""OUT, SP = nil, true G = 0 tracer = { crumb = function() end } sdk = { get_managed_singleton = function() return {} end }
P = { get_field = function(_, f) if f == 'EnemyInstance' then return OUT end return SP end, set_field = function(_, f, v) SP = v end }
CFG = { deadhide = { rescue = function() end }, marg = { jobs = {} }, mold = { points = { { id = 'a', s = P } } }, molded = { ASK_EVERY = 2, ASK_FOR = 20, want = {}, asked_at = {}, n = { asked = 0, resets = 0 }, note = function() end, spawn_later = function() G = G + 1 SP = true end } } M = CFG.molded""")
i = src.index("CFG.molded.ASK_FAST, CFG.molded.ASK_FAST_FOR"); L.execute(src[i:src.index("\nend\n", src.index("function CFG.molded.ask(now)")) + 5])
L.execute("M.want.a = { since = 0, until_t = 20 } for i = 0, 12 do M.ask(i * 0.5) end"); ok(4 <= L.eval("G") <= 6 and L.eval("M.want.a ~= nil"), "marked as used but no body: asked again about every 1.2 s, not dropped for 30 s")
L.execute("OUT = 1 M.ask(8.1) a = M.want.a"); ok(L.eval("a") is None, "its body is there: done")
ok(L.eval("M.ask_gap(8)") == 2, "nobody waits: every 2 s as before")
# loose bodies when a pool starts
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("""function X(p) return { p = p, call = function(s, m, v) if m == 'get_Parent' then return s.p end s.p = v end } end
hook_method = function() end PAR = X() A, B, C, D = X(), X(), X(), X() D.gone = true
CFG = { molded = { n = {}, note = function() end, copies = { b = { addr = 2 } }, is_there = function(x) return not x.gone end } } M = CFG.molded""")
i = src.index("CFG.molded.loose = {}"); L.execute(src[i:src.index("\nfunction CFG.molded.repool(c)", i)])
L.execute("M.loose = { { xf = A, par = PAR }, { xf = B, par = PAR }, { xf = D, par = PAR } } M.pool_starts() a1, b1, d1 = A.p == PAR, B.p == PAR, D.p == nil M.pool_started()")
ok(L.eval("a1 and b1"), "loose bodies hang under the pool when it starts"); ok(L.eval("d1 and M.loose[3] == nil"), "one the game destroyed is not touched")
ok(L.eval("A.p == PAR and B.p == nil and M.copies.b.pool == PAR"), "one in use is taken out again, the other stays")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
