# (13.55) A VR player's real hands on their body in the other game: the sending side (addons/vr.lua) and the receiving side (CFG.vrhands in re7mp.lua), both real, with made-up bodies whose
# joints hang on each other like the game's. Also: which moment of the frame is read, the left hand's calls, the black moment, the flying camera with a headset, and that a game without a VR
# player is untouched: py -3.12 tools/lua_1355_vr.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
module = cut("\nCFG.vrhands = { on = true, MSG = 65", "\nnet_on(VH.MSG, function(p)") + "\nnet_on(VH.MSG, function(p) VH.receive(tostring(p), os.clock()) end)\nend\n"
cam_tick = cut("\nfunction CFG.dw.cam_tick(now, from_phase)", "\nfunction CFG.dw.register()")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

L = LuaRuntime()
L.execute(r'''NOW = 100 PEER = true CALLS = 0 CHAT = {} SAID = {} PRE = {} POST = {} FRAMES = {} H = {} BUZZ = {} PINGS = 0 GOES = {} FADES = {} RECENTERED = 0 ANSWERS = {} FLAGS = 0 FADE_STATE = 0
os = { clock = function() return NOW end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
local function mul(a, b) return { w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
    y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w } end
qmul = mul
function qinv(q) return { x = -q.x, y = -q.y, z = -q.z, w = q.w } end
function axis(x, y, z, deg) local l, h = math.sqrt(x * x + y * y + z * z), math.rad(deg) / 2 local s = math.sin(h) / l return { x = x * s, y = y * s, z = z * s, w = math.cos(h) } end
function turn(q, v) local t = mul(mul(q, { x = v[1], y = v[2], z = v[3], w = 0 }), qinv(q)) return { t.x, t.y, t.z } end
function deg_between(a, b) return math.deg(2 * math.acos(math.min(1, math.abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)))) end
-- a body: root > Hip > Waist > Stomach > Chest > Neck > Head and the two arms. local turns, rest turns, the world by multiplying down
PARENT = { Hip = "root", Waist = "Hip", Stomach = "Waist", Chest = "Stomach", Neck = "Chest", Head = "Neck", L_Shoulder = "Chest", L_UpperArm = "L_Shoulder", L_Forearm = "L_UpperArm", L_Hand = "L_Forearm",
    R_Shoulder = "Chest", R_UpperArm = "R_Shoulder", R_Forearm = "R_UpperArm", R_Hand = "R_Forearm", L_Thigh = "Hip" }
local n = 0
function body(yaw, scale)
    n = n + 1000
    local B = { q = axis(0, 1, 0, yaw), j = {}, pos = {} }
    local function call(self, name, ...) CALLS = CALLS + 1 local f = self.m[name] if not f then error("no method " .. name) end return f(...) end
    local k = 0
    for nm, par in pairs(PARENT) do
        k = k + 1
        local J = { l = axis(k % 3 + 1, k % 5 - 2, k % 7 - 3, 5 + (k * 37) % 50), rest = axis(1, k % 2, 0.3, (k * 13) % 25), call = call, name = nm }
        J.m = { get_LocalRotation = function() return { x = J.l.x, y = J.l.y, z = J.l.z, w = J.l.w } end, set_LocalRotation = function(q) J.l = { x = q.x, y = q.y, z = q.z, w = q.w } J.writes = (J.writes or 0) + 1 end,
            get_BaseLocalRotation = function() return J.rest end, get_Name = function() return nm end, get_Parent = function() return B.j[par] end,
            get_Rotation = function() local p = B.j[par] return mul(p and p.m.get_Rotation() or B.q, J.l) end,
            get_Position = function() if B.where then return B.where(nm) end return { x = 0, y = 1, z = 0 } end }
        B.j[nm] = J
    end
    B.xf = { call = call, get_address = function() return n end, m = { getJointByName = function(nm) return B.j[nm] end, get_Rotation = function() return B.q end, get_Position = function() return { x = 0, y = 0, z = 0 } end } }
    B.go = { id = n }
    B.xf.m.get_Joints = function() local l = {} for _, nm in ipairs({ "R_Forearm", "R_ForearmTwist", "R_Wep", "L_Thigh" }) do l[#l + 1] = B.j[nm] or { call = function(_, w) if w == "get_Name" then return nm end return B.j.R_Hand end } end return l end
    return B
end
function rest_head(B) local acc = nil for _, nm in ipairs({ "Hip", "Waist", "Stomach", "Chest", "Neck", "Head" }) do acc = acc and mul(acc, B.j[nm].rest) or B.j[nm].rest end return acc end
ME, THEM = body(30), body(-100)          -- ME = the VR player's own Ethan; THEM = the stand-in in the other game (another turn, another animation)
ANIM = {}
function animate(B) for nm, J in pairs(B.j) do J.l = { x = ANIM[nm].x, y = ANIM[nm].y, z = ANIM[nm].z, w = ANIM[nm].w } end end
for nm in pairs(PARENT) do ANIM[nm] = axis(1, 2, #nm % 4, 12 + #nm * 3) end
animate(THEM)
for nm, J in pairs(ME.j) do if nm == "Neck" or nm == "Head" or nm == "Hip" or nm == "Waist" or nm == "Stomach" or nm == "Chest" then J.l = J.rest end end
re = { on_frame = function(f) FRAMES[#FRAMES + 1] = f end, on_application_entry = function(nm, f) POST[nm] = f end, on_pre_application_entry = function(nm, f) PRE[nm] = f end }
HMD, CTRL, GRIP_L, TRIG_L, UP = true, true, false, false, false
CAM = { q = qmul(axis(0, 1, 0, 30 + 40), qmul(axis(1, 0, 0, 20), axis(0, 1, 0, 180))) } -- the headset looks 40 degrees to one side of the body and 20 up or down
CAMXF = { call = function(self, nm) if nm == "get_Rotation" then return CAM.q end error(nm) end }
sdk = { get_primary_camera = function() return { call = function() return { call = function() return CAMXF end } end } end, find_type_definition = function() return { get_method = function() return nil end } end, hook = function() end }
re8vr = { transform = ME.xf, weapon = nil, is_in_cutscene = false, can_use_hands = true, has_vehicle = false, last_left_hand_position = { x = -0.3, y = 1.2, z = 0.4 }, last_right_hand_position = { x = 0.3, y = 1.2, z = 0.4 } }
vrmod = { is_hmd_active = function() return HMD end, is_using_controllers = function() return CTRL end, get_action_grip = function() return "g" end, get_action_trigger = function() return "t" end,
    get_left_joystick = function() return "L" end, get_right_joystick = function() return "R" end, is_action_active = function(self, a, s) return s == "L" and ((a == "g" and GRIP_L) or (a == "t" and TRIG_L)) or false end,
    trigger_haptic_vibration = function(self, a, b, c, d, src) BUZZ[#BUZZ + 1] = src end, recenter_view = function() RECENTERED = RECENTERED + 1 end, get_controllers = function() return { 1, 2 } end,
    get_position = function(self, i) return i == 0 and { x = 0, y = 1.7, z = 0 } or { x = (i == 1 and -0.3 or 0.3) + NOW * 1e-7, y = (i == 1 and UP) and 1.95 or 1.2, z = 0.4 } end,
    get_left_stick_axis = function() return STICK or { x = 0, y = 0 } end, get_right_stick_axis = function() return { x = 0, y = 0 } end, is_openxr_loaded = function() return true end }
draw = { text = function() end, world_to_screen = function() end }
state = { local_pos = { x = 0, y = 1.6, z = 0 }, remote = { pos = { x = 1, y = 1.6, z = 0 } }, remote_name = "B", speed = 0 }
pstat = { downed = false, remote = { downed = false, dead = false, at = 100 }, send_event = function() end }
FLAG_NOPOSE = 32
function has(f, b) return math.floor(f / b) % 2 == 1 end
function remote_flags_now() return FLAGS end
netmsg = { outbox = {}, next_id = 0 }
function net_send(k, p) assert(#p <= 180) netmsg.next_id = netmsg.next_id + 1 netmsg.outbox[#netmsg.outbox + 1] = { id = netmsg.next_id, k = k, p = p } LAST = { k = k, p = p } NSENT = (NSENT or 0) + 1 end
function net_on(k, f) H[k] = f end
function say(t) SAID[#SAID + 1] = t end
function peer_present() return PEER end
CFG = { mold = { items = function(l) return l end }, POSE_SCENE = 32768, POSE_BUSY = 16384, busy = { busy = false }, dw = { dead = false, go_to_friend = function() GOES[#GOES + 1] = "camera" end }, jack = { s = {}, active = function() return JACK == true end }, gmot = {},
    anchor = { mirror_active = function() return MIRROR == true end }, body = { go = THEM.go, xf = THEM.xf }, mbank = {}, team = { list = {} }, mp = { lobby4 = function() return false end }, menu = { open = false },
    tp = { go = function(now, via) GOES[#GOES + 1] = via end }, tapejoin = { quiet = function() return true end, answer = function(yes) ANSWERS[#ANSWERS + 1] = yes CFG.tapejoin.incoming = nil end },
    fade = { comp = { call = function(self, nm) if nm == "get_FadeState" then return FADE_STATE end FADES[#FADES + 1] = nm if nm == "requestForceFadeOut" then FADE_STATE = 1 else FADE_STATE = STUCK and 1 or 0 end end },
        read_state = function() return FADE_STATE end } }
api = { CFG = CFG, chat_add = function(w, t) CHAT[#CHAT + 1] = t end, enemy = {}, net_send = net_send, net_on = net_on, peer_present = peer_present, player_object = function() return nil end, pstat = pstat, say = say, state = state,
    tracer = { crumb = function() end }, pings = { by_mode = function() PINGS = PINGS + 1 end } }
function frame(dt, moving) -- one picture of the VR player's game
    NOW = NOW + dt
    for _, nm in ipairs({ "LateUpdateBehavior", "PrepareRendering", "LockScene", "BeginRendering" }) do MOMENT = nm if POST[nm] then POST[nm]() end end
    MOMENT = "frame" for _, f in ipairs(FRAMES) do f() end
end
function their_frame(dt) NOW = NOW + dt if not FROZEN then animate(THEM) end if PRE.PrepareRendering then PRE.PrepareRendering() end end -- one picture of the flat player's game: the animation, then ours
function rel(B, nm) return qmul(qinv(B.q), B.j[nm].m.get_Rotation()) end -- a joint as seen from its player object
''')
L.execute(module)
g = L.globals()
VH = g.CFG.vrhands

