# (13.36) The VR add-on (addons/vr.lua) and what re7mp.lua gives it: VR swings counted from the hit controller's addManualRequest (damage window, sound, the stand-in's swing),
# the VR revive (grip on the downed player 3 s, holding hands with a downed VR player 1 s, letting go stops it), a downed VR player's hands (kind 62), and the F8 countdown with its
# own hold time. The real add-on and the real re7mp.lua functions under lupa, with a fake headset: py -3.12 tools/lua_1336.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nfunction S.vr_swing(now)")
vr_swing_code = src[i:src.index("\nfunction S.sender(now, here)", i)]
i = src.index("\n-- (13.36) hold_s / how:")
revive_code = src[i:src.index("\nnet_on(H.PH_MSG, function(payload)", i)]
bad = 0

def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute(r'''NOW = 100 PEER = true SENT = {} EVENTS = {} CHAT = {} SAID = {} HOOKS = {} FRAMES = {} ENTRIES = {} HANDLERS = {} SWINGS = {} SOUNDS = {} CANCELS = {} BUZZ = {} DRAWN = {}
HMD, CTRL = false, true
GRIP = { l = false, r = false }
HANDPOS = { l = { x = -0.2, y = 1.2, z = 0.3 }, r = { x = 0.2, y = 1.2, z = 0.3 } }
os = { clock = function() return NOW end }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
local function obj(m, addr) return { m = m, addr = addr, call = function(self, name, ...) local f = self.m[name] if not f then error("no method " .. name) end return f(...) end,
    get_address = function(self) return self.addr end } end
HC = obj({}, 4096)
joints = { L_Hand = obj({ get_Position = function() return HANDPOS.l end }, 1), R_Hand = obj({ get_Position = function() return HANDPOS.r end }, 2) }
re8vr = { weapon = obj({ get_hitController = function() return HC end }, 77), transform = obj({ getJointByName = function(n) return joints[n] end }, 900) }
vrmod = {
    is_hmd_active = function(self) return HMD end, is_using_controllers = function(self) return CTRL end,
    get_action_grip = function(self) return "grip" end, get_left_joystick = function(self) return "L" end, get_right_joystick = function(self) return "R" end,
    is_action_active = function(self, a, src) return a == "grip" and ((src == "L" and GRIP.l) or (src == "R" and GRIP.r)) end,
    trigger_haptic_vibration = function(self, t, d, f, a, src) BUZZ[#BUZZ + 1] = src end,
}
sdk = { find_type_definition = function(n) return { get_method = function(self, m) if n == "app.Collision.HitController" and m == "addManualRequest" then return "addManualRequest" end end } end,
    hook = function(m, pre, post) HOOKS[#HOOKS + 1] = { m = m, pre = pre } end, to_int64 = function(v) return v end }
re = { on_frame = function(f) FRAMES[#FRAMES + 1] = f end, on_application_entry = function(n, f) ENTRIES[n] = f end }
draw = { world_to_screen = function(p) return { x = 1, y = 1 } end, filled_circle = function(x, y, r, c) DRAWN[#DRAWN + 1] = r end }
CFG = { mbank = { act_sent_key = "none", act2_sent_key = "none", act_sent_at = -100 }, gmot = { clips = {} }, mp = { lobby4 = function() return false end }, team = { list = {} },
    busy = { busy = false }, dw = { dead = false } }
CFG.snd = { vr_swing = function(now) SOUNDS[#SOUNDS + 1] = now return true end }
state = { local_pos = { x = 0, y = 1.6, z = 0 }, remote = { pos = { x = 1, y = 1.6, z = 0 } }, remote_name = "B" }
pstat = { downed = false, remote = { downed = false, at = 100 } }
function pstat.revive_other(hold, how) if pstat.reviving then return false end pstat.reviving = { since = NOW, hold = hold, how = how } return true end
function pstat.revive_cancel(why) pstat.reviving = nil CANCELS[#CANCELS + 1] = why end
function pstat.send_event(kind, arg) EVENTS[#EVENTS + 1] = kind .. " " .. tostring(arg) end
api = { CFG = CFG, chat_add = function(who, t) CHAT[#CHAT + 1] = t end, enemy = { hit = { melee_swing = function(now) SWINGS[#SWINGS + 1] = now end } },
    net_send = function(k, t) SENT[#SENT + 1] = { k = k, t = t } end, net_on = function(k, h) HANDLERS[k] = h end, peer_present = function() return PEER end,
    player_object = function() return nil end, pstat = pstat, say = function(t) SAID[#SAID + 1] = t end, state = state }
function step(dt, n) for _ = 1, n or 1 do NOW = NOW + dt if ENTRIES.PrepareRendering then ENTRIES.PrepareRendering() end for _, f in ipairs(FRAMES) do f() end end end
function last_event() return EVENTS[#EVENTS] end
''')
lua = L.globals()
loader = L.execute(addon)
loader(lua.api)
V = lua.CFG.vr
ok(V is not None and lua.ENTRIES["PrepareRendering"] is not None and len(lua.FRAMES) == 1, "the add-on loads: CFG.vr, a frame callback and a PrepareRendering callback")
L.execute("step(0.05, 4)")
ok(len(lua.HOOKS) == 0 and V.hc_addr is None, "no headset: no hook, no hit controller, nothing runs")

