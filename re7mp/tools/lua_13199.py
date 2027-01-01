# 13.199: the camcorder's picture fills a window that is not 16:9 (splitscreen). The shutter: lua_13159_ch2.py.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13199.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); L.execute('''W, H, ON, JOBS, L = 960, 1080, true, {}, {}
 imgui = { get_display_size = function() return { x = W, y = H } end }
 function node(name, adj, scale, kids, trans) local n = { name = name, adj = adj, scale = scale } n.get_type_definition = function() return { is_a = function() return trans ~= false end } end
   for i, k in ipairs(kids or {}) do k.next = kids[i + 1] end
   n.call = function(s, m, v) if m == "get_ResolutionAdjust" then return s.adj elseif m == "get_ResAdjustScale" then return s.scale elseif m == "set_ResAdjustScale" then s.scale = v SETS = (SETS or 0) + 1 return nil
     elseif m == "get_Name" then return s.name elseif m == "get_Child" then return kids and kids[1] elseif m == "get_Next" then return s.next end error(m) end return n end
 TEX = node("tex", true, 2, nil, false) INNER = node("frame", true, 2, { TEX }) PLAIN = node("plain", false, 2) ROOT = node("main", true, 2, { INNER, PLAIN })
 VIEW = { call = function(_, m) assert(m == "get_Child") return ROOT end }
 GUI = { call = function(_, m) assert(m == "get_View") return VIEW end }
 GO = { call = function(_, m) if m == "get_Update" then return ON end return GUI end }
 UI = { call = function() return GO end }
 sdk = { typeof = function(t) return t end }
 CFG = { busy = {}, marg = { jobs = JOBS }, mold = { items = function(l) return l or {} end }, couch = { scene = function() return { call = function(_, _, t) return t == "app.VideoCameraUI" and { UI } or nil end } end } }
 function go(now) L.tape_tick(now) while #JOBS > 0 do table.remove(JOBS, 1)() end end''')
L.execute(cut("L.STRETCH, L.tape_n, L.tape_names = 1, 0, {}", "-- A player's saved options ask for full screen"))
L.execute("ON = false go(10)"); ok(L.eval("SETS") is None, "no tape is playing: nothing is touched")
L.execute("ON = true go(12)"); ok(L.eval("ROOT.scale == 1 and INNER.scale == 1 and PLAIN.scale == 2 and SETS == 2"), "what is fitted to the window is stretched, the rest is left alone")
L.execute("go(12.5) go(14)"); ok(L.eval("SETS") == 2 and L.eval("L.tape_n") == 2, "once")
L.execute("ROOT.scale = 2 W, H = 1920, 1080 go(16)"); ok(L.eval("SETS") == 2, "a 16:9 window: as the game has it")
L.execute("W = 1920 H = 540 GUI.call = function() error('gone') end go(18)"); ok("gone" in L.eval("L.last_error"), "a layer that is gone: said, no error")
# --- props moved from afar
L = LuaRuntime(); L.execute('''state = { role = "host", local_pos = { x = 0, y = 1.6, z = 0 }, local_quat = "q", render_pos = { x = 50, y = 1.6, z = 0 } } P = { n = {}, NEAR_ME_M = 2.5 }
 CFG = { FORWARD = { 0, 0, -1 }, own = { peer = {} } } function rotate(q, f) assert(q == "q") return { 0, 0, -1 } end
 function dist3(a, b, c, x, y, z) return math.sqrt((a - x) ^ 2 + (b - y) ^ 2 + (c - z) ^ 2) end function cc(o, m) if o == nil then return nil end return o.p end
 enemy = { roots = { { name = "Em3000", xf = { p = { x = 6, y = 0, z = 0 } } }, { name = "Em4000", xf = { p = { x = 0, y = 0, z = 0 } } } } }''')