# ---- packing
worst = L.execute(r'''local VH, worst = CFG.vrhands, 0 math.randomseed(7)
for _ = 1, 4000 do
    local q = VH.norm({ x = math.random() - 0.5, y = math.random() - 0.5, z = math.random() - 0.5, w = math.random() - 0.5 })
    if q then worst = math.max(worst, VH.angle(q, VH.q_unpack(VH.q_pack(q), 1))) end
end
for _, q in ipairs({ { x = 0, y = 0, z = 0, w = 1 }, { x = 0, y = -1, z = 0, w = 0 }, { x = 0.5, y = 0.5, z = 0.5, w = 0.5 }, { x = 0.70710678, y = 0, z = -0.70710678, w = 0 } }) do worst = math.max(worst, VH.angle(q, VH.q_unpack(VH.q_pack(q), 1))) end
return worst''')
ok(worst < 0.2, f"4000 turns packed into 6 characters and back: at most {worst:.3f} degrees off")
r = L.execute(r'''local VH, l = CFG.vrhands, {} for i = 1, 11 do l[i] = axis(i, 1, 2, i * 15) end
local s = VH.pack(4095, true, -1.0, l) local m = VH.unpack(s)
return #s, m.seq, m.head, math.abs(math.sin(m.yaw + 1.0)), s:find("[^%w%-_]") == nil, VH.pack(1, true, 0, { l[1] }) == nil, VH.pack(1, true, 0, { { x = 0/0, y = 0, z = 0, w = 1 } }) == nil''')
ok(r[0] == 72 and r[1] == 4095 and r[2] is True and r[3] < 0.002 and r[4] and r[5] and r[6], "a message is 72 plain characters; number, head flag and facing come back; missing or broken turns are refused")

