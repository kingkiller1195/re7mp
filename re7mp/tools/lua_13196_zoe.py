# 13.196: a tester's seven End of Zoe bugs: the scenes through the level's own script, the swamp man's end, the boards, the gauntlet layers, Joe's hands, F4 without a floor.
# Outside the game, with stand-ins (script names and steps from the level's files, class and field names from the game's type list). Run: py -3.12 tools/lua_13196_zoe.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
ROW = next(l for l in src.split("\n") if l.startswith('    { pat = "^700_Em6800UseMedicineEvent$"'))
def scene(state):
    L = LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, NOTES, PLAYED = 100, {}, 0 os = { clock = function() return NOW end }
 function machine(st) return { st = st, puts = {} } end
 GS = { on = true, n = { scans = 1 }, m = {}, q = {}, qn = 0, RUN_ON = { ''' + ROW + ''' }, SCENE_WAIT_S = 20, SCENE_NEAR_M = 6, FOLLOW_S = 5 }
 function GS.state(f) return f.st end function GS.note(t) NOTES[#NOTES + 1] = t end function GS.put(f, st) f.st = st f.puts[#f.puts + 1] = st return true end
 function pstat_() end pstat, tracer, state = {}, { crumb = function() end }, { role = "joiner" } function player_object() return nil end
 CFG = { gsync = GS, guard = { why = function() return G end }, rope = {}, story = { force = true, force_bad = {}, recent = {}, forced = {}, by_script_at = {}, ATTIC = { id = "x" }, FORCE_REPEAT_S = 60, watch = {}, skipped = {},
   note = function(t) NOTES[#NOTES + 1] = t end, level_only = function() return false end, is_env = function() return false end, level_first = function() return nil end, force_blockers = function() return nil end,
   force_skip = function(w) SKIP = w end } }''')
    L.execute(cut("function GS.ran_out(", "function GS.told_step(")); L.execute(cut("function GS.run_on(name)", "GS.oneway, GS.BAR_S")); L.execute(cut("function GS.serve_run(", "-- (13.54) a trigger of mine"))
    L.execute("pcall(function() " + cut("CFG.story.BY_SCRIPT_S, CFG.story.by_script_at", "-- 1.5 s after a move") + " end) CFG.story.force_do = function() PLAYED = PLAYED + 1 end")
    if state: L.execute(f'GS.m["-/700"] = {{ name = "700_Em6800UseMedicineEvent", fsm = machine("{state}"), st = "older" }}')
    L.execute('''function ask() CFG.story.force_request("c09e43_00", 1, 2, 3, 1, 2, 3, "them") end
 function serve() local r, l = GS.m["-/700"], GS.q["-/700"] if r and l and #l > 0 then GS.serve_run("-/700", r, l, NOW, GS.RUN_ON[1]) end end
 function run(s) for _ = 1, s * 4 do NOW = NOW + 0.25 local R = CFG.story.force_retry if R and NOW >= R.next then R.next = NOW + 0.4 ask() end serve() end end''')
    return L
L = scene("newstate73ECDF22"); L.execute("ask() run(6)")
ok(L.eval("#GS.m['-/700'].fsm.puts") == 1 and L.eval("PLAYED") == 0, "the cure scene: my script starts it, once, and it is not played by its name as well")
ok(L.eval("CFG.story.force_retry == nil"), "and nothing waits behind it")
L = scene("newstate73ECDF22"); L.execute('GS.q["-/700"] = { { to = "EventSet", at = NOW } } ask() run(6)')
ok(L.eval("#GS.m['-/700'].fsm.puts") == 1 and L.eval("PLAYED") == 0, "their press was told as well: still once")
L = scene("EventSet"); L.execute("ask() run(6)"); ok(L.eval("PLAYED") == 0 and L.eval("#GS.m['-/700'].fsm.puts") == 0, "my script is at it already: left alone")
L = scene("newstateFFFF"); L.execute('ask() run(3) GS.m["-/700"].fsm.st = "newstate73ECDF22" run(3)'); ok(L.eval("PLAYED") == 0 and L.eval("#GS.m['-/700'].fsm.puts") == 1, "a script that comes to its step 3 s later is waited for")
L = scene(None); L.execute("ask() run(1) GS.n.scans = 2 run(4)"); ok(L.eval("#NOTES") > 0 and L.eval("NOTES[#NOTES]:find('played by its name') ~= nil"), "no such script in my level: by its name, as before")
L = scene("newstate73ECDF22"); L.execute('G = "a cutscene is playing" CFG.story.forced.c09e43_00 = NOW GS.q["-/700"] = { { to = "EventSet", at = NOW } } run(40)'); a = L.eval("#GS.m['-/700'].fsm.puts")
L.execute("G = nil run(3)"); ok(a == 0 and L.eval("#GS.m['-/700'].fsm.puts") == 1, "the scene plays here by its name: the script is not put into it, and goes on after it")
# ---- the swamp man
L = LuaRuntime(); L.execute("os = { clock = function() return 200 end } CFG = { story = { recent = {}, their_seq = {} }, busy = {} } enemy = {} A = { on = true, seen = {} }")
L.execute(cut("A.SWAMP, A.SWAMP_S", "function A.rule_of(")); L.execute(cut("function A.holds(name)", "-- JOINER, from the roots"))
L.execute("a = A.holds('Em6400CH94Battle') CFG.story.their_seq.c09e42_00 = 190 b = A.holds('Em6400CH94Battle') c = A.holds('Em6400CH92Battle') CFG.busy.ended_at = 195 d = A.holds('Em6400CH94Battle')")
ok(L.eval("not a and b and not c and not d"), "the swamp man is done when his end scene began, the one on the ship is not, a load forgets it")
# ---- the boards
L = LuaRuntime(unpack_returned_tuples=True); L.execute('''math.type = math.type function gfield(o, n) return o.f[n] end
 CFG = { flow = { mine_ch = 37 }, marg = { jobs = {} }, mold = { items = function(a) return a end } } tracer = { crumb = function() end }
 function obj(name, x, comps) local o = { name = name, x = x, draw = true, comps = comps or {}, kids = {} }
  function o:get_address() return self.name end
  function o:call(m, v) if m == "get_Name" then return self.name elseif m == "get_Transform" then return self.xf elseif m == "get_DrawSelf" then return self.draw elseif m == "set_DrawSelf" then self.draw = v elseif m:find("^getComponent") then return self.comps[v] end end
  o.xf = { call = function(_, m) if m == "get_GameObject" then return o elseif m == "get_Position" then return { x = o.x, y = 0, z = 0 } elseif m == "get_Child" then return o.kids[1] and o.kids[1].xf elseif m == "get_Next" then return o.nxt and o.nxt.xf end end } return o end
 function comp() local c = { on = true } function c:call(m, v) if m == "get_Enabled" then return self.on else self.on = v end end return c end
 sdk = { typeof = function(t) return t end } W, WP, FAR = comp(), comp(), comp()
 root = obj("sm3071_BreakBarricade03A", 0, { ["via.physics.Colliders"] = W, ["app.InteractObjectBase"] = comp() }) piece = obj("sm3071_BreakBarricade03A_Break", 0.2, { ["via.physics.Colliders"] = WP }) far = obj("Else", 9, { ["via.physics.Colliders"] = FAR })
 root.kids = { piece } piece.nxt = far
 GIM = { f = { _NowDurableValue = 300.0 }, call = function(_, m) return root end, set_field = function(s, k, v) s.f[k] = v end } LIST = { GIM } function scene_object() return { call = function() return LIST end } end
 P = { n = {}, event = function(t) LAST = t end }''')
L.execute(cut("P.BOARDS_WAIT_S, P.BOARDS_M", "-- (13.54, 23 Dec, the owner: \"burner fuel doesnt"))
L.execute('R = { kind = "k", name = "sm3071_BreakBarricade03A_Break", x = 0, y = 0, z = 0, c = { call = function() return piece end } } is = P.is_boards(R) P.boards_due[1] = { r = R, at = 1 } P.boards_tick(0.5) early = #CFG.marg.jobs P.boards_tick(2) CFG.marg.jobs[1]()')
ok(L.eval("is and early == 0 and GIM.f._NowDurableValue == 0 and not W.on and not WP.on and not root.draw"), "the boards: strength 0, not solid, not drawn")
ok(L.eval("piece.draw and FAR.on and far.draw"), "the flying pieces stay drawn, what is 9 m off is left alone")
L.execute("LIST = {} P.boards_finish(R)"); ok("no gimmick" in L.eval("P.boards_log[#P.boards_log]"), "nothing there: said in the report")
# ---- the looks
L = LuaRuntime(); L.execute("CFG = { wpn = {}, body = { face = { shown = {}, MAT_DEFAULT = {} } } }"); L.execute(cut("function CFG.body.face_wanted(", "-- (13.186, 1 Jan"))
L.execute("w = CFG.body.face_wanted a = w('pl9010_Gauntlet_m') b = w('pl9010_Hand_m') CFG.wpn.glove = true c = w('pl9020_Gauntlet_Emissive_m')"); ok(L.eval("a == false and b == nil and c == true"), "gauntlet layers only with a gauntlet in hand; the hand itself is left alone")
L = LuaRuntime(); L.execute("CFG = { pack = { dropped = {}, dropped_n = 0, ENTRY = { pl9000 = { parts = { 'legs' } } }, NAMES = {} } }")
L.execute(cut("function CFG.pack.part_name(", "-- (10.10) \"any that say")); L.execute(cut("CFG.pack.GUESSES =", "-- The hand meshes the game was seen")); L.execute("CFG.pack.learn_cache.n = 4 " + cut("function CFG.pack.parts_of(fam)", "-- Did re7mp.exe").replace("CFG.pack.parts_cache = {}", ""))
L.execute("CFG.pack.parts_cache = {} D = 'ch9/Character/Player/pl9000/pl9000/' LEARNED = { D..'pl9011.mesh', D..'pl9021.mesh', D..'pl9030.mesh', D..'pl9040.mesh' } CFG.pack.learned = function() return LEARNED end function names() local t = {} for _, p in ipairs(CFG.pack.parts_of('pl9000')) do t[#t + 1] = CFG.pack.part_name(p) end return table.concat(t, ' ') end")
ok(L.eval("names()") == "legs pl9010 pl9020", "Joe's known hands stay whatever else the game was seen to use: " + L.eval("names()"))
L.execute("local g = {} for _, n in ipairs({ 'pl9010', 'pl9011', 'pl9021', 'pl9030', 'pl9040', 'pl9003', 'pl9030_b' }) do g[n] = 'x' end CFG.pack.dropped.pl9000, CFG.pack.dropped_n = g, 7")
ok(L.eval("names()") == "legs pl0010 pl9020", "a side with nothing that loads wears the borrowed hand: " + L.eval("names()"))
# ---- F4
L = LuaRuntime(unpack_returned_tuples=True); L.execute("CFG = { tp = { target = function() return 50, 0, 0 end } } enemy = { hit = { wall_between = function(o) if o.x == 0 then return MINE end return THEIRS end } } give = { player_pose = function() return 0, 0, 0 end } function player_object() return {} end")
L.execute(cut("CFG.tp.FLOOR_UP_M", "function CFG.tp.say_result"))
L.execute("MINE, THEIRS = true, false a = CFG.tp.no_floor(1) MINE = false b = CFG.tp.no_floor(1) MINE, THEIRS = true, true c = CFG.tp.no_floor(1) MINE, THEIRS = nil, nil d = CFG.tp.no_floor(1)")
ok(L.eval("a and not b and not c and not d"), "F4 warns only when the ray finds my floor and not theirs")
print("FAILED" if bad else "all good", bad); raise SystemExit(bad > 0)
