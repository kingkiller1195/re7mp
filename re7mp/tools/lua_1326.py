# (13.26) 4-player lobby step 2: players 3 and 4 from re7mp_peers_in.json drawn as the shaded stand-in with a name tag. The real script text: py -3.12 tools/lua_1326.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nCFG.mp = {"); j = src.index("\nfunction CFG.mp.report()", i); body = src[i:j]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''FILE, READS, BODIES, TAGS = nil, 0, {}, {} FLAG_NOPOSE = 32 FILES = { PEERS_IN_FILE = "re7mp_peers_in.json" }
CFG = { TELEPORT_DISTANCE = 15, SMOOTHING = 14, HIDE_NEAR_DISTANCE = 0.4, POSE_CROUCH = 256, POSE_GUARD = 64, POSE_HEAL = 128, tag = { NEAR_M = 3 },
  bridge = { read = function(slot, path, now) READS = READS + 1 return FILE end } }
state = { local_pos = { x = 0, y = 1.6, z = 0 }, show_body = true, hidden_until = 0 }
function has(f, b) return math.floor(f / b) % 2 == 1 end
function forward_of(q) return 0, 0, 1 end
function normalize3(x, y, z) local l = math.sqrt(x*x + y*y + z*z) if l < 1e-6 then return 0, 0, 1 end return x/l, y/l, z/l end
function compute_joints(pos, fwd, amp, phase, pz) return { pos = pos } end
function draw_body(j, fwd, cam, tint) BODIES[#BODIES + 1] = tint end
function draw_tag(pos, label, color) TAGS[#TAGS + 1] = label end
function peer(slot, name, x, seq) return { slot = slot, name = name, seq = seq, x = x, y = 1.6, z = 10, qx = 0, qy = 0, qz = 0, qw = 1, flags = 0 } end''')
L.execute(body)
L.execute("function run(a, b) for t = a, b, 0.05 do NOW = t BODIES, TAGS = {}, {} CFG.mp.frame(t, 0.05) end end")
L.execute("run(0, 10)"); ok(L.eval("READS") <= 11, "two players (no file): read at most once a second (%d reads in 10 s)" % L.eval("READS"))
L.execute('FILE = { seq = 1, peers = { peer(3, "Kai", 5, 1) } } run(10.05, 11.05)')
ok(L.eval("#BODIES") == 1 and L.eval("BODIES[1][3]") == 255, "player 3 is drawn, in blue"); ok(L.eval("TAGS[1]") == "Kai (P3)", "with the tag 'Kai (P3)'")
L.execute('FILE = { seq = 2, peers = { peer(3, "Kai", 6, 2), peer(4, "Lu", 20, 1) } } run(11.1, 11.5)')
ok(L.eval("#BODIES") == 2, "player 4 joins: two figures"); ok(abs(L.eval("CFG.mp.peers[3].render.x") - 6) < 0.3, "the figure glides to the new place")
L.execute("run(11.55, 14.5)"); ok(L.eval("#BODIES") == 2 and L.eval("BODIES[1][1]") == 150 and "(no signal)" in L.eval("TAGS[1]"), "no news for 2 s: grey, '(no signal)'")
L.execute('FILE = { seq = 3, peers = { peer(4, "Lu", 21, 2) } } run(14.55, 15)'); ok(L.eval("CFG.mp.peers[3]") is None and L.eval("#BODIES") == 1, "player 3 left the file: gone")
L.execute('local p = peer(4, "Lu", 0.1, 3) p.z = 0 FILE = { seq = 4, peers = { p } } run(15.05, 16)'); ok(L.eval("#BODIES") == 0, "right on your camera: not drawn (as the other player)")
L.execute('state.hidden_until = 100 FILE = { seq = 5, peers = { peer(4, "Lu", 9, 4) } } run(16.05, 16.5)'); ok(L.eval("#BODIES") == 0 and L.eval("#TAGS") == 0, "the wait after a new game hides them too")
L.execute('state.hidden_until = 0 FILE = { seq = 6, peers = {} } run(16.55, 17)'); ok(L.eval("next(CFG.mp.peers)") is None, "the lobby is back to two: nobody drawn")
sys.exit(bad)
