# 13.9999: the old house's child room. py -3.12 tools/lua_1399b_eve.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''hook_method = function() end tracer = { crumb = function() end } enemy = { remote = {} } function scene_object() return {} end
CFG = { story = { my_chapter = function() return 5 end }, mold = { points = {}, small = function(n) return n:match("^Em[45]") end, molded = function(n) return n:match("^Em4") end, read_points = function() return CFG.mold.points end },
  molded = { MAX = 8, MAX_BUGS = 16, copies = {}, dead_ids = {}, mine = {}, refused = {}, want = {}, asked_at = {}, kept = {}, REFUSE_FOR = 60, REASK_AFTER = 30, ASK_FOR = 20, n = { released = 0, repooled = 0 }, lines = {},
    note = function(t) CFG.molded.lines[#CFG.molded.lines + 1] = t end, take = function(name, id, p) CFG.molded.copies[name] = { addr = p.inst.a, xf = {} } end, weight_back = function() end } }
function xf(alive, parent) local x = { alive = alive, parent = parent, sets = 0 }
  function x:call(m, v) if m == "get_GameObject" then if not self.alive then error("InvalidOperationException") end return { call = function() return true end } elseif m == "get_Parent" then return self.parent elseif m == "set_Parent" then self.sets = self.sets + 1 self.parent = v end end return x end
function add(name, k) local id = string.format("%012x", k) enemy.remote[name .. "_" .. id] = { alive = true, rx = 1 } table.insert(CFG.mold.points, { id = id, inst = { a = k, get_address = function(s) return s.a end } }) return name .. "_" .. id end''')
L.execute(cut('function CFG.molded.is_bug(name)', '\n'))
L.execute(cut('function CFG.molded.is_there(xf)', '\n-- The game sleeps a far body'))
L.execute(cut('function CFG.molded.release(name, why)', '\nfunction CFG.molded.release_all('))
L.execute(cut('function CFG.molded.scan(now)', '\n-- (13.5, the owner'))
# the report's case: ten insects and nests out, then a Molded
L.execute('for k = 1, 10 do add("Em5400", k) end CFG.molded.scan(100) M = add("Em4000", 99) CFG.molded.scan(101)')
ok(L.eval('CFG.molded.copies[M] ~= nil'), "ten insects are copies, and the Molded still gets a place")
L.execute('for k = 200, 210 do add("Em4000", k) end CFG.molded.scan(102) c = 0 for n in pairs(CFG.molded.copies) do if n:match("^Em4") then c = c + 1 end end')
ok(L.eval('c') == 8 and L.eval('CFG.molded.n.no_place') == 4, "never more than 8 Molded; each one left out is said once")
# a destroyed body is not put under a parent
for alive, pool, want, what in (("false", "true", 0, "the body is destroyed"), ("true", "false", 0, "its pool is destroyed"), ("true", "true", 1, "both are there")):
    L.execute(f'x = xf({alive}) CFG.molded.repool({{ xf = x, pool = xf({pool}) }})'); ok(L.eval('x.sets') == want, f"back in its pool: {what}: set_Parent {want} times")
L.execute('g = xf(false) CFG.molded.copies.Em5520_a = { xf = g, pool = xf(false), woke = true, go = { call = function() error("touched") end } } CFG.molded.release("Em5520_a", "5 times in a row")')
ok(L.eval('g.sets == 0 and CFG.molded.copies.Em5520_a == nil and CFG.molded.n.gone == 1'), "a destroyed copy is forgotten, nothing is called on it")
# the rows: found by the real name and by the name as it is sent (no spaces), and they run once
G = lupa.LuaRuntime(unpack_returned_tuples=True)
i = src.index("    { pat = \"^1200_BGM_PianoSoundFromMotherRoom$\""); j = src.index("    -- (13.65, 23 Dec) the birthday room's shower", i)
G.execute("state = {} CFG = {} tracer = { crumb = function() end } GS = { n = {}, SCENE_WAIT_S = 30, FOLLOW_S = 3, note = function() end } GS.RUN_ON = {\n" + src[i:j] + "}")
G.execute(cut("GS.BESIDE_M = 20", "\nfunction GS.serve_run(")); G.execute(cut("function GS.ran_out(u, st)", "\nfunction GS.told_step(")); G.execute(cut("function GS.told_step(", "\n")); G.execute(cut("function GS.serve_run(", "\n-- (13.54) a trigger of mine"))
G.execute('''GS.state = function(f) return f.st end GS.put = function(f, s) f.st = s f.puts = (f.puts or 0) + 1 return true end
function machine(name, st) return { name = name, fsm = { st = st, call = function(self, m) self.woken = true end } } end
function run(r, from, to, now, at) local l = { { from = from, to = to, at = at or now } } return GS.serve_run("k", r, l, now, GS.run_on(r.name)), #l end''')
ok(G.eval('GS.run_on("1300_Fsm_BALL ON") ~= nil and GS.run_on("1300_Fsm_BALLON") == GS.run_on("1300_Fsm_BALL ON")'), "the ball: known by its real name and as it is sent")
G.execute('state.local_pos = { x = 0, y = 0, z = 0 } state.render_pos = { x = 50, y = 0, z = 0 } r = machine("1300_Fsm_BALL ON", "newstateAC7E0110") a, left = run(r, "newstateAC7E0110", "newstateCBC79D14", 10)')
ok(G.eval('r.fsm.puts == nil and left == 1'), "50 m apart: waits")
G.execute('state.render_pos.x = 5 a = run(r, "newstateAC7E0110", "newstateCBC79D14", 11) b = run(r, "newstateAC7E0110", "newstateCBC79D14", 12)')
ok(G.eval('a == true and b == false and r.fsm.puts == 1 and r.fsm.woken == true'), "beside each other: woken and run, once")
G.execute('r = machine("sm1402_CushionDoll01A_DetailSearch", "EndState") a = run(r, "InteractTest", "OBJ_Change_Wait", 10)'); ok(G.eval('r.fsm.puts == nil'), "the teddy already torn here: left alone")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
