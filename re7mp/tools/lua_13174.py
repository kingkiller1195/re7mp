# 13.174: the other player's Retry while I am in a menu restarts nothing here. Run: py -3.12 tools/lua_13174.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def fresh():
    L = LuaRuntime(); L.execute('''NOW, PLAYER, TITLE, DID = 100, {}, false, "" function player_object() return PLAYER end death, pstat, draw = {}, {}, {}
 CFG = { busy = {}, body = { on_title = function() return TITLE end }, episodes = { other = function() end, tick = function() end }, party = { playing = function() end }, marg = { jobs = {} } }
 CFG.retry = { on = true, PEND_S = 30, CHECK_S = 8, n = { heard = 0, echo = 0, pended = 0, no_load = 0 }, hook_tries = 9, note = function(t) SAID = t end, thaw = function() end, tape_over = function() return false end, tape_tick = function() end, cont_tick = function() end, prompt_tick = function() end,
  story = function() DID = DID .. "story " end, do_restart = function() DID = DID .. "restart " end, cont_wanted = function() DID = DID .. "cont " end, fallback = function() DID = DID .. "fallback " end }''')
    i = src.index("CFG.retry.ALONE_S = 3"); L.execute(src[i:src.index("net_on(CFG.retry.MSG", i)]); i = src.index("function CFG.retry.update(now)"); L.execute(src[i:src.index("\nend\n", i) + 5])
    L.execute("function go(s) for _ = 1, s * 5 do NOW = NOW + 0.2 CFG.retry.update(NOW) end end function hear(p) CFG.retry.on_message(p, NOW) end"); return L
for p, d in (("go", "restart "), ("save", "story "), ("cont", "cont ")):
    L = fresh(); L.execute(f"hear('{p}') go(5)"); a = L.eval("DID"); L = fresh(); L.execute(f"PLAYER = nil hear('{p}') go(20)")
    ok(a == d and L.eval("DID == '' and CFG.retry.n.no_game == 1"), f"'{p}': in a game as before, in the menu nothing")
L = fresh(); L.execute("TITLE = true hear('go') go(20)"); ok(L.eval("DID") == "", "at the title: nothing")
L = fresh(); L.execute("PLAYER = nil hear('go') go(1) PLAYER = {} go(5)"); ok(L.eval("DID") == "restart ", "no player for a second only (a scene): the restart follows, once")
L = fresh(); L.execute("CFG.busy.busy = true hear('go') go(5) CFG.busy.busy = nil go(5)"); ok(L.eval("DID") == "restart ", "heard while my game loads: after it, as before")
L = fresh(); L.execute("CFG.busy.busy = true hear('go') go(5) CFG.busy.busy = nil PLAYER = nil go(20)"); ok(L.eval("DID") == "", "and that load ended in a menu: nothing")
L = fresh(); L.execute("PLAYER = nil hear('go') go(1) CFG.busy.busy = true go(5) CFG.busy.busy, PLAYER = nil, {} go(5)"); ok(L.eval("DID") == "", "I chose an episode meanwhile: my own start is not restarted")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
