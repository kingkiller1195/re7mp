# 13.99994: one-way doors without the text, dropped items, the watch on other bodies. py -3.12 tools/lua_1399994_general.py (needs lupa). Functions are cut out of the real script; the door runs the level's own steps.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''T = 100 os.clock = function() return T end tracer = { crumb = function() end } state = { role = "join" } freed = 0
function at(x) local t = {} function t:call(m) if m == "get_Position" then return { x = x, y = 0, z = 0 } end return t end return t end
CFG = { guard = { why = function() end }, door = { ours = {}, doors = {}, get = function(d) return d.locked end, try = function(d) d.locked = false freed = freed + 1 return true end } }
function door(id, x) CFG.door.doors[id] = { d = { locked = true, call = function(_, m) return at(x) end } } end
GS = { m = {}, n = {}, FOLLOW_S = 6, SCENE_WAIT_S = 60, note = function() end, state = function(f) return f.st end, has = function(f, s) return f.bar == true and s == "GimmickStart" end,
    put = function(f, s) f.st = s f.seen = (f.seen or "") .. s .. " " return true end }
function told(bar, st) freed = 0 CFG.door.doors = {} door("far", 9) door("near", 1) R = { name = "1WayOpen", go = at(0), fsm = { st = st or "InteractTest_Open", bar = bar } } GS.m = { k = R }
    local u = GS.run_on("1WayOpen") local q = { { from = "CheckDoor_Lock", to = "InteractOff", at = T } } assert(GS.told_step(u, "CheckDoor_Lock", "InteractOff")) return GS.serve_run("k", R, q, T, u) end''')
L.execute("GS.RUN_ON = {\n" + cut('    { pat = "^1Way.*Open$"', "    -- (13.99992, 27 Dec, the owner: \"Rope on the door") + "}")
L.execute(cut("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine whose work"))
L.execute("told(false)"); ok(L.eval("R.fsm.seen") == "InteractOn " and L.eval("freed") == 1 and L.eval("CFG.door.doors.near.d.locked") is False and L.eval("CFG.door.doors.far.d.locked") is True, "a plain one: straight behind the text, this door unlocked and no other")
L.execute("told(true) a = freed R.fsm.st = 'EndCheck' T = T + 0.4 GS.oneway_tick(T)"); ok(L.eval("a") == 0 and L.eval("R.fsm.seen") == "GimmickStart InteractOn " and L.eval("freed") == 1, "one with a bar: the bar first, then behind the text")
L.execute("told(false, 'StateCheck_Open')"); ok(L.eval("R.fsm.seen") is None, "open here already: left alone")
ok(L.eval("GS.run_on('1WayLock') == nil"), "the locked side's machine is not this row's")
# dropped items
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''give = {} WALL, FLOOR = 99, 99 CFG = { aim = { eye = { blocked = function(o, q) if o.y ~= q.y then return o.x <= FLOOR end return q.x >= WALL end } } }''')
L.execute(cut("give.DROP_M = 1.5", "\nlocal function spawn_world_item("))
ok(L.eval("give.drop_far(0, 0, 0, 1, 0)") == 1.5, "free floor: 1.5 m in front")
ok(L.eval("(function() WALL = 1.6 return give.drop_far(0, 0, 0, 1, 0) end)()") == 1.15 and L.eval("(function() WALL = 1 return give.drop_far(0, 0, 0, 1, 0) end)()") == 0.8, "a wall: nearer, never less than before")
ok(L.eval("(function() WALL, FLOOR = 99, 0.5 return give.drop_far(0, 0, 0, 1, 0) end)()") == 0.8, "no floor there (stairs, a hole): as before")
ok(L.eval("(function() CFG.aim = nil return give.drop_far(0, 0, 0, 1, 0) end)()") == 0.8, "the look fails: as before")
# the watch
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("W = { note = function() end } CFG = { real = {} } function B(j) return { go = {}, xf = { call = function() return j end } } end"); L.execute(cut("function W.fits(B)", "\nfunction W.tick(now)"))
def fits(m, j): L.execute(f"CFG.real.model = '{m}'"); return L.eval(f"W.fits(B({j}))")
ok(fits("Pl3400", "{}") is True and fits("Em3000", "{}") is True, "Zoe, Jack: worn"); ok(not fits("Em3000", "nil") and not fits("Pl0000_Chapter1", "{}") and not fits("Pl2000", "{}"), "no such arm, Ethan without his hand, Mia with her own: not")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