L.execute("HMD = true step(0.05) step(0.6)")
ok(len(lua.HOOKS) == 1 and lua.HOOKS[1].m == "addManualRequest", "headset on: the swing hook goes in once")
ok(V.hc_addr == 4096, "the held weapon's hit controller is known (re8vr.weapon)")
L.execute("pre = HOOKS[1].pre for k = 1, 5 do pre({ nil, 4096, 0 }) NOW = NOW + 0.016 end pre({ nil, 5555, 0 })")
ok(len(lua.SWINGS) == 1, "five calls in a burst = one swing: HIT.melee_swing at once; a call on another hit controller is not mine")
L.execute("step(0.02)")
ok(len(lua.SOUNDS) == 1, "the swing sound goes out next frame (CFG.snd.vr_swing)")
ok(list(lua.EVENTS.values())[-2:] == ["act 1_0_2400_120_0.100x1", "actb 2_0_2400_110_0.100x1"], "the stand-in's swing: both layers of a real swing (0/2400, set 100, masks 120 and 110)")
L.execute("step(0.1, 10)")
ok(list(lua.EVENTS.values())[-2:] == ["act 0_0_0_0_0", "actb 0_0_0_0_0"], "the swing clip is ended after its time")
L.execute("NOW = NOW + 0.5 pre({ nil, 4096, 0 }) step(0.02)")
ok(len(lua.SWINGS) == 2 and lua.last_event() == "actb 2_0_2400_110_0.100x2", "a call after a quiet 0.3 s is the next swing, the clip number goes up so it restarts")
L.execute("CFG.gmot.clips.MeleeAttackL = { bank = 3, id = 77, frames = 15 } step(0.1, 10) NOW = NOW + 0.5 pre({ nil, 4096, 0 }) step(0.02)")
ok(lua.last_event() == "actb 2_3_77_110_0.100x3", "the stand-in module's own bank scan is asked first")
L.execute("step(0.1, 10) NOW = NOW + 0.5 CFG.mbank.act_sent_key = 'k' CFG.mbank.act_sent_at = NOW pre({ nil, 4096, 0 }) step(0.02) CFG.mbank.act_sent_key = 'none'")
ok(V.n.clip_skipped == 1, "a clip of my own being sent (a button swing) is left to show itself")

