# (13.60) What the review of the VR part changed: the mod's words as a subtitle of the game's (nothing the mod draws is seen in a headset), the buzzes, F2 with the left hand, controllers that stand
# still (headset taken off), the gun's own direction, a VR player who really kneels, and F4 to one. The add-on and the functions of re7mp.lua are the real ones, the game is a strict stand-in (a method
# or a type it does not have is an error): py -3.12 tools/lua_1360_vr.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute(r'''NOW = 100 PEER = true HMD, STILL = true, false UP, GRIP_L, TRIG_L, CLICK_L = false, false, false, false BUZZ = {} SAID = {} FRAMES = {} POST = {} CRUMBS = {} STUCK = 0 HEAD_Y = 1.7
os = { clock = function() return NOW end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
local function obj(m, addr, f) return { m = m, f = f or {}, addr = addr, get_address = function(self) return self.addr end,
    get_field = function(self, n) if self.f[n] == nil then error("no field " .. n) end return self.f[n] or nil end,
    call = function(self, name, ...) local g = self.m[name] if not g then error("no method " .. name) end return g(...) end } end
-- the subtitle panel: one spare line (type 0) and one ordinary line (type 1)
ADDR = 900
function line(kind) local e = { use = false, text = "", kind = kind } ADDR = ADDR + 1
    local tx = obj({ get_Message = function() return e.text end, set_Message = function(v) if STUCK_LINE then error("no") end e.text = v end }, 0)
    e.o = obj({ get_IsUse = function() return e.use end, set_IsUse = function(v) if STUCK_LINE then error("no") end e.use = v end, get_TextElem = function() return tx end, get_RootPanel = function() return obj({ set_Visible = function() end }, 0) end }, ADDR)
    e.h = obj({ get_Elem = function() return e.o end }, 0) return e end
SPARE, PLAIN = line(0), line(1)
function panel(addr) return obj({ getEmptyMultiSubMessageUI = function() if SPARE and not SPARE.use then return SPARE.h end return nil end, getMessageUI = function() return PLAIN.h end,
    ["startDisp(app.MessageLabelGUI.Handle, System.Guid, System.String, via.GameObject)"] = function(h, id, text, who)
        if BREAK then error("boom") end
        assert(type(text) == "string" and id.guid and who == nil) local e = h == PLAIN.h and PLAIN or SPARE assert(h == e.h) e.use, e.text = true, text end,
    getInteractMessageUI = function() return nil end, ["endedDisp(app.MessageLabelGUI.Element)"] = function(o) if NO_END then error("null") end local e = o == PLAIN.o and PLAIN or SPARE assert(o == e.o) e.use = false end },
    addr, { _Elements = obj({ get_Count = function() return 2 end, get_Item = function(i) return i == 0 and SPARE.o or PLAIN.o end }, 0) }) end
PANEL = panel(500)
MS = obj({}, 1, { GUIGameObjectList = obj({ get_Count = function() return 2 end, get_Item = function(i) return obj({}, 2, { MessageLabelComponent = i == 1 and PANEL or false }) end }, 3) })
ValueType = { new = function(t) return { guid = t } end }
sdk = { get_managed_singleton = function(n) return n == "app.MessageSystem" and MS or nil end, find_type_definition = function(n) if n == "System.Guid" then return n end return nil end, hook = function() end }
re = { on_frame = function(f) FRAMES[#FRAMES + 1] = f end, on_application_entry = function(n, f) POST[n] = f end }
draw = { text = function() end, world_to_screen = function() end }
re8vr = { transform = nil, weapon = nil, is_in_cutscene = false, can_use_hands = true, last_muzzle_pos = { x = 0.3, y = 1.3, z = 0.5 }, last_muzzle_forward = { x = 0, y = 0, z = 1 } }
vrmod = { is_hmd_active = function() return HMD end, is_using_controllers = function() return true end, get_action_grip = function() return "g" end, get_action_trigger = function() return "t" end,
    get_action_joystick_click = function() return "c" end, get_left_joystick = function() return "L" end, get_right_joystick = function() return "R" end,
    is_action_active = function(self, a, s) return s == "L" and ((a == "g" and GRIP_L) or (a == "t" and TRIG_L) or (a == "c" and CLICK_L)) or false end, trigger_haptic_vibration = function(self, a, b, c, d, s) BUZZ[#BUZZ + 1] = s end,
    get_controllers = function() return { 1, 2 } end, get_position = function(self, i) return i == 0 and { x = 0, y = HEAD_Y, z = 0 } or { x = i + (STILL and 0 or NOW * 1e-6), y = (i == 1 and UP) and 2.0 or 1.2, z = 0 } end }
state = { local_pos = { x = 0, y = 1.6, z = 0 }, remote = { pos = { x = 5, y = 1.0, z = 5 } }, remote_name = "B", pose = {} }
pstat = { downed = false, remote = { downed = false, at = 100 }, send_event = function() end }
CFG = { busy = { busy = false }, dw = {}, menu = {}, mp = { lobby4 = function() return false end }, team = { list = {} }, mbank = {}, stuck = { press = function() STUCK = STUCK + 1 end }, EYE_HEIGHT = 1.6, CROUCH_DROP = 0.5, tp = {}, low = {} }
function peer_present() return PEER end
FLAG_NOPOSE = 32 function has() return false end
chat = { lines = {} }
''')
L.execute(cut("\nlocal function chat_add(who, text)", "\nlocal function chat_send(text)").replace("local function", "function"))
L.execute(r'''TR = { crumb = function(s) CRUMBS[#CRUMBS + 1] = s end }
api = { CFG = CFG, chat_add = chat_add, enemy = {}, net_send = function() end, net_on = function() end, peer_present = peer_present, player_object = function() return nil end, pstat = pstat, say = function(t) SAID[#SAID + 1] = t end,
    state = state, tracer = TR }
function step(s) for _ = 1, math.floor(s / 0.02 + 0.5) do NOW = NOW + 0.02 if POST.PrepareRendering then POST.PrepareRendering() end for _, f in ipairs(FRAMES) do f() end end end''')
g = L.globals()
chat_add = g.chat_add
chat_add("Health", "before the add-on")
L.execute("HMD = false")
L.execute(addon)(g.api)
V = g.CFG.vr
n = V.s.n
chat_add("Health", "on the monitor"); L.execute("step(1)")
ok(n.asked == 0 and not g.SPARE.use and len(g.CRUMBS) == 0, "without a headset no words are asked for and the game's panel is not touched")
L.execute("HMD = true CFG.vr.call.told = true step(0.1)")
chat_add("Health", "B is <b>down</b>!"); L.execute("step(0.2)")
ok(g.SPARE.use and g.SPARE.text == "Health: B is bdown/b!" and not g.PLAIN.use, "a chat line becomes a subtitle on the spare line (tag signs taken out)")
L.execute("step(5)"); up = g.SPARE.use; L.execute("step(1.3)")
ok(up and not g.SPARE.use and g.SPARE.text == "" and n.ended == 1, "it stays six seconds and is taken down")
for i in range(3): chat_add("B", f"line {i}")
L.execute("step(0.2) a = SPARE.text step(3.2) b = SPARE.text step(3.2) c = SPARE.text step(7)")
ok((g.a, g.b, g.c) == ("B: line 0", "B: line 1", "B: line 2") and not g.SPARE.use, "several lines come one after the other, three seconds each while more wait")
L.execute("NO_END = true"); chat_add("B", "the game's call throws"); L.execute("step(0.2) u = SPARE.use step(7) NO_END = nil")
ok(g.u and not g.SPARE.use and g.SPARE.text == "" and V.s.n.stuck == 0 and len(V.s.left) == 0, "13.163, the report: the game's call throws: taken down by hand")
L.execute("STUCK_LINE, NO_END = true, true"); chat_add("B", "one"); chat_add("B", "two"); L.execute("step(3.6) a = SPARE.text p = PLAIN.text STUCK_LINE, NO_END = nil, nil step(0.3) b = SPARE.text step(7)")
ok(g.a == "B: one" and g.p == "" and g.b == "B: two" and not g.SPARE.use, "one that will not go: tried again, and no other is drawn over it meanwhile")
L.execute("SPARE.use, SPARE.text, PLAIN.use, PLAIN.text = false, '', true, 'Welcome to the family, son.'"); chat_add("B", "wait"); L.execute("step(3) a = SPARE.use PLAIN.use, PLAIN.text = false, '' step(0.7) b = SPARE.text")
ok(g.a is False and g.b == "B: wait", "somebody of the game's speaks: the words wait for it")
L.execute("PLAIN.use, PLAIN.text = true, 'Son!' step(0.3) a = SPARE.use t = PLAIN.text step(1) PLAIN.use, PLAIN.text = false, '' step(0.8) b = SPARE.text step(7)")
ok(g.a is False and g.t == "Son!" and g.b == "B: wait" and n.gave_way == 1, "somebody begins to speak: ours gives way, theirs is left alone, ours comes again")
chat_add("B", "load"); L.execute("step(0.3) CFG.busy.busy = true step(8) u = SPARE.use CFG.busy.busy = false step(0.3)")
ok(g.u and not g.SPARE.use, "nothing is touched during a load; after it the line goes")
chat_add("B", "load2"); L.execute("step(0.3) CFG.busy.busy = true step(1) PANEL = panel(501) SPARE, PLAIN = line(0), line(1) CFG.busy.busy = false step(7)")
ok(len(V.s.left) == 0 and V.s.cur is None and V.s.last_error is None, "a line whose panel went with the level is forgotten without an error")
words = " ".join("word%02d" % i for i in range(40)); chat_add("B", words)
L.execute("SEEN, LONG = {}, 0 for _ = 1, 160 do step(0.1) if SPARE.text ~= '' and SEEN[#SEEN] ~= SPARE.text then SEEN[#SEEN + 1] = SPARE.text LONG = math.max(LONG, #SPARE.text) end end")
ok(g.LONG <= 90 and " ".join(g.SEEN.values()) == "B: " + words, "a long text comes in %d parts of 90 letters at most, no word cut" % len(g.SEEN))
chat_add("B", "off"); L.execute("step(0.3) HMD = false step(0.3)"); ok(not g.SPARE.use, "the headset off takes the words down")
L.execute("JOBS = {} CFG.marg = { jobs = JOBS } HMD = true"); chat_add("B", "in turn"); L.execute("step(0.3) a, k = SPARE.use, #JOBS JOBS[1]() b = SPARE.text CFG.marg = nil step(8)")
ok(g.a is False and g.k == 1 and g.b == "B: in turn", "the game's panel is only touched in the game's own turn, one job at a time")
L.execute("BREAK = true")
for i in range(9): chat_add("B", f"broken {i}"); L.execute("step(0.3)")
L.execute("step(3) BREAK = false")
ok(V.s.on is False and V.on is True, "errors again and again switch the words off, not the add-on")
L.execute("CFG.vr.s.on, CFG.vr.s.q = true, {} TR.vrtext_suspect = true"); chat_add("B", "y"); L.execute("step(1)")
ok(V.s.on is False and not g.SPARE.use, "the last session ended inside the call: not this time")
ok('tracer.vrtext_suspect = true' in src, "...and re7mp.lua reads that marker")
L.execute("TR.vrtext_suspect = nil CFG.vr.s.on = true CFG.vr.s.left = {}")

# ---- the buzzes and F2
L.execute("BUZZ = {} pstat.remote.downed = true step(2) b1 = #BUZZ step(8) b2 = #BUZZ pstat.remote.downed = false step(1)")
ok(g.b1 == 6 and g.b2 == 12, "the other player is down: three buzzes in both hands, again after eight seconds")
L.execute("CFG.vr.told_down = true CFG.vr.s.q = {} BUZZ = {} CFG.stuck.theirs = NOW step(1)")
ok(len(g.BUZZ) == 4 and "is stuck" in g.SPARE.text, "their F2 question: two buzzes and the words")
L.execute("CLICK_L = true step(5) down = STUCK UP, GRIP_L = true, true CLICK_L = false step(0.5) CLICK_L = true step(2.5) early = STUCK step(1) once = STUCK step(5) CLICK_L = false step(0.1) UP, GRIP_L = false, false step(0.1)")
ok(g.down == 0 and g.early == 0 and g.once == 1 and g.STUCK == 1, "left hand up, grip, the stick held in for three seconds: F2, once; not with the hand down")
L.execute("PEER = false UP, GRIP_L = true, true step(0.5) CLICK_L = true step(4) CLICK_L, UP, GRIP_L = false, false, false step(0.1) PEER = true")
ok(g.STUCK == 1, "alone: nothing is asked")

# ---- the headset taken off
L.execute("STILL = true step(1.5) a = CFG.vr.active() step(1) b = CFG.vr.active() was = CFG.vr.was_active STILL = false step(0.04) c = CFG.vr.active()")
ok(g.a is True and g.b is False and g.was is False and g.c is True and V.n.slept == 1, "controllers that stand still to the last digit for two seconds are asleep, and awake again at the first new place")

# ---- the gun's direction
L.execute("p0 = CFG.vr.aim() CFG.vr.is_gun = true p, d = CFG.vr.aim() re8vr.last_muzzle_pos = { x = 50, y = 0, z = 0 } far = CFG.vr.aim() re8vr.last_muzzle_pos = { x = 0.3, y = 1.3, z = 0.5 } HMD = false off = CFG.vr.aim() HMD = true")
ok(g.p0 is None and g.p.x == 0.3 and g.d[3] == 1 and g.far is None and g.off is None, "a gun on a controller: the muzzle's place and direction; bare hands, a wild place or no headset: the camera as before")

# ---- kneeling, and F4 to a VR player (re7mp.lua)
L.execute("CFG.vrhands = { n = { ducks = 0 } } VH = CFG.vrhands " + cut("\nVH.DUCK_M, VH.DUCK_UP_M", "\nfunction VH.report()") + cut("\nfunction CFG.tp.target(now)", "\n-- Why it should not happen now."))
L.execute(r'''LOW, FEET = nil, 1.6 CFG.low.remote = function() return LOW end CFG.low.feet = function() return FEET end
nobody = VH.ducking(NOW) _, flat = CFG.tp.target(NOW)
VH.msg, VH.at, r = {}, NOW, {} for _, v in ipairs({ 1.6, 1.2, 1.1, 1.25, 1.35 }) do FEET = v r[#r + 1] = VH.ducking(NOW) end
FEET = 1.0 _, y = CFG.tp.target(NOW) pstat.remote.downed = true dn = VH.ducking(NOW) pstat.remote.downed = false FEET = nil none = VH.ducking(NOW) _, y2 = CFG.tp.target(NOW)''')
ok(g.nobody is False and list(g.r.values()) == [False, False, True, True, False] and g.dn is False and g.none is False, "kneeling: on under 1.15 m, off over 1.3 m, never for a flat player, a downed one, or without a height")
ok(abs(g.flat + 0.55) < 1e-6 and abs(g.y - 0.05) < 1e-6 and abs(g.y2 + 0.55) < 1e-6, "F4 to a kneeling VR player lands on their floor (it was 0.55 m under it); a flat player is reached as before")
ok(V.errors == 0 and V.report().words.counts.shown > 5, f"no errors ({V.last_error}), and the report has the words' numbers")
print("all good" if bad == 0 else f"{bad} FAILED")
