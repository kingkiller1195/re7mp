# The other player's body after a new game and after a cutscene (13.54), against a small stand-in of the game: py -3.12 tools/lua_1354_body.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("function CFG.real.timer_tick(now)"); code = src[a:src.index("-- (13.52, 23 Dec, the owner: \"my body is not there", a)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(why="new game starting", secs=150):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, CH, GATE = 0, 2, "a cutscene is playing" function say(t) SAID = t end
    CFG = { movie = { flag = false }, door = { chapter = function() return CH end }, load = { on = true }, pack = { active = function() return true end }, body = { ETHAN_NAMES = {}, find_one = function() end },
        real = { model = "Pl0000_Chapter1", game_ready = function() return GATE end } }
    state = {}''')
    L.execute(code + "function tick(s) for _ = 1, s * 10 do NOW = NOW + 0.1 CFG.real.timer_tick(NOW) end end function hidden() return NOW < state.hidden_until end")
    L.globals().state.hidden_until, L.globals().state.hidden_why = secs, why; return L
L = game(); L.execute("tick(80) GATE = nil tick(5)"); ok(L.eval("hidden()"), "the opening scene (Chapter 0): still hidden, also in a quiet moment")
L.execute("CH = 4 CFG.movie.flag = true tick(45)"); ok(L.eval("hidden()"), "the opening's movie: still hidden")
L.execute("CFG.movie.flag = false tick(0.5)"); ok(L.eval("hidden()"), "not in the very moment it ends"); L.execute("tick(1.5)"); ok(not L.eval("hidden()") and L.eval("SAID"), "the movie is over: shown, about 20 s before the timer")
L = game(); L.execute("CH = 4 GATE = nil tick(5)"); ok(L.eval("hidden()"), "no movie seen: waits longer"); L.execute("tick(7)"); ok(not L.eval("hidden()"), "then shown")
L = game(); L.execute("CH = 4 GATE = 'the game is loading' tick(60)"); ok(L.eval("hidden()"), "a load keeps the timer")
for why in ("manual", "DLC starting"):
    L = game(why); L.execute("CH = 4 GATE = nil tick(30)"); ok(L.eval("hidden()"), f"'{why}' is left alone")
L = game(); L.execute("state.hidden_until = 0 GATE = 'a cutscene just ended'"); w = L.eval("CFG.real.file_body_waits")
ok(w(10) is not None and w(10.5) is not None and w(11.1) is None, "a body is begun 1 s after a cutscene, not 4 s"); L.execute("GATE = 'the game is loading'"); ok("loading" in w(12), "never in a load")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
