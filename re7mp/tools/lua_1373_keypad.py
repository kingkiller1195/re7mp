# 13.73: the trap room's keypad scene comes from my own level at once, its spikes come down in both games, the debug file is written in slices with the same contents. The game as read in its level files:
# step 400's watcher arms the trap (sm1733) when the panel is in InteractTest_AfterEvent. The real code of the script under lupa: py -3.12 tools/lua_1373_keypad.py
import json, os
here = os.path.dirname(os.path.abspath(__file__)); base = os.path.join(here, "lua_1368_keypad.py")
t = open(base, encoding="utf-8").read(); H = {"__file__": base, "__name__": "base"}; exec(compile(t[:t.index("w = Two()")], base, "exec"), H)
G, Two = H["G"], H["Two"]; src, cut = G["src"], G["cut"]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. the spikes
TRAP = '''T = M("Default", { Default = false, EventStart_Main = "TrapReady", TrapReady = "AreaCheck", AreaCheck = "EventAvoid", EventAvoid = "Event_Avoid", Event_Avoid = false })
  local put = T.call function T:call(m, n) if m:find("^setCurrentState") then assert(TURN, "the trap was set from the frame") end return put(self, m, n) end
  O("sm1733_LucasTrap01A_Trap", { ["via.fsm.Fsm"] = T }) state = state or {} state.local_pos = { x = 53.6, y = 1, z = 22.2 } SCENE = false CFG.guard = { cutscene = function() return SCENE end }
  function fell() return T.at ~= "Default" end function code(n) PANEL.at = n end'''
def two():
    w = Two()
    for i in (0, 1): w.do(i, TRAP)
    w.run(10); return w
n = '''(function() local k = 0 for _, s in ipairs(T.been) do if s == "EventStart_Main" then k = k + 1 end end return k end)()'''
w = two(); w.do(0, 'T.at = "EventStart_Main"'); w.run(20); w.do(0, 'T.at = "AreaCheck"'); w.run(40)
ok(w.both("fell()") == [True, True] and w.both(n) == [0, 1], "the spikes come down for one: they come down for the other, once, and nothing is sent back")
w = two(); w.do(1, "SCENE = true"); w.do(0, 'T.at = "TrapReady"'); w.run(60); a = w.v(1, "fell()"); w.do(1, "SCENE = false"); w.run(20)
ok(a is False and w.v(1, "fell()"), "a scene holds my player under them: they wait until it is over")
w = two(); w.do(1, 'code("InputNumber_Event")'); w.run(10); w.do(1, 'code("InteractTest_AfterEvent")'); w.run(10); a = w.v(1, "fell()"); w.run(50)
ok(a is False and w.both("fell()") == [True, True], "my first code is in and no script arms them (the report): armed here after 1.5 s, and for the other player too")
w = two(); w.do(1, 'code("InputNumber_Event")'); w.run(10); w.do(1, 'code("InteractTest_AfterEvent")'); w.run(6); w.do(1, 'T.at = "EventStart_Main"'); w.run(60)
ok(w.v(1, n) == 0 and w.v(0, n) == 1, "the game's own watcher arms them: mine are left alone, the other player's follow")
w = two(); w.do(0, 'code("InteractTest_AfterDeathEvent")'); w.run(100); ok(w.both("fell()") == [False, False], "a panel that stands past the first code after a load: nothing is set off")
w = Two(); [w.do(i, TRAP) for i in (0, 1)]; w.do(0, 'T.at = "Event_Avoid"'); w.run(60); ok(w.v(1, "fell()") is False, "spikes that already lay there when I came: nothing is told")

# 2. the flag that starts the scene: at once, with my player at the keypad first
L = G["game"](); ev, ex = L.eval, L.execute
sp = cut("    SET_PIECES = {", "    set_pieces_live"); ok("c03_4_Main_AnsyouBangouInteract = true" in sp and "c03_4_Main_LucasAppearEventEnd" not in sp, "the flag that starts the scene does not wait for a quiet moment, the one that ends it does")
a = src.index("function FG.apply(now)"); body = src[a:src.index("\nend", a)]; ok(0 < body.index("CFG.story.keypad_first, now") < body.index("FG.write_true(e, name)"), "my player is moved before the flag is written")
ex('''CFG.story = { NEAR_M = 0.5, MAX_M = 200, moved = 0, my_chapter = function() return CH end, crumb = function() end, clean = function() end, note = function() end } CH = 5 AT = { 50, -0.6, 25 } pstat = { downed = false }
  CFG.busy, CFG.guard = { busy = false }, { cutscene = function() return SC end } function player_object() return {} end give = { player_pose = function() return AT[1], AT[2], AT[3] end } CFG.tp = { place = function(_, x, y, z) AT = { x, y, z } end }''')