# ---- a game without a VR player
ok(len(list(g.PRE.keys())) == 0 and VH.report().shown_now is False, "no VR player: nothing hangs on PrepareRendering")
c0 = g.CALLS
L.execute("for _ = 1, 100 do their_frame(0.016) end")
ok(g.CALLS == c0 and L.execute("return CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 }) == false and CFG.vrhands.body_yaw(NOW) == nil"), "no VR player: not one game call, no slide, no other facing")
hooks = src.count("CFG.vrhands and CFG.vrhands.msg")
ok(hooks == 4, "the four places (13.60: also kneeling and F4) ask CFG.vrhands only after a first message")

# ---- the sender: which moment
L.execute(r'''OFF = { LateUpdateBehavior = 0.30, PrepareRendering = 0.25, LockScene = 0.01, BeginRendering = 0.012, frame = 0.4 }
ME.where = function(nm) local s = nm == "L_Hand" and -0.3 or 0.3 return { x = s, y = 1.2 + OFF[MOMENT], z = 0.4 } end''')
L.execute(addon)(g.api)
V = g.CFG.vr
L.execute("HMD = false for _ = 1, 20 do frame(0.011) end")
ok(g.NSENT is None and g.POST["LockScene"] is None, "the add-on without a headset: nothing sent, no other moment asked for")
L.execute("HMD = true for _ = 1, 100 do frame(0.011) end")
ok(V.m.best == "LockScene" and V.m.changed == 1 and V.m.compare == "checked", "the moment with the smallest error is found by itself (LockScene here, 1 cm, instead of 25 cm)")
L.execute("OFF.LockScene, OFF.PrepareRendering, OFF.BeginRendering = 0.02, 0.012, 0.012 for _ = 1, 1000 do frame(0.011) end")
ok(V.m.best == "LockScene" and V.m.windows >= 2, "a moment within 2 cm of the best is kept (no flapping), and it is measured again and again")
L.execute("n0 = CFG.vrhands.n.sent t0 = NOW for _ = 1, 270 do frame(0.011) ME.j.R_Hand.l = axis(1, 1, 0, NOW * 50) end rate = (CFG.vrhands.n.sent - n0) / (NOW - t0)")
ok(11 <= g.rate <= 15.5, f"moving hands go out {g.rate:.1f} times a second")
L.execute("n0 = CFG.vrhands.n.sent t0 = NOW for _ = 1, 270 do frame(0.011) end rate = (CFG.vrhands.n.sent - n0) / (NOW - t0)")
ok(4 <= g.rate <= 6, f"still hands only {g.rate:.1f} times a second")
ok(L.execute("local k = 0 for _, m in ipairs(netmsg.outbox) do if m.k == 65 then k = k + 1 end end return k") == 1, "only the newest hand message waits in the outbox")
L.execute("for _, nm in ipairs(V_ORDER or CFG.vr.m.ORDER) do OFF[nm] = 0.6 end for _ = 1, 1200 do frame(0.011) end")
ok(V.m.far is not None and g.LAST.p == "0" and "not on the controllers" in V.p.why, "hands that are 60 cm off at every moment are not sent (a stop is sent once)")
L.execute("OFF.PrepareRendering, OFF.LockScene = 0.001, 0.02 for _ = 1, 1200 do frame(0.011) end")
ok(V.m.far is None and V.m.best == "LockScene" or V.m.best == "PrepareRendering", "...and are again when they are back")
for what, on, off in (("a cutscene (REFramework's word)", "re8vr.is_in_cutscene = true", "re8vr.is_in_cutscene = false"), ("REFramework not using the hands", "re8vr.can_use_hands = false", "re8vr.can_use_hands = true"),
                      ("a scripted move of mine", "CFG.jack.s.path = 'x'", "CFG.jack.s.path = nil"), ("being down", "pstat.downed = true", "pstat.downed = false"), ("being dead", "CFG.dw.dead = true", "CFG.dw.dead = false"),
                      ("the controllers asleep", "CTRL = false", "CTRL = true")):
    L.execute(on + " LAST = nil s0 = CFG.vrhands.n.sent for _ = 1, 30 do frame(0.011) end s1 = CFG.vrhands.n.sent stop = CFG.vr.p.on == false")
    good = g.stop and g.s0 == g.s1
    L.execute(off + " for _ = 1, 30 do frame(0.011) end")
    ok(good and V.p.on is True, "the sender stops for " + what + " and goes on after it")

