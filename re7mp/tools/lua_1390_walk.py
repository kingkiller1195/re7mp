# 13.90: Marguerite's walking goal leads to the player she is on; a hole or a ladder she walks to is left alone. py -3.12 tools/lua_1390_walk.py (needs lupa).
import os, lupa.lua55 as lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
i = src.index("A.way = { on = true"); part = src[i:src.index("function A.way.install()", i)]
L.execute('''local function go(n) return { get_address = function() return n end } end
  HOST, BODY, THREE, HOLE = go(1), go(2), go(3), go(4) function player_object() return HOST end CFG = { body = { go = BODY } }
  A = { forced = {}, mp = { goal = {}, obj = { [3] = { go = THREE } } }, target_go = function() return BODY end, note = function() end }
  STARTED = 0 AT = { t = HOST } function AT:call(m, v) if m == "get_TargetObj" then return self.t end self.t = v end
  TH = { get_address = function() return 77 end, call = function() return { call = function() STARTED = STARTED + 1 end } end }
  GOAL = { get_field = function() return TH end, call = function() return AT end }\n''' + part + '''
  function case(forced, slot, cur) A.forced[77], A.mp.goal[77], AT.t = forced or nil, slot, cur A.way.look(GOAL) return AT.t.get_address() end''')
c, g = L.globals().case, L.globals()
ok(c(True, None, g.HOST) == 2 and g.STARTED == 1, "she is on the joiner, her walk led to the host: it goes to the joiner, a new way is asked for")
ok(c(True, None, g.BODY) == 2 and g.STARTED == 1, "right already: nothing is asked again")
ok(c(False, None, g.BODY) == 1, "back on the host: her walk too")
ok(c(True, g.THREE, g.BODY) == 3, "on player 3: to player 3")
ok(c(True, None, g.HOLE) == 4 and c(False, None, g.HOLE) == 4, "on the way to a hole: left alone")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