ex(cut("CFG.story.LEVEL_FIRST = {", "function CFG.story.is_env")[:cut("CFG.story.LEVEL_FIRST = {", "function CFG.story.is_env").index("\nend\n") + 5])
f = "CFG.story.keypad_first(1)"; r = [ev(f), ev(f)]; ex("AT = { 50, 0, 25 } CH = 6"); r.append(ev(f)); ex("CH = 5 pstat.downed = true"); r.append(ev(f)); ex("pstat.downed = false SC = true"); r.append(ev(f)); ex("SC = false AT = { 500, 0, 25 }"); r.append(ev(f))
ok(r == [True, False, False, False, False, False] and ev("CFG.story.LEVEL_FIRST.c03e41_00") == 3, "moved once; not when there already, in another chapter, down, in a scene or far off")

# 3. the debug file in slices
def py(v):
    if not hasattr(v, "items"): return v
    d = {k: py(x) for k, x in v.items()}
    return [d[i] for i in range(1, len(d) + 1)] if d and list(sorted(d, key=str)) == sorted(range(1, len(d) + 1), key=str) else d or None
FILE = {}
def files(whole):
    L = G["game"](); g = L.globals(); g.DUMP = lambda v: json.dumps(py(v)); g.DUMPF = lambda p, v: FILE.__setitem__(p, json.dumps(py(v), indent=4))
    g.KEEP = lambda p, s: FILE.__setitem__(p, s)
    L.execute('''T0 = 0 os = { clock = function() T0 = T0 + 0.0004 return T0 end } json = { dump_string = DUMP, dump_file = DUMPF } FILES = { path = function(k) return k end, io_check = function() return true end, folder_ok = true, folder_note = 0 }
      io = { open = function(p) return { write = function(_, s) KEEP(p, s) return true end, close = function() end } end } state = { exe_version = "x" } CFG = { BUILD = "13.73", ALPHA = "47", RELEASE = "v", ver = {}, perf = { saving_quiet = function() return SAVING end } }
      dbg = { lines = {}, pinned = { "a {pin} [x]" }, events = {}, dirty = true, last_flush = -100 } for i = 1, 500 do dbg.lines[i] = string.format("%d a \\"line\\" ]} \\\\ %d", i, i) end
      dbg.extra = function() local h = { zero = 0, off = false, empty = {}, about = "x", text = 'a "}{" b', num = 0, deep = { about = "x", list = { 1, 2, { q = 0, r = 5 } } } } for i = 1, 80 do h["k" .. i] = { v = i, t = { i } } end return h end''')
    L.execute(cut("CFG.dbgf = { play_s", "\n")); L.execute(cut("CFG.dbgf.full = rawget", "\n-- Hide the other player for a while").replace("local function flush_debug", "function flush_debug"))
    if whole: L.execute("flush_debug(1000, true)")
    return L
files(True); old = json.loads(FILE.pop("debug")); L = files(False); n = 0
while "debug" not in FILE and n < 2000:
    n += 1; L.execute("flush_debug(1000)")
    if n == 3: L.execute('table.remove(dbg.lines, 1) dbg.lines[#dbg.lines + 1] = "new" SAVING = true for _ = 1, 50 do flush_debug(1000) end SAVING = false')
new = json.loads(FILE["debug"]); old["events"] = old["events"] or []; # (an empty list)
ok(new == old and L.eval("CFG.dbgf.slice_error") is None, "the file in slices reads the same as the file written at once")
ok(n > 20 and L.eval("CFG.dbgf.n") == 1 and L.eval("CFG.dbgf.job") is None, f"it took {n} frames, and none while the game saves"); FILE.clear()
L = files(False); L.execute("io.open = function() return nil end for _ = 1, 2000 do flush_debug(1000 + _) end"); ok(json.loads(FILE["debug"])["lines"] == old["lines"] and L.eval("CFG.dbgf.sliced") is False, "a file that cannot be opened: back to the old way")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
