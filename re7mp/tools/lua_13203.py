# 13.203, the red dog's head: only for the player who picked it up. Outside the game. Run: py -3.12 tools/lua_13203.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# two games, each with its own script, joined by their messages
L = LuaRuntime(); L.execute("""NOW = 1000
 function game(other) local E = { NOTES = {}, BAG = 0, COUNT = 0, CH = 5, HERE = true } setmetatable(E, { __index = _G }) E.state = {} E.os = { clock = function() return NOW end }
  E.peer_present = function() return E.HERE end E.net_send = function(_, t) if E.HERE then E.to[#E.to + 1] = t end end E.scene_object = function() return { call = function() return nil end } end
  E.items = { have_count = function() return E.BAG, true end, take_out = function(_, n) E.BAG = E.BAG - n end }
  E.CFG = { DEFAULT_NAME = "x", hatch = { MSG = 102 }, story = { my_chapter = function() return E.CH end }, sharedkey = { took = {}, note = function(t) E.NOTES[#E.NOTES + 1] = t end } } return E end""")
code = cut("CFG.crest = {", "net_on(CFG.hatch.MSG") + "\nlocal F = CFG.hatch " + cut("function F.receive(p)", "    if word == \"d\" then") + " end" # (the real receiver, down to the red head)
L.globals().CODE = code
L.execute("""function fresh() A, B = game(), game() A.to, B.to = {}, {} for _, g in ipairs({ A, B }) do assert(load(CODE, "c", "t", g))() g.CFG.crest.red_count = function() return g.COUNT end end end
 function turn(a, b) local t = a.to a.to = {} for _, m in ipairs(t) do b.CFG.hatch.receive(m) end end
 function go(s) for _ = 1, s do NOW = NOW + 1 A.CFG.crest.update(NOW) B.CFG.crest.update(NOW) turn(A, B) turn(B, A) end end
 function give() A.BAG, B.BAG = A.BAG + 1, B.BAG + 1 end""")
bags = lambda: (L.eval("A.BAG"), L.eval("B.BAG"))
L.execute("fresh() go(3) A.COUNT = 1 go(5)"); a = bags(); L.execute("give() go(5)"); ok(a == (0, 0) and bags() == (1, 0), "the host presses, both scripts give one: only the host keeps it")
ok(L.eval("B.CFG.sharedkey.took['3CrestKeyC'] ~= nil and A.CFG.crest.n.last_error == nil and B.CFG.crest.n.last_error == nil"), "the net at the door knows it was found")
L.execute("fresh() go(3) B.COUNT = 1 go(5) give() go(5)"); ok(bags() == (0, 1), "the joiner presses: only the joiner keeps it")
L.execute("fresh() go(3) A.COUNT = 1 go(5) B.BAG = 1 go(10)"); ok(bags() == (0, 1), "the finder has not got it (yet): nothing is taken from the other one")
L.execute("fresh() go(3) A.COUNT, B.COUNT = 1, 1 go(5) give() go(8)"); ok(bags() == (1, 1), "both pressed at once: both keep theirs, never none")
L.execute("fresh() A.BAG, B.BAG, A.COUNT = 1, 1, 1 go(8)"); ok(bags() == (1, 1), "an old save in which both have one: left alone")
L.execute("fresh() go(3) A.COUNT = 1 go(5) give() go(5) A.BAG, B.BAG, A.COUNT = 0, 0, 0 go(3) B.COUNT = 1 go(5) give() go(5)"); ok(bags() == (0, 1), "a Retry, now the other one picks it up: theirs")
L.execute("fresh() go(3) A.COUNT = 1 go(5) give() go(5) B.BAG = 1 go(5)"); ok(bags() == (1, 0), "a checkpoint brings the second one back: it goes again")
L.execute("fresh() go(3) A.COUNT = 1 go(5) A.HERE = false B.HERE = false give() go(8)"); ok(bags() == (1, 1), "the finder's game is gone: the other one keeps theirs")
ok('if word == "r" then return CFG.crest.red_heard(arg, os.clock()) end' in src, "the message reaches it")
# the door takes the first head too
L = LuaRuntime(); L.execute("C, CFG = { fsm = function() return 1 end }, { gsync = { state = function() return ST end, put = function(_, s) PUT = s return true end } }" + "\n" + cut("function C.put(go, x)", "function C.look(L, go, out)"))
for st, want in (("Default", "put in"), ("StateCheck_Reaction", "put in"), ("EndCheckA", "the door is busy")): L.execute(f"ST = '{st}'"); ok(L.eval("C.put(1, 'C')") == want, f"the door in {st}: {want}")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
