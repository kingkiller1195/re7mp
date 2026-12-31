# 13.177: the saw's noise ends when the next trap is laid. Run: py -3.12 tools/lua_13177.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def table():
    L = LuaRuntime(); L.execute('''NOW, TRAP, HUM, LIGHT, STOPS, ENDS, SCENE = 0, 0, true, true, 0, 0, 0.5 local w = { call = function(_, m) if m == "stopAll" then STOPS = STOPS + 1 HUM = false end end }
 SAW = { call = function(_, m) if m == "endGame" then ENDS = ENDS + 1 HUM = false end end, get_field = function() return w end } GAUGE = { call = function(_, m) if m == "setLightOffAll" then LIGHT = false end end, get_field = function() return w end }
 G = { call = function(_, m) return m == "get_sawMachine" and SAW or m == "get_sawGauge" and GAUGE or nil end } V = { n = {}, say = function(t) SAID = t end, trap = function() return TRAP end, quiet = { at = 0, n = 0 } }
 function go(s) for _ = 1, s * 10 do NOW = NOW + 0.1 if NOW < SCENE then HUM = true end V.saw_quiet(G, NOW) end end''')
    i = src.index("V.QUIET_AT = {"); L.execute(src[i:src.index("function V.saw_home(g, step)", i)]); return L
L = table(); L.execute("go(2)"); ok(L.eval("HUM == false and LIGHT == false"), "the scene still held the saw at first and started it again: quiet a second later")
L.execute("go(10)"); ok(L.eval("ENDS == 4 and STOPS == 2 and V.quiet == nil and V.n.saw_quiet == 1"), "asked four times, all its sounds stopped, then done")
L.execute("HUM = true go(20)"); ok(L.eval("ENDS") == 4, "and it keeps off afterwards")
L = table(); L.execute("TRAP = 2 go(5)"); ok(L.eval("ENDS == 0 and HUM and V.quiet == nil"), "the saw is the trap: it may hum")
L = table(); L.execute("SAW = nil go(5)"); ok(L.eval("V.quiet == nil"), "no saw at this table: no trouble")
n = src[src.index("function V.next_game()"):]; n = n[:n.index("\nend\n")]; ok("elseif now_trap == 2 then V.quiet" in n and n.index("local now_trap") < n.index("elseif now_trap == 2"), "from the moment the next trap is laid, in both games")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