# ---- the receiver: the same hands on the other body
L.execute("for _ = 1, 20 do frame(0.011) end MSG = nil for _ = 1, 30 do frame(0.011) if LAST and LAST.k == 65 and LAST.p ~= '0' then MSG = LAST.p end end H[65](MSG)")
ok(g.PRE["PrepareRendering"] is not None, "the first message brings the writing in")
L.execute("their_frame(0.016)")
ok(VH.rig.R_Wep_hangs_on == "R_Hand" and list(VH.rig.others.values()) == ["R_ForearmTwist"], "the report says whether the gun's joint hangs on the hand and which helper joints the arms have")
L.execute("CFG.vrhands.w, CFG.vrhands.cur = 0, nil w = {} for i = 1, 40 do H[65](CFG.vrhands.VER .. CFG.vrhands.put(1000 + i, 2) .. MSG:sub(4)) their_frame(0.016) w[i] = CFG.vrhands.w end")
ok(0 < g.w[1] < 0.3 and g.w[8] < 0.65 and g.w[20] == 1, "blended in over a quarter of a second, not at once")
errs = L.execute("local t = {} for _, nm in ipairs(CFG.vrhands.NAMES) do if nm ~= 'Neck' and nm ~= 'Head' then t[#t + 1] = deg_between(rel(ME, nm), rel(THEM, nm)) end end return math.max(table.unpack(t))")
ok(errs < 0.8, f"chest, arms and hands point the same way as seen from each body, though the animations below differ: at most {errs:.2f} degrees off")
ok(L.execute("return deg_between(THEM.j.Hip.l, ANIM.Hip) < 0.001 and deg_between(THEM.j.L_Thigh.l, ANIM.L_Thigh) < 0.001 and THEM.j.Stomach.writes == nil and THEM.j.Hip.writes == nil"), "hips, waist and legs are never written")
looks = L.execute(r'''-- where the stand-in's face points, as seen from its body, against where the headset looks as seen from mine (the face = the rest pose's +Z)
local face = qmul(rel(THEM, "Head"), qinv(rest_head(ME))) local a = turn(face, { 0, 0, 1 }) local c = turn(qmul(qinv(ME.q), CAM.q), { 0, 0, -1 })
return math.deg(math.acos(math.min(1, a[1] * c[1] + a[2] * c[2] + a[3] * c[3])))''')
ok(looks < 1.0, f"the stand-in's head looks where the headset does: {looks:.2f} degrees off")
ok(L.execute("return deg_between(axis(0, 1, 0, 30), axis(0, 1, 0, math.deg(CFG.vrhands.body_yaw(NOW)))) < 0.2"), "the body's own facing is told apart from the head's (for players 3 and 4)")
c = L.execute("local n = 0 for i = 1, 20 do H[65](CFG.vrhands.VER .. CFG.vrhands.put(1100 + i, 2) .. MSG:sub(4)) local c = CALLS their_frame(0.016) n = CALLS - c end return n")
ok(c <= 26, f"{c} game calls a frame while hands are shown")