L.execute(cut("P.SHOT_S, P.SHOT_M, P.FOE_M", "-- every POLL_S: the props near me; one that moved"))
ok(not L.eval("P.from_afar({ x = 0.3, y = 1, z = -8 }, 10)"), "a prop far off moves by itself: not told")
L.execute("state.gun_shot_at = 9.5"); ok(L.eval("P.from_afar({ x = 0.3, y = 1, z = -8 }, 10) and P.n.by_shot == 1"), "shot by me across the room: told")
ok(not L.eval("P.from_afar({ x = 3, y = 1, z = -8 }, 10)") and not L.eval("P.from_afar({ x = 0.3, y = 1, z = 8 }, 10)"), "beside the line, or behind me: not mine")
ok(not L.eval("P.from_afar({ x = 0.3, y = 1, z = -8 }, 12)"), "long after the shot: not mine")
ok(L.eval("P.from_afar({ x = 7, y = 0.4, z = 0.5 }, 20) and P.n.by_enemy == 1"), "a chair beside Jack: told by the host")
L.execute("state.render_pos = { x = 8, y = 1.6, z = 0 }"); ok(not L.eval("P.from_afar({ x = 7, y = 0.4, z = 0.5 }, 21)"), "the other player stands at it: theirs to tell")
L.execute("state.render_pos.x = 50 CFG.own.peer.Em3000 = true"); ok(not L.eval("P.from_afar({ x = 7, y = 0.4, z = 0.5 }, 22)"), "an enemy the other game runs: not told here")
L.execute("CFG.own.peer = {} state.role = 'join'"); ok(not L.eval("P.from_afar({ x = 7, y = 0.4, z = 0.5 }, 23)"), "the joiner's copies of enemies tell nothing")
ok(not L.eval("P.from_afar({ x = 0.2, y = 0.4, z = 0.1 }, 24)") and L.eval("P.n.afar_errors") is None, "a body at 0 0 0 pushes nothing; no errors")
# --- Eveline in the cargo hold of the ship tape: the real row, the real GS.serve_run
i = src.index("function GS.serve_run(key, r, list, now, u)"); SERVE = src[i:src.index("\nend\n", i) + 5]
def hold(run="CK_State", warp="End"):
    L = LuaRuntime(); L.execute('''NOW = 100 os = { clock = function() return NOW end } state = {} tracer = { crumb = function() end } CFG = { guard = { why = function() end } } PUTS = {}
 GS = { m = {}, n = {}, NOTES = {}, SCENE_WAIT_S = 10, FOLLOW_S = 5, to_spend = {} } function GS.note(t) GS.NOTES[#GS.NOTES + 1] = t end function GS.state(f) return f.st end
 function GS.put(f, n) f.st = n PUTS[#PUTS + 1] = f.name .. ":" .. n return true end function GS.ran_out(u, cur) return u.done[cur] == true end''')
    row = cut('    { pat = "^475_Runaway$"', '    { pat = "^500_B2F_ElevatorEvent$"'); L.execute("U = " + row.strip().rstrip(","))
    L.execute(cut("GS.RUNAWAY_S = 25", "function GS.run_on(name)")); L.execute(SERVE)
    L.execute(f"R = {{ name = '475_Runaway', fsm = {{ name = 'run', st = '{run}' }}, go = {{}} }} W = {{ name = '475_Em3500_Warp', fsm = {{ name = 'warp', st = '{warp}' }}, go = {{}} }} GS.m['-/475_Runaway'] = R GS.m['-/475_Em3500_Warp'] = W LIST = {{}}")
    L.execute("function told(s) LIST[#LIST + 1] = { to = s, from = 'TrgTest', at = NOW } end function look(d) NOW = NOW + (d or 0.5) R.been = R.been or {} R.been[R.fsm.st] = true if #LIST > 0 then GS.serve_run('-/475_Runaway', R, LIST, NOW, U) end GS.runaway_tick(NOW) return R.fsm.st end")
    return L
L = hold(); L.execute("told('MotionRun') told('TriggerTest') told('CloseDoor') look()")
ok(L.eval("R.fsm.st") == "MotionRun", "they went round the pillar and are done; mine waited for its own speech: she runs here too")
L.execute("look() A = R.fsm.st R.fsm.st = 'TriggerTest' look()"); ok(L.eval("A == 'MotionRun' and R.fsm.st == 'CloseDoor'"), "she runs to the end, then the door is shut")
L.execute("look() R.fsm.st = 'CK_State' N = #PUTS told('CloseDoor') look() look()"); ok(L.eval("#PUTS == N"), "over here: she does not run a second time")
L = hold(warp="Ck_Trg"); L.execute("told('MotionRun') look() A = R.fsm.st B = W.fsm.st look() W.fsm.st = 'Activate_On' look() C = R.fsm.st W.fsm.st = 'wait' look()")
ok(L.eval("A == 'CK_State' and B == 'Noise_Lv1' and C == 'CK_State' and R.fsm.st == 'MotionRun'"), "not at the door yet here: put there first, then she runs")
L = hold(run="TrgTest"); L.execute("told('MotionRun') look() R.fsm.st = 'TriggerTest' look() A = R.fsm.st told('CloseDoor') look()"); ok(L.eval("A == 'TriggerTest' and R.fsm.st == 'CloseDoor'"), "both near: in step, as before")
L = hold(run="TriggerTest"); L.execute("told('MotionRun') look() look()"); ok(L.eval("R.fsm.st == 'TriggerTest' and #PUTS == 0"), "mine ran first: left alone")
L = hold(run="End"); L.execute("told('CloseDoor') look()"); ok(L.eval("#PUTS == 0 and #LIST == 0"), "mine is over: nothing is done")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