# the revive by grip, two players
L.execute("step(1, 2) pstat.remote.downed = true pstat.remote.at = NOW HANDPOS.r = { x = 0.8, y = 0.9, z = 0.1 } step(0.02)")
ok(lua.pstat.reviving is None, "the other player is down, my hand is on them but no grip: nothing")
ok(any("Hold grip" in str(t) for t in lua.CHAT.values()), "a VR line in the chat says what to do")
L.execute("GRIP.r = true step(0.02)")
rv = lua.pstat.reviving
ok(rv is not None and rv.how == "vr_grip" and rv.hold == 3.0, "grip on them: the F8 revive starts with 3 s (vr_grip)")
L.execute("GRIP.r = false step(0.02)")
ok(lua.pstat.reviving is None and lua.CANCELS[len(lua.CANCELS)] == "you let go", "letting go stops it")
L.execute("GRIP.r = true HANDPOS.r = { x = 0.2, y = 1.2, z = 0.3 } step(0.02)")
ok(lua.pstat.reviving is None, "a grip with the hand away from them does nothing")
L.execute("HANDPOS.r = { x = 0.9, y = 1.9, z = 0.1 } step(0.02)")
ok(lua.pstat.reviving is not None and lua.pstat.reviving.how == "vr_grip", "the hand a little above their head still counts (0.5 m)")
L.execute("HANDPOS.r = { x = 0.9, y = 2.4, z = 0.1 } step(0.02)")
ok(lua.pstat.reviving is None and lua.CANCELS[len(lua.CANCELS)] == "your hand left them", "the hand going up off them stops it")
L.execute("HANDPOS.r = { x = 4, y = 1.2, z = 0 } state.local_pos = { x = 0.6, y = 1.6, z = 0 } step(0.02)")
ok(lua.pstat.reviving is not None and V.n.head_used == 1 and V.n.bad_hands == 1, "a hand read 3 m from the head is not believed: the head leaning over them is used")
L.execute("pstat.reviving = nil GRIP.r = false state.local_pos = { x = 0, y = 1.6, z = 0 } HANDPOS.r = { x = 0.2, y = 1.2, z = 0.3 } step(0.02)")

# holding hands with a downed VR player
L.execute("HANDLERS[62]('h|0.80|1.20|0.10|1.50|1.20|0.10|1') step(0.02)")
ok(V.their is not None and V.their.gl and not V.their.gr and V.n.hands_heard == 1, "a downed VR player's hands are heard (left grip held)")
ok(len(lua.DRAWN) >= 2, "their two hands are marked for me")
L.execute("HANDPOS.r = { x = 0.85, y = 1.2, z = 0.15 } GRIP.r = true HANDLERS[62]('h|0.80|1.20|0.10|1.50|1.20|0.10|1') step(0.02)")
rv = lua.pstat.reviving
ok(rv is not None and rv.how == "vr_hands" and rv.hold == 1.0, "holding hands (both grips, 7 cm apart): the revive starts with 1 s (vr_hands)")
L.execute("pstat.reviving = nil HANDLERS[62]('h|0.80|1.20|0.10|1.50|1.20|0.10|0') step(0.02)")
ok(lua.pstat.reviving is not None and lua.pstat.reviving.how == "vr_grip", "their hand not gripping: it is my grip on them (3 s), not hand holding")
L.execute("HANDLERS[62]('h|0.80|1.20|0.10|1.50|1.20|0.10|1') step(0.02)")
ok(lua.pstat.reviving.how == "vr_hands" and lua.pstat.reviving.hold == 1.0, "a grip revive that becomes hand holding is shortened to 1 s")
L.execute("HANDLERS[62]('h|1|2') HANDLERS[62]('x|1|2|3|4|5|6|7') HANDLERS[62]('h|a|1|1|1|1|1|1')")
ok(V.n.bad_msgs == 3, "broken hand messages are counted and dropped")
L.execute("pstat.reviving = nil GRIP.r = false pstat.remote.downed = false step(0.02)")

# I am down, in VR: my hands go out
L.execute("pstat.downed = true GRIP.l = true n0 = #SENT step(0.05, 10)")
sent = [lua.SENT[k] for k in range(1, len(lua.SENT) + 1)]
mine = [s for s in sent if s.k == 62]
ok(4 <= len(mine) <= 5 and str(mine[-1].t).startswith("h|-0.20|1.20|0.30|") and str(mine[-1].t).endswith("|1"), "down in VR: my hands go out about 8 a second, with the left grip")
ok(any("You are down" in str(t) for t in lua.CHAT.values()), "the downed VR player is told to reach out")
ok(lua.pstat.reviving is None, "a downed player starts no revive")
L.execute("pstat.downed = false GRIP.l = false")