keep = "for i = 1, %d do SEQ = (SEQ or 1200) + 1 H[65](CFG.vrhands.VER .. CFG.vrhands.put(SEQ %% 4096, 2) .. MSG:sub(4)) their_frame(0.016) end "
back = "local m = 0 for nm in pairs(PARENT) do m = math.max(m, deg_between(THEM.j[nm].l, ANIM[nm])) end return m"
for what, on, off in (("their scripted move", "JACK = true", "JACK = false"), ("a grab", "CFG.gmot.grabbed = {}", "CFG.gmot.grabbed = nil"), ("crawling", "CFG.gmot.crawl_h = 0.4", "CFG.gmot.crawl_h = nil"),
                      ("their cutscene", "FLAGS = 32768", "FLAGS = 0"), ("being down", "pstat.remote.downed = true", "pstat.remote.downed = false"), ("being dead", "pstat.remote.dead = true", "pstat.remote.dead = false"),
                      ("an interaction on the stand-in", "MIRROR = true", "MIRROR = false")):
    L.execute(keep % 30 + on + " " + keep % 5 + " half = CFG.vrhands.w " + keep % 15)
    away = L.execute(back)
    ok(0 < g.half < 1 and VH.w == 0 and away < 0.001, "the animation gets everything back, blended, for " + what)
    L.execute(off)
