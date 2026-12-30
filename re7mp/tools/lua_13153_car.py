# 13.153: the garage car the mod holds is the one of the fight, and Jack is the one in it. Run: py -3.12 tools/lua_13153_car.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def world():
    L = LuaRuntime(); L.execute('''SAID, CARS, N = {}, {}, 0 as_text = function(v) return v end sdk = { typeof = function(t) return t end }
 function obj(t) N = N + 1 local a = N t.get_address = function() return a end return t end
 function car(st, up, jack) local c = { st = st, up = up, f = {} }
  local fsm = obj({ call = function() return c.st end }) local jgo = obj({ call = function(_, m) return m == "get_Name" and "Em3000" end }) c.jgo = jgo c.fsm = fsm
  local go = obj({ call = function(_, m) if m == "get_UpdateSelf" or m == "get_DrawSelf" then return c.up elseif m == "get_Transform" then return obj({}) elseif m == "get_Name" then return "sm9104" end end })
  c.o = obj({ call = function(_, m) return go end, get_field = function(_, f) if f == "Fsm" then return c.fsm elseif f == "Enemy" then return { call = function() return jgo end } end return c.f[f] end }) return c end
 CFG = { car = { instances = function() local o = {} for i, c in ipairs(CARS) do o[i] = c.o end return o end } } enemy = { roots = {} }
 S = { n = { looks = 0, found = 0 }, jack_name = "Em3000", note = function(t) SAID[#SAID + 1] = t end, fail = function(t) error(t) end, find_kids = function() return {} end, tyre_fields = function() return {} end }''')
    L.execute(cut("function S.ask_state(fsm)", "function S.fsm_state(car)")); L.execute(cut("function S.pick()", "-- (12.2) The car has TWO state machines"))
    L.execute("function read(t) return S.recheck(t, { state = S.ask_state(S.car.fsm) or '' }) end"); return L
L = world(); L.execute("A, B = car('', false), car('WaitPlayerGetInto', true) CARS = { A, B } S.car = S.find(0)")
ok(L.eval("S.car.comp == B.o"), "two cars: the one that answers, not the first of the list")
L = world(); L.execute("A = car('', true) CARS = { A } S.car = S.find(0) a = read(0.5) A.st = 'WaitPlayerGetInto' b = read(2)")
ok(L.eval("S.car.comp == A.o and a == false and b == false and #SAID == 1"), "one car that needs a moment, as on 26 Dec: kept")
L = world(); L.execute("A, B = car('', true), car('', false) CARS = { A, B } S.car = S.find(0) x = S.car.comp == A.o a = read(2) B.st, B.up = 'PlayerDriving', true b = read(2.5) c = read(3.1)")
ok(L.eval("x and a == false and b == false and c == true and S.car.comp == B.o"), "the report: the held one stays silent, the other wakes for the fight: taken within a second")
L = world(); L.execute("A = car('', true) CARS = { A } S.car = S.find(0) A.fsm = obj({ call = function() return 'PlayerDriving' end }) b = read(2)")
ok(L.eval("b == true and S.ask_state(S.car.fsm) == 'PlayerDriving'"), "the same car with a new state machine: read anew")
L.execute("S.car.fsm = obj({ call = function() return '' end }) S.claim = {} c = read(9)"); ok(L.eval("c == false"), "never changed in the middle of a claimed fight")
L = world(); L.execute("A = car('WaitPlayerGetInto', true) CARS = { A } enemy.roots = { { name = 'Em3000_n1', go = obj({}) }, { name = 'Em3000_n2', go = A.jgo } } S.car = S.find(0)")
ok(L.eval("S.jack_name") == "Em3000_n2", "two Jacks: the one that belongs to the car")
L = world(); L.execute("A = car('WaitPlayerGetInto', true) CARS = { A } S.car = S.find(0)"); ok(L.eval("S.jack_name") == "Em3000", "one Jack: his own name")
raise SystemExit(1 if bad else 0)
