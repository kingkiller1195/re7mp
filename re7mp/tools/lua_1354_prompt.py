# The "press to start" after a shared restart (13.54), against a small stand-in of the game: py -3.12 tools/lua_1354_prompt.py (needs lupa). The function is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("CFG.retry.PROMPT_S, CFG.retry.PROMPT_FOR_S"); code = src[a:src.index("\nend\n", a) + 5]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(takes=True):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.globals().TAKES = takes
    L.execute('''PEER, WAIT, ENDED, SETS, NOW = true, false, false, 0, 0
    function peer_present() return PEER end
    GUI = { call = function(_, m, v) if m == "get_isWaitSkip" then return WAIT elseif m == "get_isSkipEnded" then return ENDED else SETS = SETS + 1 if TAKES then ENDED = v end end end }
    sdk = { typeof = function() end, get_managed_singleton = function() return { call = function() return WAIT end } end }
    function scene_object() return { call = function() return { GUI } end } end
    CFG = { mold = { items = function(x) return x end }, retry = { on = true, n = {}, note = function(t) LAST = t end } }''')
    L.execute(code + "function tick(n) for _ = 1, n do NOW = NOW + 0.1 CFG.retry.prompt_tick(NOW) end end"); return L
L = game(); L.execute("WAIT = true tick(30)"); ok(L.eval("SETS") == 0, "an ordinary load keeps its prompt")
L = game(); L.execute("CFG.retry.shared_at = NOW tick(50)"); ok(L.eval("SETS") == 0, "a shared restart that is still loading: nothing is touched")
L.execute("WAIT = true tick(2)"); ok(L.eval("SETS") == 0, "not in the moment the prompt comes up"); L.execute("tick(6)"); ok(L.eval("ENDED") and L.eval("SETS") == 1, "then it is answered, once")
L.execute("ENDED = false tick(50)"); ok(L.eval("SETS") == 1, "the next load's prompt is the player's again")
L = game(); L.execute("CFG.retry.shared_at = NOW PEER = false WAIT = true tick(30)"); ok(L.eval("SETS") == 0, "alone: the prompt stays")
L = game(False); L.execute("CFG.retry.shared_at = NOW WAIT = true tick(100)"); ok(L.eval("SETS") == 3 and L.eval("CFG.retry.n.prompt_failed") == 1, "it does not take: three tries, then the key is the player's")
L = game(); L.execute("CFG.retry.shared_at = NOW NOW = 200 WAIT = true tick(30)"); ok(L.eval("SETS") == 0, "long after the restart: not touched")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
