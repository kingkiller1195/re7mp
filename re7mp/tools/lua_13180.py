# 13.180: the watch that crashed the game, a body whose mesh does not come, the bed that is no cutscene, her door. Outside the game, with stand-ins. Run: py -3.12 tools/lua_13180.py
import pathlib, re
from lupa import LuaRuntime
src = (pathlib.Path(__file__).resolve().parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i + 1)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the watch: nothing is put on a part before it has been whole for SETTLE_S
L = LuaRuntime(); L.execute("W = {} CFG = { busy = {} } M = {} function part() return { mc = { call = function(_, m) if M[m] == 'throws' then error('x') end return M[m] end } } end")
L.execute(cut("W.SETTLE_S = 3", "function W.make_display(k)"))
L.execute("k = part() function at(t, a, b, n) M.get_MeshReady, M.get_MaterialReady, M.get_MaterialNum = a, b, n return W.settled(k, t) end")
E = L.eval
ok(E("at(0, true, true, 2)") is False, "the part has just been put on: its pictures are left alone (this is where the game crashed)")
ok(E("at(2.9, true, true, 2)") is False and E("at(3.1, true, true, 2)") is True, "whole for 3 s: now")
for a in ("nil, true, 2", "true, nil, 2", "true, 'throws', 2", "true, true, 0", "false, true, 2"):
    L.execute("k = part() at(0, %s)" % a); ok(E("at(9, %s)" % a) is False, "not whole (%s): never, however long" % a)
L.execute("k = part() at(0, true, true, 2) at(2, true, false, 2)"); ok(E("at(3.5, true, true, 2)") is False, "it begins to count anew when it was not whole in between")
L.execute("k = part() at(0, true, true, 2) CFG.busy.busy = true at(4, true, true, 2) CFG.busy.busy = false"); ok(E("at(5, true, true, 2)") is False, "nor while the game loads")
body = cut("function W.make_display(k)", "\nend\n"); ok(body.index("W.settled") < body.index('"setMaterialTexture"'), "asked before the call")
for m in re.finditer(r'^.*:call\("setMaterialTexture".*$', src, re.M):
    ok("W.settled" in src[max(0, m.start() - 2600):m.start()], "every setMaterialTexture stands behind it: " + m.group(0).strip()[:60])
# --- the body: its mesh does not come
code = cut("                if B.from_file and now - R.ready_since > R.KICK_S", "                -- (12.32) a pack body that failed before")
L = LuaRuntime(); L.execute("R = { KICK_S = 2.5, KICKS = 3, model = 'x', note = function() end, take_down = function() DOWN = (DOWN or 0) + 1 end, reset_run = function() R.ready_since, R.kicks = nil, nil end, set_status = function() end } B = { from_file = 'x' }")
L.execute("function look(now) " + code + " return 'waits' end R.ready_since = 0")
L.execute("LOG = {} for i = 0, 300 do local t = i / 10 if look(t) ~= 'waits' then LOG[#LOG + 1] = t end end")
ok(list(L.globals().LOG.values()) == [2.6, 5.1, 10.1] and L.eval("DOWN == 3 and R.ready_since == 0"), "made again after 2.5, 5 and 10 s, then no more; the 30 s count from the first one")
L.execute("R.ready_since, R.kicks, B.from_file = 0, nil, nil"); ok(L.eval("look(9)") == "waits", "a body copied from the scene: as before")
# --- the bed
L = LuaRuntime(); L.execute('''G = { BED = "c07e19_01" } CFG = { story = { running_here = {} } } N = 1 list = { call = function() return N end, get_field = function() end }
 function count() ''' + cut("        local St = CFG.story\n        local bed = St and St.running_here", "        return nil, \"the list has no count\"") + " end")
ok(L.eval("count()") == 1, "a scene is a scene"); L.execute("CFG.story.running_here.c07e19_01 = true")
ok(L.eval("count()") == 0 and L.eval("G.in_bed") is True, "lying in the bed is none, and it is known that one lies there"); L.execute("N = 2 CFG.story.running_here.c07e10_90 = true"); ok(L.eval("count()") == 1, "her scene while one lies there: a scene")
i = src.index("function CFG.tp.why_not(now)"); w = src[i:i + 3000]; ok(w.index("G" if False else "in_bed") < w.index("a cutscene or a scripted moment"), "nobody is pulled out of the bed")
ok("e.id ~= CFG.guard.BED then S.last_event_at" in src, "nor is lying down 'an event just started'")
# --- her door, the tree
L = LuaRuntime(); L.execute("CFG = { door = {}, story = { my_chapter = function() return CH end } }"); L.execute(cut("CFG.door.HERS = {", "\n\n") .split("function CFG.door.never_count")[0].split("\n-- ")[0])
L.execute("CH = 29"); ok(L.eval("CFG.door.hers('4b04f9e6-f74d-4c9e-beec0b57c4daf0a3') and not CFG.door.hers('d8500438-803b-0471-32576aaee7f4f9ec')"), "her door is each game's own in Bedroom, the dial door is not")
L.execute("CH = 5"); ok(not L.eval("CFG.door.hers('4b04f9e6-f74d-4c9e-beec0b57c4daf0a3')"), "in the main house it is shared as before")
ok('c07e19_01_pl3100 = "pl0000_Bed_Loop"' in src and "if name and not J.TWIN[name] then own" in src, "lying in the bed: the plain clip for the tree")
print("all good" if not bad else "%d FAILED" % bad); raise SystemExit(bad > 0)
