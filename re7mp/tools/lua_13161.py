# 13.161, the owner's report of 31 Dec 02:43: the garage car's place, my player in the seat, the car nobody sits in, the dead stand-in, 21's seat, answers with A and B, words in a headset.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13161.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# --- the car
CAR = '''NOW = 100 os = { clock = function() return NOW end, time = function() return 0 end }
CFG = { guard = { why = function() end }, busy = {}, flow = { flows = { [0x9fb77189] = { num = 900 } } }, save_json = function() end, jack = { s = {}, mine = function() return CFG.jack.s.path ~= nil end } }
state = { role = "join", transport = "tcp" } enemy = { mode = 3, driven = {}, remote = {}, roots = {} } tracer = { crumb = function() end } SENT, HEAR, SAID, CALLS, pstat = {}, {}, {}, {}, { hp = 1000 }
FILES = { MAP = { car_sync = { 1, 2 } } } items = { copy_over = function() end }
function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function say(t) SAID[#SAID + 1] = t end function as_text(v) return v end function peer_present() return true end
re = {} sdk = { find_type_definition = function() end, typeof = function(t) return t end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { x = x, y = y, z = z, w = w } end }
function obj(f, m) return { f = f or {}, get_type_definition = function() return { get_full_name = function() return "t" end } end, get_address = function(s) return tostring(s) end, get_field = function(s, k) return s.f[k] end,
  set_field = function(s, k, v) s.f[k] = v end, call = function(s, k, ...) k = k:match("^[%w_]+") CALLS[#CALLS + 1] = k local fn = (m or {})[k] if fn then return fn(s, ...) end end } end
ME = { x = 3, y = 0, z = 0 } function player_object() return obj() end give = { player_pose = function() return ME.x, ME.y, ME.z end }'''
MORE = '''S = CFG.carsync
function car_new(st) local C = { st = st, pos = { x = 0, y = 0, z = 0 }, live = true }
  C.fsm = obj({}, { getCurrentState = function() return C.st end, hasState = function() return true end, setCurrentState = function(_, n) C.st = n SET = (SET or "") .. n .. " " end })
  C.motion = obj({}, { getCurrentState = function() return C.mo or "Loop" end, setCurrentState = function(_, n) C.mo = n end })
  C.go = obj({}, { get_UpdateSelf = function() if not C.live then error("gone") end return true end, get_Name = function() return "sm9104" end })
  C.xf = obj({}, { get_Position = function() return C.pos end, get_Rotation = function() return { x = 0, y = 0, z = 0, w = 1 } end, set_Position = function(_, p) C.pos = p end })
  C.kids, C.tyres, C.comp = { GetInto = obj() }, {}, obj({ IsEnemyDriving = false }) return C end
S.find = function() return NEXT end S.flags_tick = function() end S.recheck = function() return false end
function go(s, f) local till = NOW + s while NOW < till - 1e-6 do NOW = NOW + 0.05 if f then f() end S.frame(NOW, 0.05) S.tick_render() end end
T = 0 function line(st, x, fl) T = T + 0.05 S.on_payload(string.format("T%.3f;#car,%.3f,0,0,0,0,0,1,5.0,0,0,0,%d,%s,Loop,0,0.0,-", T, x, fl or 0, st), NOW, NOW) end
function hear(st, seq) S.receive("c|" .. st .. "|" .. seq) end'''
def car():
    L = LuaRuntime(); L.execute(CAR); L.execute(cut("enemy.tl = { off = nil", "\nfunction enemy.tl.clock")); L.execute(cut("function enemy.tl.sample(e, rt)", "\nfunction enemy.tl.report"))
    L.execute(cut("CFG.carsync = {\n    MSG = 19", "\n-- At the start: a cutscene that was being played for the other player")); L.execute(MORE)
    L.execute("CFG.anchor = nil S.car = car_new('WaitPlayerGetInto')"); return L