L.execute(keep % 30 + "full = CFG.vrhands.w for _ = 1, 25 do their_frame(0.016) end early = CFG.vrhands.w for _ = 1, 25 do their_frame(0.016) end")
ok(g.full == 1 and g.early == 1 and VH.w == 0 and L.execute(back) < 0.001, "the messages stop: held for half a second, then the animation again")
L.execute(keep % 30 + "H[65]('0') for _ = 1, 20 do their_frame(0.016) end")
ok(VH.w == 0 and VH.n.heard_stop == 1, "a stop message lets go at once")
L.execute(keep % 30 + "FROZEN = true " + keep % 10 + "H[65]('0') for _ = 1, 20 do their_frame(0.016) end FROZEN = false")
ok(L.execute(back) < 0.001 and VH.n.put_back > 0, "joints the animation did not pose again are put back by us")
L.execute("h = CFG.vrhands.n.heard H[65]('2' .. MSG:sub(2)) H[65]('1abc') H[65]('1' .. ('!'):rep(71)) H[65]('') h2 = CFG.vrhands.n.heard")
ok(g.h == g.h2 and VH.n.other_version >= 1 and VH.n.bad >= 2, "another version and broken messages are dropped")
L.execute(keep % 3 + "o = CFG.vrhands.n.old H[65](CFG.vrhands.VER .. CFG.vrhands.put((SEQ - 5) % 4096, 2) .. MSG:sub(4)) o2 = CFG.vrhands.n.old")
ok(g.o2 == g.o + 1, "an old one overtaken by a newer one is dropped")
L.execute(keep % 20 + "CFG.busy.busy = true c = CALLS " + keep % 5 + "quiet = CALLS == c CFG.busy.busy = false")
ok(g.quiet and VH.w == 0, "while my game loads no joint is touched")
L.execute("handlers = { [16] = function() end } local f = handlers[65] older = f == nil")
ok(g.older and "local handler = netmsg.handlers[m.k]\n        if handler then" in src, "an older script has no handler for 65 and passes over it")
import re
kinds = lambda name: [int(x) for x in re.search(r"^    " + name + r" = \{([^}]*)\}", src, re.M).group(1).replace(" ", "").split(",") if x.isdigit()]
ok(65 in kinds("all") and 65 in kinds("once"), "routes: the host's hands go to everyone, sent once") # (13.98: the lists grow, only 65 is asked for)

# ---- room-scale walking
L.execute(keep % 2 + "state.speed = 0.8 a = CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 }) " + keep % 20 + "b = CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 }) c = CFG.vrhands.sliding(NOW, { bank = 0, motion = 1 }) d = CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 }) "
          + keep % 20 + "d2 = CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 }) state.speed = 0.1 e = CFG.vrhands.sliding(NOW, { bank = 0, motion = 0 })")
