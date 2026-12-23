# (13.70) After a grab my own game did, house Jack slides back to the host's place (0.5 s at most); far away, another floor or too late: at once. The watch only writes down.
# The real code of the script under lupa: py -3.12 tools/lua_1370_jackgrab.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''NOW = 100 os = { clock = function() return NOW end } LOG = {} state = { local_pos = { x = 0, y = 0, z = 0 } } enemy = {}
function enemy_note(t) LOG[#LOG + 1] = t end
CFG = { ids = { family = function(n) return n:lower():match("^em%d+") end } }
pos = { x = 1, y = 0, z = 0 } xf = { call = function() return pos end } root = { name = "Em3000", xf = xf } d = { xf = xf }
e = { rx = 3, ry = 0, rz = 0 }
function hold(x) enemy.hold.back = nil pos.x, pos.y = 1, 0 GL = { name = "Em3000", at = NOW, quick = true, grab = "CommonTurn_EM" }
  enemy.hold.watch(root, GL, e, NOW) pos.x = x enemy.hold.watch(root, GL, e, NOW + 1) enemy.hold.ended(GL, NOW + 2) NOW = NOW + 2 end
function slide() return (enemy.hold.slide("Em3000", d, e, NOW)) end''')
L.execute(cut("\nenemy.hold = {", "\nfunction enemy.grab_text"))
L.execute("hold(1.2)")
ok("1.0 to 1.2 m from me, 1.8 to 2.0 m from the host's" in L.eval("LOG[#LOG]"), "the line of a hold: " + L.eval("LOG[#LOG]"))
ok(abs(L.eval("slide()") + 1.8) < 1e-6, "the first frame after it: he stands where the hold left him, no jump")
L.execute("NOW = NOW + 0.25"); ok(abs(L.eval("slide()") + 0.9) < 1e-6, "half way after 0.25 s")
ok(L.eval('(enemy.hold.slide("Em3100", d, e, NOW))') == 0, "another enemy is not touched")
L.execute("NOW = NOW + 0.26"); ok(L.eval("slide()") == 0 and L.eval("enemy.hold.back") is None, "0.5 s: on the host's, the slide is gone")
L.execute("hold(-9)"); ok(L.eval("slide()") == 0 and L.eval("enemy.hold.n.put_back") == 1, "12 m away: put there at once, as before")
ok(L.eval("enemy.hold.n.steps") == 1, "a big step during a hold is counted")
L.execute("hold(1.2) pos.y = 3"); ok(L.eval("slide()") == 0, "on another floor: at once")
L.execute("hold(1.2) NOW = NOW + 2"); ok(L.eval("slide()") == 0, "a scene or load of 2 s between: at once")
L.execute('n0 = #LOG d.hx, d.hz, d.moved_at = 1, 0, NOW - 0.02 enemy.hold.host_step("Em3000", d, e, NOW)')
ok(L.eval("#LOG - n0") == 1, "the host's own Jack jumps: one line")
L.execute('enemy.hold.host_step("Em3000", d, e, NOW) d.moved_at = NOW - 1 NOW = NOW + 5 enemy.hold.host_step("Em3000", d, e, NOW)')
ok(L.eval("#LOG - n0") == 1, "not a line every frame, none after a pause")
main = cut("    local GL = enemy.grab_local -- (12.126)", "        if (ev_why or solo_why) and not root.spawn")
ok(main.index("enemy.hold.ended") < main.index("enemy.grab_local, GL = nil, nil") and "enemy.hold.watch, root, GL, e, now" in main, "both are called by the joiner's enemy driver")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