def said(L, t): return any(t in v for v in L.eval("SAID").values())
L = car(); L.execute("hear('PlayerGetInto', 1) go(1, function() line('PlayerGetInto', 0) end) X = 0 go(4, function() X = X + 0.05 line('PlayerDriving', X, 64) end)")
ok(L.eval("S.puppet ~= nil and S.car.pos.x > 3.4 and S.car.pos.x <= 4.01"), "they drive 4 m: my car is where theirs is (%.2f m)" % L.eval("S.car.pos.x"))
ok(L.eval("type(S.push)") == "function", "and the function that stores their places is still there after the shove's tick")
L = car(); L.execute("hear('PlayerGetInto', 1) S.rs.phase = 'stand_in' S.rs.fired_at = NOW S.car.st = 'PlayerGetInto' CFG.jack.s.path = 'Animation/SetModel/sm9104/motlist/sm9104_Garage.motlist' go(0.5, function() line('PlayerGetInto', 0) end)")
ok(L.eval("S.rs.phase == 'put_out' and S.car.st == 'PlayerGetOut' and S.puppet == nil"), "my own player in the seat although they drive: on the way out at once")
L.execute("CFG.jack.s.path = nil S.car.st = 'WaitPlayerGetInto' go(1, function() line('WaitEnemyGetPlayerOut', 0) end)")
ok(L.eval("S.rs.phase == 'bystander' and S.puppet ~= nil and S.n.put_out == 1"), "out: I watch, my car follows theirs again")
L = car(); L.execute("hear('PlayerGetInto', 1) S.rs.phase = 'stand_in' S.rs.fired_at = NOW S.car.st = 'WaitEnemyGetPlayerOut' go(2, function() line('WaitEnemyGetPlayerOut', 0) end) S.receive('x|left') go(2)")
ok(L.eval("S.claim == nil and S.car.st == 'ActivateGetInto' and S.n.freed == 1"), "they got out again and the ride is over: my car can be got into")
L.execute("S.car.st = 'WaitPlayerGetInto' hear('PlayerGetInto', 1)"); ok(L.eval("S.claim == nil"), "a late word of the old ride: nothing")
L.execute("hear('PlayerGetInto', 2)"); ok(L.eval("S.claim ~= nil and S.claim.by == 'peer'"), "they get in anew: heard at once")
L = car(); L.execute("S.car.st = 'WaitEnemyGetPlayerOut' ME.x = 6 go(1)"); ok(L.eval("S.claim == nil"), "a car in a seat's step with nobody in it: no claim")
L.execute("go(1.5)"); ok(L.eval("S.car.st == 'ActivateGetInto' and S.claim == nil"), "and it is free again")
L = car(); L.execute("S.car.st = 'WaitEnemyGetPlayerOut' ME.x = 0.4 go(1)"); ok(L.eval("S.claim ~= nil and S.claim.by == 'me'"), "I do sit in it: mine")
L = car(); L.execute("S.car.st = 'PlayerGetInto' go(1)"); ok(L.eval("S.claim.by == 'me'"), "I get in: claimed as before")
L.execute("S.car.st = 'PlayerGetOut' go(1) S.car.st = 'ActivateGetInto' go(0.2) S.car.st = 'WaitPlayerGetInto' go(3.5)"); ok(L.eval("S.claim.ended_at ~= nil"), "out by myself: the ride is over 3 s later, not 10")
L = car(); L.execute("S.car.st = 'PlayerGetInto' go(1) S.car.st = 'WaitPlayerGetInto' go(5)"); ok(L.eval("S.claim.ended_at == nil"), "pulled out by Jack: 10 s as before")
L = car(); L.execute("hear('PlayerGetInto', 1) go(1, function() line('PlayerDriving', 1, 64) end) OLD = S.car OLD.live = false NEXT = car_new('WaitPlayerGetInto') go(3, function() line('PlayerDriving', 2, 64) end)")
ok(L.eval("S.car ~= OLD and S.puppet ~= nil and math.abs(S.car.pos.x - 2) < 0.1 and S.claim ~= nil"), "the car is taken away in the middle: the one that is there now follows")
ok(not said(L, "script error"), "no script error in any of it")

# --- the stand-in
L = LuaRuntime(); L.execute('''GONE, BACK, SAID = 0, 0, {} function say(t) SAID[#SAID + 1] = t end tracer = { crumb_idle = function() end } sdk = { typeof = function(t) return t end }
 LIVE = true A = { n = {}, made = 3, phase = "ready", WALK_VISITS = 9, HAND_JOINTS = {}, go = { call = function() if not LIVE then error("InvalidOperationException") end return true end } }
 function A.ready() return A.phase == "ready" and A.go ~= nil end function A.forget(w, t) FORGOT, TOUCH = w, t A.go, A.phase = nil, "waiting" end''')
L.execute(cut("function A.there()", "function A.retarget(c, key, near)"))
ok(L.eval("A.there()") is True, "it lives")
L.execute("LIVE = false A.gone('now')"); ok(L.eval("A.ready() == false and TOUCH == true and A.made == 2"), "it is gone: forgotten, its parts given back, a new one may be made")
i = src.index("function A.retarget(c, key, near)"); seg = src[i:i + 400]; ok("A.there()" in seg, "asked before anything is pointed at it")