ok(g.a is False and g.b is True and g.c is False and g.d2 is True and g.e is False, "walking about the room while their clip is Idle: the walk is picked after 0.25 s, not for another clip, over when they stand")

# ---- the left hand's calls
L.execute("function hold(n) for _ = 1, n do frame(0.02) end end GRIP_L = true hold(40) TRIG_L = true hold(5) TRIG_L = false hold(5)")
ok(g.PINGS == 0, "left grip and trigger with the hand down: nothing")
L.execute("UP = true hold(30) TRIG_L = true hold(5) TRIG_L = false hold(5)")
ok(g.PINGS == 1 and len(g.GOES) == 0, "left hand over the head, grip, a short trigger: F9's ping")
L.execute("TRIG_L = true hold(120) TRIG_L = false hold(5)")
ok(len(g.GOES) == 1 and g.GOES[1] == "VR" and g.PINGS == 1, "the trigger held 2 s: go to them, once, and no ping when it is let go")
L.execute("UP = false hold(5) TRIG_L = true UP = true hold(150) TRIG_L = false hold(5)")
ok(len(g.GOES) == 1 and g.PINGS == 1, "a trigger already pulled when the hand goes up is no call")
L.execute("CFG.tapejoin.incoming = {} hold(3) TRIG_L = true hold(5) TRIG_L = false hold(5) CFG.tapejoin.incoming = {} TRIG_L = true hold(110) TRIG_L = false hold(5)")
ok(len(g.ANSWERS) == 2 and g.ANSWERS[1] is True and g.ANSWERS[2] is False and g.PINGS == 1, "the tape question: short = yes, held = no")
L.execute("CFG.menu.open = true hold(30) TRIG_L = true hold(5) TRIG_L = false hold(5) CFG.menu.open = false")
ok(g.PINGS == 1, "in a menu (where the left trigger turns pages) nothing")
L.execute("CFG.dw.dead = true hold(30) TRIG_L = true hold(5) TRIG_L = false hold(5) CFG.dw.dead = false UP = false GRIP_L = false hold(5)")
ok(g.GOES[len(g.GOES)] == "camera", "watching after a death: the camera to them")

# ---- the black moment
L.execute("P = { call = function() return { call = function() return { x = 0, y = 0, z = 0 } end } end } CFG.vr.before_move(P, 1, 0, 0) small = #FADES CFG.vr.before_move(P, 10, 0, 0) one = #FADES CFG.vr.before_move(P, 30, 0, 0)")
ok(g.small == 0 and g.one == 1 and len(g.FADES) == 1 and g.FADES[1] == "requestForceFadeOut" and g.RECENTERED == 1, "a move of 10 m: black at once and centred again; a small one not; not twice in 2 s")
L.execute("hold(60)")
ok(list(g.FADES.values()) == ["requestForceFadeOut", "requestFadeIn"] and g.FADE_STATE == 0 and V.b.at is None and V.n.blink_seen == 1, "0.15 s later the picture comes back")
L.execute("STUCK = true hold(100) CFG.vr.before_move(P, 10, 0, 0) hold(100) STUCK = false hold(60)")
ok(g.FADE_STATE == 0 and V.b.at is None and list(g.FADES.values()).count("requestFadeIn") >= 4, "a picture that stays black is asked back until it is clear")
L.execute("n0 = #FADES hold(120) CFG.busy.busy = true CFG.vr.before_move(P, 10, 0, 0) CFG.busy.busy = false FADE_STATE = 1 CFG.vr.before_move(P, 10, 0, 0) FADE_STATE = 0 HMD = false CFG.vr.before_move(P, 10, 0, 0) HMD = true")
ok(len(g.FADES) == g.n0, "never while loading, over a fade of the game's, or without a headset")

