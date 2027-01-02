# 13.176: the saw's counter is tied to the saw. Run: py -3.12 tools/lua_13176.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def table(link, mesh=True):
    L = LuaRuntime(); L.execute('''SAID, ORDER, TRAP, NOW, LINK = {}, {}, 2, 0, %s
 function thing(name, x) local o = { draw = false, upd = false, en = %s } o.get_field = function() end o.call = function(_, m, v) if m == "get_GameObject" or m == "get_Transform" then return o elseif m == "get_Position" then return { x = x, y = 0, z = 0 } elseif m == "get_DrawSelf" then return o.draw elseif m == "set_DrawSelf" then o.draw = v ORDER[#ORDER + 1] = name
   elseif m == "get_UpdateSelf" then return o.upd elseif m == "set_UpdateSelf" then o.upd = v elseif m:find("getComponent") then return o elseif m == "get_Enabled" then return o.en elseif m == "set_Enabled" then o.en = v elseif m == "get_sawGauge" then return LINK elseif m == "set_sawGauge" then LINK = v end end return o end
 SAW, GAUGE = thing("saw", 1), thing("gauge", 3.5) G = { get_field = function() end, call = function(_, m) return m == "get_sawMachine" and SAW or m == "get_sawGauge" and GAUGE or nil end } sdk = { typeof = function(t) return t end } CFG = {}
 function list_elements() return {} end function scene_object() return { call = function() end } end function player_object() end V = { flips = {}, FLIP_S = 1, n = {}, switched = true, game = 3, say = function(t) SAID[#SAID + 1] = t end, trap = function() return TRAP end }
 V.MACHINE_OF = { get_playerFingerMachine = 0, get_bankerFingerMachine = 0, get_playerElectricMachine = 1, get_bankerElectricMachine = 1, get_sawMachine = 2, get_sawGauge = 2 }
 function go(s) for _ = 1, s * 10 do NOW = NOW + 0.1 V.show_machines(G) V.saw_counter(G, NOW) end end function said(w) for _, l in ipairs(SAID) do if l:find(w, 1, true) then return true end end return false end''' % (link, str(mesh).lower()))
    i = src.index("V.MACHINE_ORDER = {"); L.execute(src[i:src.index("\nend\n", src.index("function V.show_machines(g)", i)) + 5]); return L
L = table("nil"); L.execute("go(5)"); ok(L.eval("ORDER[1] == 'saw' and ORDER[2] == 'gauge'"), "the saw comes first, then its counter")
ok(L.eval("LINK == GAUGE and V.n.counter_linked == 1"), "not tied: tied, once"); ok(L.eval("V.counter.drawn == true and V.counter.from_the_saw_m == 2.5 and said('2.50 m from the saw')"), "where it is goes into the report")
L = table("{}"); L.execute("go(5) n = #SAID go(20)"); ok(L.eval("V.n.counter_linked == nil and #SAID == n"), "tied already: left alone, said once")
L = table("{}", False); L.execute("go(1)"); ok(L.eval("GAUGE.en == true and V.n.counter_mesh_on == 1"), "its mesh was off: on")
L = table("nil"); L.execute("TRAP = 1 go(5)"); ok(L.eval("LINK == nil and V.counter == nil"), "another trap: nothing")
L = table("nil"); L.execute("GAUGE = nil go(5)"); ok(L.eval("said('the counter is not at this table') and #SAID < 4"), "a table without one: said once, no trouble")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
