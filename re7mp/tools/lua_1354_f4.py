# F4 in a cutscene both players are in (13.54), against a small stand-in of the game: py -3.12 tools/lua_1354_f4.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("CFG.tp.SAME_SCENE_S = 90"); code = src[a:src.index("    T.arm = nil\n    tracer.tp_suspect = nil", a)] + " return 'moved' end\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(mine, theirs):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''state = { remote_name = "them" } WHY = "a cutscene is playing"
    CFG = { story = {}, jack = { s = { t = 0 }, remote = { at = 0 } }, tp = { FORCE_S = 6, n_refused = 0, refusals = {}, target = function() return 1, 2, 3 end, why_not = function() return WHY, WHY ~= nil end, say_result = function(t) return t end } }''')
    L.execute(code + "function at(t) CFG.jack.s.t, CFG.jack.remote.at = t, t CFG.tp.same_scene(t) end function press(t) at(t) return CFG.tp.go(t, 'F4') end")
    L.globals().CFG.jack.s.path, L.globals().CFG.jack.remote.path = mine, theirs; return L
S, P = "Animation/Ingame/c04/c04e38_00/motlist/x.motlist", "Animation/SetModel/sm0193/motlist/sm0193.motlist"
L = game(S, S); f = L.eval("press"); L.eval("at")(0)
ok("both in this cutscene" in f(2) and "both in this cutscene" in f(4), "both in the same scene: a second press does not move me either")
ok("again within" in f(95) and f(97) == "moved", "it hangs (90 s): two presses move me, as before")
L = game(S, "Animation/Ingame/c04/other/motlist/y.motlist"); f = L.eval("press"); ok("again within" in f(2) and f(4) == "moved", "another scene than mine: as before")
L = game(P, P); f = L.eval("press"); ok("again within" in f(2) and f(4) == "moved", "a gate or a drawer is not a cutscene: as before")
L = game(None, None); L.execute("WHY = nil"); ok(L.eval("press")(2) == "moved", "no scene: moved at once")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