# ---- the flying camera with a headset (the real CFG.dw.cam_tick)
L.execute(r'''CFG.dw.cam = { on = true, gave_up = false, x = 5, y = 1.6, z = 5, kept = 0, lost = 0, writes = 0, errors = 0 } CFG.dw.keys = {} CFG.dw.SPEED, CFG.dw.FAST, CFG.dw.TETHER_M, CFG.dw.MIN_WRITES_TO_JUDGE, CFG.dw.dead = 3, 3, 30, 1e9, true
CFG.FORWARD = { 0, 0, -1 } state.render_pos = { x = 5, y = 1.6, z = 5 }
function rotate(u, v) return turn(u, v) end
C3 = { t = { x = 0, y = 0, z = 0 }, j = { x = 0, y = 0, z = 0 } }
JOINT0 = { call = function() return C3.j end }
DXF = { call = function(self, nm, v) if nm == "get_Position" then return C3.t elseif nm == "get_Rotation" then return axis(0, 1, 0, 0) elseif nm == "get_Joints" then return { [0] = JOINT0 }
    elseif nm == "set_Position" then C3.j = { x = C3.j.x + v.x - C3.t.x, y = C3.j.y + v.y - C3.t.y, z = C3.j.z + v.z - C3.t.z } C3.t = { x = v.x, y = v.y, z = v.z } end end }
CFG.dw.cam_xf = function() return DXF end
function refw(step) C3.j = { x = 1, y = 1.6, z = 1 } C3.t = { x = 1 + step, y = 1.6, z = 1 } end -- REFramework, every PlayerCamera.lateUpdate: the Transform with the headset's step, joint 0 without
''')
L.execute(cam_tick)
L.execute("for i = 1, 50 do NOW = NOW + 0.011 refw(0.25) CFG.dw.cam_tick(NOW, true) CFG.dw.cam_tick(NOW, true) end a = { C3.t.x, C3.j.x } for i = 1, 50 do NOW = NOW + 0.011 CFG.dw.cam_tick(NOW, true) end b = { C3.t.x, C3.j.x, CFG.dw.cam.x, CFG.dw.cam.errors }")
ok(abs(g.a[1] - 5.25) < 1e-6 and abs(g.a[2] - 5) < 1e-6 and abs(g.b[1] - 5.25) < 1e-6 and g.b[3] == 5 and g.b[4] == 0, "a step of 25 cm in the headset stays in the picture, the base stays where it was flown, no drift")
L.execute("HMD = false for i = 1, 5 do refw(0) CFG.dw.cam_tick(NOW, true) end a = { C3.t.x, C3.t.y, C3.t.z } CFG.vr = nil for i = 1, 5 do refw(0.4) CFG.dw.cam_tick(NOW, true) end b = { C3.t.x }")
ok(g.a[1] == 5 and g.a[2] == 1.6 and g.a[3] == 5 and g.b[1] == 5, "without a headset, or without the add-on, the camera is written as before")
ok(len(g.SAID) > 0 and VH.errors == 0 and V.errors == 0, f"no errors on either side ({VH.errors}, {V.errors}; {V.last_error})")
# ---- the rig's made-up hands (tools/vr_fake_hands.lua)
L.execute("T = { every = {} } api.player_object = function() return { call = function() return ME.xf end } end netmsg.outbox = {}")
fake = (root / "tools/vr_fake_hands.lua").read_text(encoding="utf-8")
said = L.execute(fake)
L.execute("for _ = 1, 60 do NOW = NOW + 0.016 T.every.vr_fake(NOW) end m1 = CFG.vrhands.unpack(LAST.p) T.vr_fake_stop() n = 0 for _ in pairs(T.every) do n = n + 1 end")
ok("go out" in said and g.m1 is not None and g.LAST.p == "0" and g.n == 0, "the rig's made-up hands are real messages and stop when told")
L.execute("T = nil")
ok("two-copy" in L.execute(fake), "...and outside the rig the file does nothing")
rep = V.report()
ok(rep.hands_moment.used is not None and rep.hands_sent.counts.sent > 100 and rep.runtime == "OpenXR" and VH.report().counts.frames > 100, "both reports are made")
print("all good" if bad == 0 else f"{bad} FAILED")