# report, the buzz at the end, errors
L.execute("nb = #BUZZ CFG.vr.on_revive_done('vr_hands') CFG.vr.on_revive_done(nil)")
ok(len(lua.BUZZ) == lua.nb + 2 and V.n.finished == 1, "a finished VR revive buzzes both hands; an F8 one does not")
rep = V.report()
ok(rep is not None and rep.headset_now and rep.hooked and rep.counts.swings == 4, "the debug file's vr_addon section is made")
L.execute("HMD = false step(0.05) HANDLERS[62]('h|0.80|1.20|0.10|1.50|1.20|0.10|1') nd = #DRAWN step(0.05)")
ok(len(lua.DRAWN) == lua.nd and V.hc_addr is None, "headset off: no marks, no hit controller (no swing counted)")
L.execute("HMD = true CFG.vr.downed = function() error('boom') end pstat.remote.downed = true for k = 1, 25 do step(0.02) end")
ok(V.on is False and "boom" in str(V.off_why), "an add-on that keeps failing switches itself off and says why")

# re7mp.lua: S.vr_swing and the F8 countdown with its own time
L2 = LuaRuntime()
L2.execute(r'''NOW = 50 SENT = {} NOTES = {} CHAT = {} DONE = {}
os = { clock = function() return NOW end }
S = { on = true, dead = false, is_gun = false, swing_at = -100, SWING_GAP_S = 0.25, n = { swings_seen = 0 } }
function S.held(now) return "wp1000", {} end
function send_event(t, now) SENT[#SENT + 1] = t end
function peer_present() return true end
CFG = { vr = { on_revive_done = function(how) DONE[#DONE + 1] = how end } }
tracer = { crumb = function() end }
chat_add = function(w, t) CHAT[#CHAT + 1] = t end
H = { note = function(t) NOTES[#NOTES + 1] = t end, send_event = function(k, a) SENT[#SENT + 1] = k end, who_is_there = function() return "B" end }
pstat = { revive_hold = 3.0, revive_radius = 3.0, revive_grace_m = 1.5, revive_stats = { started = 0, cancelled = 0, done = 0 }, downed = false,
    revive_ready = function() return true end }
''')
L2.execute(vr_swing_code + "\n" + revive_code)
g = L2.globals()
L2.execute("r1 = S.vr_swing(NOW) NOW = NOW + 0.1 r2 = S.vr_swing(NOW) NOW = NOW + 0.3 S.is_gun = true r3 = S.vr_swing(NOW) S.is_gun = false r4 = S.vr_swing(NOW)")
ok(g.r1 is True and g.r2 is False and g.r3 is False and g.r4 is True and g.SENT[1] == "w|wp1000" and g.S.n.vr_swings == 2, "S.vr_swing: the w| event, the 0.25 s gap, never for a gun")
L2.execute("SENT = {} pstat.revive_other() NOW = NOW + 2.9 pstat.revive_tick(NOW) a = pstat.reviving ~= nil NOW = NOW + 0.2 pstat.revive_tick(NOW)")
ok(g.a is True and g.pstat.reviving is None and g.pstat.revive_stats.done == 1 and len(g.DONE) == 0, "F8 (no arguments) still counts 3 s, and calls no VR buzz")
L2.execute("pstat.revive_other(1.0, 'vr_hands') NOW = NOW + 0.9 pstat.revive_tick(NOW) b = pstat.reviving ~= nil NOW = NOW + 0.2 pstat.revive_tick(NOW)")
ok(g.b is True and g.pstat.reviving is None and g.pstat.revive_stats.done == 2 and g.DONE[1] == "vr_hands", "a VR revive counts its own 1 s and calls the add-on's buzz")
ok(any("(vr_hands)" in str(t) for t in g.NOTES.values()) and any("1 s, no item used" in str(t) for t in g.NOTES.values()), "the notes name the VR way and its time")

print("all good" if bad == 0 else f"{bad} FAILED")