# --- 21: the guard for hung scenes
i = src.index("local stuck = pp.gea ~= nil"); seg = src[i:i + 900]; ok(seg.index("CFG.tp.seated()") < seg.index("U.last_fight(pp.gea)"), "at the table the guard does not count")

# --- the questions
L = LuaRuntime(); L.execute('''NOW, DOWN = 0, 0 os = { clock = function() return NOW end } CFG = {}
 local function static(v) return { get_data = function() return v end } end
 sdk = { find_type_definition = function() return { get_field = function(_, n) return static(n == "RDown" and 4096 or 8192) end } end,
  get_managed_singleton = function() return { call = function() return { get_field = function() return { call = function() return DOWN end } end } end } end }''')
L.execute(cut("CFG.ask = {", "function CFG.tapejoin.note(text)"))
L.execute("function hold(b, s, only) DOWN = b local r for _ = 1, math.floor(s / 0.05 + 0.5) do NOW = NOW + 0.05 local w = CFG.ask.take('q', NOW, only) if w ~= nil then assert(r == nil) r = w end end return r end")
ok(L.eval("hold(4096, 2)") is None, "A was down when the question came: no answer")
ok(L.eval("hold(0, 0.2) == nil and hold(4096, 0.3) == nil and hold(0, 0.2) == nil"), "a tap is no answer")
ok(L.eval("hold(4096, 3)") is True and L.eval("CFG.ask.n.yes") == 1, "A held: yes, once")
L.execute("hold(0, 0.2)"); ok(L.eval("hold(8192, 1)") is False, "B held: no"); L.execute("hold(0, 0.2)"); ok(L.eval("hold(12288, 1)") is None, "both: nothing")
L.execute("hold(0, 0.2)"); ok(L.eval("hold(8192, 1, true)") is None, "where only a yes is asked for, B does nothing")
L.execute("CFG.vr = { ab = function() return true, true, false end } DOWN = 0 NOW = NOW + 1 CFG.ask.take('v', NOW) CFG.vr.ab = function() return true, false, false end NOW = NOW + 0.05 CFG.ask.take('v', NOW) CFG.vr.ab = function() return true, true, false end")
L.execute("R = nil for _ = 1, 20 do NOW = NOW + 0.05 local w = CFG.ask.take('v', NOW) if w ~= nil then R = w end end"); ok(L.eval("R") is True, "a headset: its own A")

# --- words in the headset
a = addon.index("function V.ab()"); b = addon.index("-- (13.164, 31 Dec, the owner: \"the teleport")
L = LuaRuntime(); L.execute('''NOW, HMD, TOLD, BUZZ = 0, true, {}, 0 os = { clock = function() return NOW end } CFG = { ids = { label = function(n) return n == "Em3000" and "Jack" or n end } }
 V = { n = {}, s = { q = {} }, headset = function() return HMD end, tell = function(t) TOLD[#TOLD + 1] = t end, signal = function() BUZZ = BUZZ + 1 end }''')
L.execute(addon[a:b])
L.execute("for i = 30, 1, -1 do for _ = 1, 10 do NOW = NOW + 0.1 V.asked('Bob put a tape in the video deck (21). Join them?   Y or hold A = yes   N or hold B = no   (' .. i .. ' s)') end end")
ok(L.eval("#TOLD") == 1 and L.eval("TOLD[1]") == "Bob put a tape in the video deck (21). Join them? Hold A = yes, hold B = no" and L.eval("BUZZ") == 1, "a question of 30 s: said once: " + str(L.eval("TOLD[1]")))
L.execute("V.asked('Joining the tape...')"); ok(L.eval("#TOLD") == 1, "what is no question is not said")
L.execute("TOLD = {} for hp = 1000, 0, -1 do NOW = NOW + 0.1 V.boss_words({ { name = 'Em3000', hp = hp, max = 1000 } }, NOW) end"); n = L.eval("#TOLD")
ok(8 <= n <= 12 and L.eval("TOLD[1]") == "Jack  [||||||||||]  100%", "a boss from full to dead in 100 s: %d lines, the first: %s, the last: %s" % (n, L.eval("TOLD[1]"), L.eval("TOLD[#TOLD]")))
L.execute("HMD = false TOLD = {} V.boss_words({ { name = 'Em9', hp = 5, max = 10 } }, NOW + 60)"); ok(L.eval("#TOLD") == 0, "no headset: no words")
raise SystemExit(1 if bad else 0)
