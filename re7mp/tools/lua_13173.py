# 13.173: at the 21 table no scene of the other game is taken; elsewhere as before. And the lost round of 31 Dec 06:42 ends for both. Run: py -3.12 tools/lua_13173.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
i = src.index("function CFG.story.receive(payload, test)")
L = LuaRuntime(); L.execute('''TABLE, PLAYED = false, 0 state = {} CFG = { DEFAULT_NAME = "x", sflags = { own_table = function() return TABLE end }, story = { on = true, ignored = 0, received = 0, watched = 0, watch = {}, denied_why = function() end, event = function() end, note = function() end, follow = function() end, force_request = function() PLAYED = PLAYED + 1 end } }
''' + src[i:src.index("\n-- (13.33, the 20 Dec reports", i)])
L.execute("CFG.story.receive('c03e01_00|1.0|2.0|3.0|')"); ok(L.eval("PLAYED") == 1, "in the story: taken as before")
L.execute("TABLE = true CFG.story.receive('c07e25_01|53.9|-0.6|33.9|')"); ok(L.eval("PLAYED == 1 and CFG.story.n_table == 1"), "at the table: left alone")
t = (root / "tools/lua_13167.py").read_text(encoding="utf-8").replace("\r\n", "\n"); g = {"__file__": str(root / "tools/lua_13167.py")}; exec(compile(t[:t.index("h, j = pair()\n# the decider")], "tables", "exec"), g)
h, j = g["pair"](); run, WHO, SEL = g["run"], g["WHO"], g["SEL"]; [L.execute("deal() V.f.ts.st = 'PL_Draw'") for L in (h, j)]; run(h, j, 5); a, b = (h, j) if h.eval(WHO) == "me" else (j, h); right = True
for x, m in ((a,"d"),(b,"d"),(a,"t12"),(a,"s"),(b,"t12"),(b,"t12"),(b,"t12"),(b,"t12"),(b,"t12"),(b,"t12"),(b,"s"),(a,"s")):
    right &= x.eval(SEL) and x.eval(WHO) == "me"; x.execute("me('%s')" % m); run(h, j, 40)
ok(right and a.eval("BATTLE") and b.eval("BATTLE"), "the 06:42 round: the last stay counts, both tables come to the verdict")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
