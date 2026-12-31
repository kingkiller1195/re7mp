# 13.162: my own character's body with a headset on (its hands measured, put on mine, or Ethan back), the script once a turn of the game in VR, the crash crumbs through the file that stays open.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13162.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BODY = '''SAID, PRE, POST = {}, {}, {} function say(t) SAID[#SAID + 1] = t end re = { on_pre_application_entry = function(n, f) PRE[#PRE + 1] = f end, on_application_entry = function(n, f) POST[#POST + 1] = f end }
function skel(x) local o = { j = {} } for _, n in ipairs({ "Hip", "Head", "L_Thigh", "L_Shoulder", "L_Hand", "L_Index1", "R_Hand" }) do local j = { x = x } j.call = function(s, m, v)
   if m == "get_Name" then return n elseif m == "get_Position" then return { x = s.x, y = 0, z = 0 } elseif m == "set_Position" then s.x = v.x s.set = true elseif m == "get_Rotation" then return 1 end end o.j[#o.j + 1] = j o.j[n] = j end
  o.call = function(s, m, a) if m == "get_Joints" then return s.j elseif m == "getJointByName" then return s.j[a] end end return o end
ME, IT = skel(0), skel(0) PL = { get_address = function() return 7 end, call = function() return ME end } function player_object() return PL end
CFG = { busy = {}, mold = { items = function(l) return l end }, armcut = { shrink = function(_, n) SHRUNK = n end } }
CFG.myself = { player = 7, b = { on = true, all = { { xf = IT } }, xf = IT } }
function picture() for _, f in ipairs(PRE) do f() end if ENGINE then ENGINE() end for _, f in ipairs(POST) do f() end end function pictures(n) for _ = 1, n do picture() end end'''
def body():
    L = LuaRuntime(); L.execute(BODY); L.execute("local S = CFG.myself\n" + cut("S.vr = { on = false", "function S.make(path, now)")); L.execute("S = CFG.myself S.vr.on = true S.vr.start() S.vr.start()"); return L
L = body(); L.execute("pictures(400)"); ok(L.eval("#PRE == 1 and #POST == 1 and S.vr.copy == false and S.vr.dead == false and IT.j.L_Hand.set == nil"), "its hands follow mine by themselves: nothing is written")
L = body(); L.execute("ENGINE = function() if not S.vr.copy then for _, j in ipairs(IT.j) do j.x = 0.05 end end end pictures(29) A = S.vr.copy pictures(400)")
ok(L.eval("A == false and S.vr.copy and S.vr.dead == false and IT.j.L_Hand.x == 0 and IT.j.L_Index1.x == 0 and #SAID == 1"), "5 cm off: the arms are put on mine, fingers too")
ok(L.eval("IT.j.L_Thigh.set == nil and IT.j.Head.set == nil and IT.j.Hip.set == nil and S.vr.joints == 4"), "only the arms: no legs, no head")
L = body(); L.execute("ENGINE = function() for _, j in ipairs(IT.j) do j.x = 0.05 end end pictures(4000)"); ok(L.eval("S.vr.dead and #SAID == 2"), "something puts them back each time: given up, Ethan is on again, said")
L = body(); L.execute("S.cut = true IT.j.L_Hand.x = 9 pictures(100)"); ok(L.eval("S.vr.copy") is False, "the cut hand does not count")
L = body(); L.execute("S.vr.on = false ENGINE = function() IT.j.R_Hand.x = 1 end pictures(500)"); ok(L.eval("S.vr.copy == false and S.vr.n == 0"), "no headset: not even looked at")
L = body(); L.execute("ME.j.R_Hand.call = function() error('gone') end pictures(30)"); ok(L.eval("S.vr.dead and S.vr.errors >= 20"), "errors: Ethan, no crash")
i = src.index('function S.want(now, player)'); ok('return nil, "a headset" end' not in src[i:i + 2500], "a headset alone no longer brings Ethan back")
# --- once a turn
T = '''NOW, HMD, TURN = 10, true, nil vrmod = { is_hmd_active = function() return HMD end } re = { on_pre_application_entry = function(_, f) TURN = f end } CFG = {}'''
def turn(): L = LuaRuntime(); L.execute(T); L.execute(cut("CFG.turn = { n = 0", "function CFG.turn.draw_a(now)")); L.execute("function run(n, every) local w = 0 for i = 1, n do NOW = NOW + 0.0065 if every > 0 and i % every == 0 then TURN() end if not CFG.turn.again(NOW) then w = w + 1 end end return w end"); return L
L = turn(); w = L.eval("run(1000, 2)"); ok(495 <= w <= 505, "two pictures a turn: the work is done %d times in 1000 pictures" % w)
L = turn(); L.execute("HMD = false"); ok(L.eval("run(1000, 2)") == 1000, "without a headset: every picture, as before")
L = turn(); w = L.eval("run(1000, 0)"); ok(100 <= w <= 150, "a load without turns: it goes on, %d times in 6.5 s" % w)
i = src.index("re.on_frame(function()\n    local now = os.clock()\n    if CFG.turn.again(now)"); seg = src[i:src.index("PF.finish()", i)]
ok(seg.count("CFG.turn.draw_a(now)") == 2 and seg.count("CFG.turn.draw_b(now)") == 2 and "pcall(draw_hud, now)" not in seg, "what is drawn is drawn for every picture")
a = addon.index("function V.frame()"); ok("V.turn == T.n" in addon[a:a + 700], "the add-on too")
# --- crumbs
L = LuaRuntime(); L.execute('''NOW = 5 os = { clock = function() return NOW end, time = function() return 1 end } W = {} FILES = { path = function(k) return k end, bwrite = function(n, t) W[#W + 1] = n .. ":" .. t.stage .. ":" .. t.call end } ADDED = 0
CFG = { perf = { add = function(l, d, nested) ADDED = ADDED + 1 assert(nested == true) end } } tracer = { session = 1, crumb_t = 0, crumb_n = 0 }''')
L.execute(cut("function tracer.crumb(stage, key)", "\n-- (10.18) a crumb for a call"))
L.execute("tracer.crumb('jack', 'read') tracer.crumb('clean', 'done')"); ok(L.eval("#W == 2 and W[1] == 'lastcall:jack:read' and tracer.last_stage == 'clean' and ADDED == 2"), "every crumb is written, through the open file, and timed")
raise SystemExit(1 if bad else 0)
