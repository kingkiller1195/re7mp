# 13.189: co-op with the hands. The add-on and CFG.vrplay are the real ones; the headset, the game and its menus are a strict stand-in (an unknown method is an error).
# Two VR players = two Lua worlds whose kind 106 messages are handed across.  python tools/lua_13189_vr_hands.py
import pathlib
from lupa.lua54 import LuaRuntime
root = pathlib.Path(__file__).parent.parent
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("CFG.vrplay = {"); play = src[i:src.index("-- (12.157) THE ADD-ON FILES", i)]
j = src.index("CFG.vrhands = {"); turns = src[j:src.index("-- ---- packing ----", j)] + "end"  # (13.190) the real turns
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
GAME = r'''NOW = 100 os = { clock = function() return NOW end } GL, GR, A, B = false, false, false, false LT, RT = false, false FINGERS = {} OUT, GIVEN, BUZZ, CHAT, KIND2 = {}, {}, 0, {}, {} ON, NET = {}, {} FRAMES = {} JOBS = {}
local function v3(x, y, z) return { x = x, y = y, z = z } end
Vector3f = { new = v3 } Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
ADDR = 1
function obj(m, f) ADDR = ADDR + 1 local a = ADDR local o o = { m = m, f = f or {}, get_address = function() return a end, add_ref = function() return o end,
    get_field = function(_, n) if o.f[n] == nil then error("no field " .. n) end return o.f[n] end, get_type_definition = function() return { is_a = function(_, t) return t == "app.WeaponGun" end } end,
    call = function(_, n, ...) local g = m[n] if g == nil then error("no method " .. n) end return g(...) end } return o end
HEAD = v3(0, 1.6, 0) LH, RH = v3(-0.25, 1.1, -0.1), v3(0.25, 1.1, -0.1)   -- the player looks along -Z (forward), right is +X
local function joint(f) return obj({ get_Position = function() return f() end, get_Rotation = function() return { w = 1, x = 0, y = 0, z = 0 } end, get_LocalRotation = function() return { w = 1, x = 0, y = 0, z = 0 } end, get_Parent = function() return nil end }) end
local JL, JR = joint(function() return LH end), joint(function() return RH end)
-- finger joints: the base is no turn at all; the "animation" writes .anim again every frame
local function qz(a) return { w = math.cos(a / 2), x = 0, y = 0, z = math.sin(a / 2) } end
function bones(list) return function(n) if not n:find("Thumb") and not n:find("F%d$") then return nil end if not list[n] then local b = { q = qz(0), anim = qz(0) } b.o = obj({ get_BaseLocalRotation = function() return qz(0) end, get_LocalRotation = function() return b.q end, set_LocalRotation = function(q) b.q = q end }) list[n] = b end return list[n].o end end
MYF, THEIRF = {}, {} local myb, theirb = bones(MYF), bones(THEIRF)
function bend(list, n) return list[n] and math.floor(math.deg(2 * math.asin(list[n].q.z)) + 0.5) or 0 end
function grip_gun(s) for _, n in ipairs({ "R_MiddleF2" }) do myb(n) MYF[n].anim = qz(s * 1.0) end end
ME = obj({ getJointByName = function(n) return n == "L_Hand" and JL or n == "R_Hand" and JR or myb(n) end })
TL, TR2 = v3(9, 0, 9), v3(9, 0, 9) THEM = v3(0, 1.6, -1.0)
local BL, BR = joint(function() return TL end), joint(function() return TR2 end)
BODY = obj({ getJointByName = function(n) return n == "L_Hand" and BL or n == "R_Hand" and BR or theirb(n) end })
GUN = obj({ ["getWeaponGunSaveData()"] = function() return nil end, get_GameObject = function() return obj({ get_Name = function() return "wp1010_Handgun" end }) end, get_hitController = function() return nil end })
re8vr = { transform = ME, weapon = GUN, is_in_cutscene = false, can_use_hands = true, was_gripping_weapon = false, last_muzzle_pos = v3(0.25, 1.1, -0.4), last_muzzle_forward = v3(0, 0, -1) }
vrmod = { is_hmd_active = function() return true end, is_using_controllers = function() return true end, get_action_grip = function() return "g" end, get_action_trigger = function() return "t" end, get_action_a_button = function() return "a" end,
    get_action_b_button = function() return "b" end, get_action_joystick_click = function() return "c" end, get_left_joystick = function() return "L" end, get_right_joystick = function() return "R" end,
    is_action_active = function(_, a, s) return a == "t" and (s == "L" and LT or s == "R" and RT) or a == "g" and (s == "L" and GL or s == "R" and GR) or s == "R" and (a == "a" and A or a == "b" and B) or false end, trigger_haptic_vibration = function() BUZZ = BUZZ + 1 end,
    get_controllers = function() return { 1, 2 } end, get_position = function(_, n) local p = n == 0 and HEAD or n == 1 and LH or RH return v3(p.x, p.y, p.z + NOW * 1e-7) end, get_transform = function() return { [2] = v3(0, 0, 1) } end }
-- the pad
PAD = 0 DEV = obj({ get_Button = function() return PAD end, set_Button = function(v) PAD = v end, get_ButtonDown = function() return PAD end, set_ButtonDown = function(v) PAD = v end })
THEPAD = obj({}, { Device = DEV }) BITS = { RStickPush = 512, RRight = 1024, RTrigTop = 256, LUp = 1, LDown = 2, LLeft = 4, LRight = 8, RLeft = 16, LTrigBottom = 32, Decide = 64, RDown = 128 }
function pad(before) PAD = before if PADHOOK then PADHOOK({ 0, THEPAD }) end return PAD end
-- the game's subtitle panel, as a tree: View > c_root > { c_other, c_line > { p_back, t_text } }
function gui(text_store) local V = { type = 0 }
    local function node(n, kids, extra) local o = { vis = true } local m = { get_Name = function() return n end, get_Child = function() return kids[1] end, get_Next = function() return o.next end, set_Visible = function(v) o.vis = v end,
        get_PlayState = function() return "IN_" .. n end, set_PlayState = function(s) o.state = s end, get_PlayFrame = function() return 1 end, set_PlayFrame = function() end, set_Position = function() end }
        for k, f in pairs(extra or {}) do m[k] = f end local x = obj(m) for i = 1, #kids - 1 do NODE[kids[i]].next = kids[i + 1] end NODE[x] = o o.name = n return x end
    NODE = NODE or {}
    V.text = node("t_text", {}, { get_Message = function() return V.msg or "" end, set_Message = function(s) V.msg = s end }) V.back = node("p_back", {}) V.other = node("c_other", {})
    V.view = node("view", { node("c_root", { V.other, node("c_line", { V.back, V.text }) }) }, { get_ViewType = function() return V.type end, set_ViewType = function(t) V.type = t end, set_Overlay = function() end, set_Detonemap = function() end })
    V.gui = obj({ get_View = function() return V.view end, get_Asset = function() return obj({}) end, get_Segment = function() return 1 end, get_RenderOutputID = function() return 0 end, set_Segment = function() end, set_RenderOutputID = function() end, set_Asset = function() end }) return V end
GAMEGUI = gui() LINE = obj({ get_TextElem = function() return GAMEGUI.text end, get_IsUse = function() return GAMEGUI.use == true end, set_IsUse = function(v) GAMEGUI.use = v end, get_RootPanel = function() return obj({ set_Visible = function() end }) end })
local H = obj({ get_Elem = function() return LINE end })
PANEL = obj({ get_GameObject = function() return obj({ ["getComponent(System.Type)"] = function() return GAMEGUI.gui end }) end, getEmptyMultiSubMessageUI = function() return GAMEGUI.use ~= true and H or nil end, getMessageUI = function() return H end, getInteractMessageUI = function() return nil end,
    ["startDisp(app.MessageLabelGUI.Handle, System.Guid, System.String, via.GameObject)"] = function(_, _, t) GAMEGUI.use, GAMEGUI.msg = true, t WORDS = (WORDS or "") .. "\n" .. t end, ["endedDisp(app.MessageLabelGUI.Element)"] = function() GAMEGUI.use = false end },
    { _Elements = obj({ get_Count = function() return 1 end, get_Item = function() return LINE end }) })
local MS = obj({}, { GUIGameObjectList = obj({ get_Count = function() return 1 end, get_Item = function() return obj({}, { MessageLabelComponent = PANEL }) end }) })
ValueType = { new = function(t) return t end }
sdk = { typeof = function(t) return t end, to_int64 = function(x) return x:get_address() end, to_managed_object = function(x) return x end,
    get_managed_singleton = function(n) return n == "app.MessageSystem" and MS or n == "app.PadManager" and obj({ get_activePad = function() return nil end, get_mergedPad = function() return THEPAD end }) or n == "app.MenuManager" and obj({ isOpenInventoryMenu = function() return BAG == true end }) or nil end,
    find_type_definition = function(n) if n == "app.InteractObjectBase" then return { get_method = function(_, m) return m == "isDispTargetKeyHelp" and "help" end } elseif n == "app.Pad" then return { get_method = function() return "pad" end } elseif n == "via.hid.GamePadButton" then return { get_field = function(_, b) return BITS[b] and { get_data = function() return BITS[b] end } end } elseif n == "System.Guid" then return n end end,
    hook = function(m, f, g) if m == "pad" then PADHOOK = f elseif m == "help" then HELP = { f, g } end end }
PRE = {} re = { on_pre_application_entry = function(n, f) PRE[#PRE + 1] = f end, on_frame = function(f) FRAMES[#FRAMES + 1] = f end, on_application_entry = function(n, f) ON[n] = ON[n] or {} table.insert(ON[n], f) end, on_draw_ui = function() end } draw = { text = function() end, world_to_screen = function() end }
json = { load_file = function() return nil end, dump_file = function() end }
state = { local_pos = HEAD, remote = { pos = THEM }, render_pos = THEM, remote_name = "Zed" } pstat = { downed = false, remote = { hp = 600, max = 1000, downed = false }, send_event = function() end }
MADE = {}
local function made(name) local o = { name = name } MADE[name] = o o.go = obj({ get_Transform = function() return obj({ set_Position = function(p) o.p = p end, set_Rotation = function(q) o.q = q end, set_LocalScale = function() end }) end, set_DrawSelf = function(v) o.shown = v end,
    createComponent = function(t) if t == "via.gui.GUI" then o.g = gui() return o.g.gui end return obj({}) end }) return o.go end
tracer = { crumb = function() end, crumb_idle = function() return true end }
CFG = { DEFAULT_NAME = "P", busy = { busy = false }, dw = {}, menu = {}, mbank = {}, tp = {}, EYE_HEIGHT = 1.6, marg = { jobs = JOBS }, mp = { say = function() return false end }, aim = { eye = { blocked = function(a, b) return b.z < -5 end } }, load = { holder = function() return "h" end },
    body = { go = BODY, xf = BODY, create = made, give_resource = function() end, follows = function() end, part_ready = function() return true end } }
function peer_present() return true end function say(t) end function chat_add(w, t) CHAT[#CHAT + 1] = w .. ": " .. t if CFG.vr and CFG.vr.heard then CFG.vr.heard(w, t) end end
function net_send(k, p) if k == 106 and p:sub(1, 2) == "f|" then FINGERS[#FINGERS + 1] = p elseif k == 106 then OUT[#OUT + 1] = p elseif k == 2 then KIND2[#KIND2 + 1] = p end end function net_on(k, f) NET[k] = f end
function player_object() return obj({ get_Transform = function() return ME end }) end
BAGLIST = { { id = "Herb", count = 3 }, { id = "HandgunBullet", count = 25 }, { id = "MagnumBullet", count = 1 }, { id = "DoorKey", count = 1 } }
THROWN = {} give = { last_ok = false, throw = function(id, n, x, y, z, t) THROWN[#THROWN + 1] = { id = id, n = n, x = x, y = y, z = z, t = t } return true end, item = function(id, n) GIVEN[#GIVEN + 1] = id .. " " .. n return true end, would_empty_entry = function(id, n) for _, e in ipairs(BAGLIST) do if e.id == id then return n >= e.count, e.count end end end }
items = { cat_cache = { Herb = 3, HandgunBullet = 2, MagnumBullet = 2, DoorKey = 4 } }
'''
def world():
    L = LuaRuntime(); L.execute(GAME); L.execute(turns); L.execute(play)
    L.execute('api = { CFG = CFG, chat_add = chat_add, enemy = {}, net_send = net_send, net_on = net_on, peer_present = peer_present, player_object = player_object, pstat = pstat, say = say, state = state, tracer = tracer, give = give, items = items, pings = {}, inventory_items = function() return BAGLIST end }')
    L.execute("ADDON = ...", ) if False else None
    L.globals().SRC = addon
    L.execute('assert(load(SRC))()(api)')
    L.execute('''function step(s) for _ = 1, math.floor((s or 0.02) / 0.02 + 0.5) do NOW = NOW + 0.02 for _, l in ipairs({ MYF, THEIRF }) do for _, b in pairs(l) do b.q = b.anim end end for _, f in ipairs(PRE) do f() end
        for _, f in ipairs(ON.PrepareRendering) do f() end for _, f in ipairs(FRAMES) do f() end local j = {} for k, x in ipairs(JOBS) do j[k] = x end for k = #JOBS, 1, -1 do JOBS[k] = nil end for _, x in ipairs(j) do x() end for _, f in ipairs(ON.LockScene) do f() end end end
      function at(h, x, y, z) h.x, h.y, h.z = x, y, z end''')
    return L
L = world(); E = L.eval; X = L.execute
X("step(15)")
ok(E("CFG.vr.x.tag.path ~= nil and MADE.re7mp_vr_tag_them ~= nil and MADE.re7mp_vr_tag_them.shown"), "the floating name is made after a subtitle was up")
ok(E("MADE.re7mp_vr_tag_them.g.msg == 'Zed  [||||||....]' and MADE.re7mp_vr_tag_them.g.type == 1"), "it says name and health, and stands in the world")
ok(E("NODE[MADE.re7mp_vr_tag_them.g.back].vis == false and NODE[MADE.re7mp_vr_tag_them.g.other].vis == false and NODE[MADE.re7mp_vr_tag_them.g.text].vis and NODE[GAMEGUI.back].vis"), "only its one line is on; the game's own panel is untouched")
X("pstat.remote.downed = true step(0.5)"); ok(E("MADE.re7mp_vr_tag_them.g.msg:find('DOWN') ~= nil"), "down is said"); X("pstat.remote.downed = false step(0.5)")
# reload
X("THEM.z = -6 at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1)")
ok(E("CFG.vrplay.mine == 'handgun' and OUT[#OUT] == 'm|handgun'"), "left hip + grip: a magazine, told to the other game")
X("at(LH, 0.25, 1.05, -0.15) step(0.02)"); ok(E("pad(0) == 16 and CFG.vrplay.mine == nil and OUT[#OUT] == 'm|in'"), "at the gun: the game's reload button, once")
X("step(0.3)"); ok(E("pad(0) == 0"), "and let go again"); X("GL = false step(0.1)")
X("at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1) GL = false step(0.1)"); ok(E("pad(0) == 0 and OUT[#OUT] == 'm|0' and CFG.vr.x.n.mags_dropped == 1"), "let go elsewhere: nothing happens")
# holsters
X("at(LH, -0.3, 0.9, 0.3) at(RH, 0.2, 0.85, -0.05) step(0.1) GR = true step(0.02)"); ok(E("pad(32) == 8"), "right hip + grip: weapon cross right, without aiming meanwhile")
X("step(2) GR = false step(0.1) GR = true step(0.02)"); ok(E("pad(32) == 32"), "the same weapon again: the grip only aims")
X("GR = false at(RH, 0.25, 1.5, 0.3) step(0.1) GR = true step(0.02)"); ok(E("pad(32) == 32"), "behind the back stays REFramework's healing"); X("GR = false at(RH, 0.3, 1.1, -0.3) step(0.1)")
# point
X("at(LH, -0.1, 1.5, -0.6) step(0.1) GL = true step(0.9)"); ok(E("#KIND2 == 1 and OUT[#OUT]:sub(1,2) == 'p|' and MADE.re7mp_vr_tag_spot ~= nil"), "pointing: marker for them, HERE for both"); X("step(2)"); ok(E("#KIND2 == 1"), "once per grip"); X("GL = false step(0.1)")
# pass
X("THEM.z = -1 at(LH, -0.1, 1.25, -0.15) step(0.1) GL = true step(0.1)"); ok(E("CFG.vrplay.mine == 'herb'"), "chest + grip: healing first")
X("A = true step(0.1)"); ok(E("CFG.vrplay.mine == 'handgun' and pad(64) == 0"), "A: the next one, and A does not reach the game")
X("A = false step(0.1) A = true step(0.1) A = false step(0.1)"); ok(E("CFG.vrplay.mine == 'herb'"), "neither the last bullet nor a key is offered")
X("GL = false step(0.1)"); ok(E("#GIVEN == 0"), "let go at the chest: it stays")
X("step(0.1) GL = true step(0.1) at(LH, 0, 1.3, -0.7) step(0.1) GL = false step(0.1)"); ok(E("#GIVEN == 1 and GIVEN[1] == 'Herb 1'"), "let go at the other player: given")
X("BAG = true step(0.3) at(LH, -0.1, 1.25, -0.15) GL = true step(0.3)"); ok(E("CFG.vrplay.mine == nil"), "nothing while the inventory is open"); X("BAG = false GL = false step(0.5)")
# a load
X("CFG.busy.busy = true step(0.2) CFG.busy.busy = false step(1)"); ok(E("CFG.vr.errors == 0 and next(CFG.vr.x.err) == nil and CFG.vrplay.errors == 0"), "no error anywhere, a load included: " + str(E("CFG.vr.last_error or CFG.vr.x.last_error or CFG.vrplay.last_error")))
# two VR players, both hands meet
W = [world(), world()]
def both(code):
    for w in W: w.execute(code)
def swap():
    for a, b in ((0, 1), (1, 0)):
        for m in list(W[a].eval("OUT").values()): W[b].globals().NET[106](m)
    both("for k = #OUT, 1, -1 do OUT[k] = nil end")
both("step(1)"); swap()
for k in range(20):
    both(f"at(RH, 0, 1.4, {-0.2 - 0.03 * k if k < 11 else -0.5}) at(TR2, 0, 1.4, {-0.8 + 0.03 * k if k < 11 else -0.5}) step(0.02)")
ok(all(w.eval("CFG.vrplay.n.touches + CFG.vrplay.n.touches_heard") == 1 for w in W), "two VR players: one high five in each game"); swap()
ok(all(w.eval("CFG.vrplay.n.touches + CFG.vrplay.n.touches_heard") == 1 for w in W), "and the message about it does not make a second one")
W[0].execute("at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1)"); swap(); W[1].execute("step(0.1)")
ok(W[1].eval("CFG.vrplay.theirs == 'handgun' and MADE.re7mp_vr_handgun.shown == true"), "the other one sees the magazine in the hand")
W[1].execute("step(4)"); ok(W[1].eval("MADE.re7mp_vr_handgun.shown == false"), "nothing heard any more: it is gone")
L = world(); L.execute("__vr_x = 1 THEM.z = -6 step(6) at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1)"); ok(L.eval("CFG.vrplay.mine == nil and CFG.vr.x.other"), "VR Reloaded there: my reloading and holsters stay off")
# (13.190) held out, and fingers
def pair():
    a, b = world(), world(); a.execute("step(1)"); b.execute("step(1)"); return a, b
def send(a, b):
    for k in ("OUT", "FINGERS"):
        for m in list(a.eval(k).values()): b.globals().NET[106](m)
        a.execute(f"for k = #{k}, 1, -1 do {k}[k] = nil end")
a, b = pair()
a.execute("at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1) at(LH, -0.1, 1.3, -0.25) step(0.5)")
ok(a.eval("CFG.vrplay.out == nil and CFG.vrplay.mine == 'handgun'"), "a magazine in the hand, near me: not offered")
a.execute("for k = #OUT, 1, -1 do OUT[k] = nil end at(LH, -0.1, 1.3, -0.6) step(0.5)")
ok(a.eval("CFG.vrplay.out ~= nil and #GIVEN == 0 and CFG.vr.x.hold ~= nil"), "reached out towards them: held out, nothing given yet")
send(a, b)
ok(b.eval("CFG.vrplay.offer ~= nil and CFG.vrplay.offer.n == 10 and CFG.vrplay.offer.kind == 'handgun'"), "the other game knows what and how many")
b.execute("BARS = {} CFG.padkeys = { bar = function(t) BARS[#BARS + 1] = t end, word = function(a) return a end } CFG.vrplay.take_step(NOW, true, 1000) NOW = NOW + 0.5 CFG.vrplay.take_step(NOW, true, 1000)")
ok(b.eval("#OUT == 0 and BARS[1]:find('Hold F to take') ~= nil"), "flat screen: the bar stands there; a button that was down already is no answer")
b.execute("CFG.vrplay.take_step(NOW, false, 1000) CFG.vrplay.take_step(NOW, true, 1000) NOW = NOW + 0.5 CFG.vrplay.take_step(NOW, true, 1000)")
ok(b.eval("#OUT == 1 and OUT[1]:sub(1, 2) == 'g|'"), "held: taken, asked once")
send(b, a); a.execute("step(0.1)")
ok(a.eval("#GIVEN == 1 and GIVEN[1] == 'HandgunBullet 10' and CFG.vr.x.hold == nil and CFG.vrplay.out == nil"), "the giver gives it, once, and the hand is empty")
send(a, b); ok(b.eval("CFG.vrplay.offer == nil"), "and the offer is gone there"); a.globals().NET[106]("g|1"); a.execute("step(0.2)"); ok(a.eval("#GIVEN == 1"), "a late second answer gives nothing")
a, b = pair()
a.execute("at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1) at(LH, -0.1, 1.3, -0.6) step(0.5)"); send(a, b)
b.execute("at(TL, 0.1, 1.3, -0.4) at(LH, -0.3, 1.0, 0) at(RH, 0.1, 1.3, -0.35) step(0.1) GR = true step(0.1)")
ok(b.eval("OUT[#OUT]:sub(1, 2) == 'g|' and CFG.vr.x.n.draws == 0 and CFG.vrplay.n.touches == 0"), "in VR: my hand closes on theirs: taken, no holster and no fist bump"); send(b, a); a.execute("step(0.1)"); ok(a.eval("#GIVEN == 1"), "and given")
a, b = pair()
a.execute("at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1) at(LH, -0.1, 1.3, -0.6) step(0.5) at(LH, -0.1, 1.2, -0.1) step(0.8)"); ok(a.eval("OUT[#OUT] == 'o|0' and CFG.vr.x.hold ~= nil and #GIVEN == 0"), "the hand back: no offer any more, the magazine still in it")
a.execute("GL = false step(0.2) grip_gun(-1) step(1.5)"); ok(a.eval("CFG.vrplay.way == 1 and CFG.vrplay.learned ~= nil"), "the way the fingers close is learned from the gun hand")
a.execute("THEM.z = -6 at(LH, -0.45, 1.25, -0.2) GL, LT = true, true step(0.6)"); send(a, b); b.execute("step(0.4)")
ok(a.eval("bend(MYF, 'L_MiddleF2') > 80 and bend(MYF, 'L_IndexF2') > 80 and bend(MYF, 'L_Thumb3') == 0"), "grip + trigger: thumbs up on my own hand")
ok(b.eval("bend(THEIRF, 'L_MiddleF2') > 80 and bend(THEIRF, 'L_Thumb3') == 0"), "and on my body in the other game")
a.execute("LT = false step(0.6)"); ok(a.eval("bend(MYF, 'L_IndexF2') == 0 and bend(MYF, 'L_MiddleF2') > 80"), "grip alone: the index finger points")
ok(a.eval("bend(MYF, 'R_MiddleF2') == -57"), "the hand with the gun stays the game's")
a.execute("at(LH, -0.1, 1.5, -0.6) LT = true step(1)"); ok(a.eval("#KIND2 == 0"), "a thumbs up with the arm out is no ping")
a.execute("GL, LT = false, false step(0.5)"); ok(a.eval("bend(MYF, 'L_MiddleF2') == 0 and FINGERS[#FINGERS] == 'f|0'"), "let go: the animation has the hand again")
c = world(); c.execute("grip_gun(1) THEM.z = -6 step(1.5) at(LH, -0.45, 1.25, -0.2) GL = true step(0.6)"); ok(c.eval("bend(MYF, 'L_MiddleF2') < -80"), "a skeleton that closes the other way is followed")
for w in (a, b, c): ok(w.eval("next(CFG.vr.x.err) == nil and CFG.vr.errors == 0 and CFG.vrplay.errors == 0 and CFG.vrplay.finger_errors == nil"), "no errors " + str(w.eval("CFG.vr.x.last_error or CFG.vr.last_error or CFG.vrplay.last_error")))
# (13.191) thrown
ROOM = "CFG.aim.eye.blocked = function(a, b) return b.y < FLOOR or b.z < -5 end FLOOR = 0 "
SWING = "at(LH, -0.2, 0.85, -0.05) step(0.1) GL = true step(0.1) at(LH, -0.2, 1.3, -0.1) step(0.3) for k = 1, 6 do at(LH, -0.2, 1.3 + 0.02 * k, -0.1 - %s * k) step(0.02) end GL = false step(0.02) "
a, b = pair(); a.execute(ROOM + "THEM.z = -4 " + SWING % "0.08")
ok(a.eval("#THROWN == 1 and THROWN[1].id == 'HandgunBullet' and THROWN[1].n == 10 and math.abs(THROWN[1].y - 0.03) < 0.02 and THROWN[1].z < -2 and THROWN[1].z > -5"), "swung and let go: 10 rounds, on the floor in front")
ok(a.eval("#GIVEN == 0 and CFG.vr.x.hold == nil and OUT[#OUT]:sub(1, 10) == 'a|handgun|'"), "not a gift as well, and the other game is told")
send(a, b); b.execute("step(0.2)"); ok(b.eval("CFG.vrplay.air.theirs ~= nil and MADE.re7mp_vr_handgun.shown == true and MADE.re7mp_vr_handgun.p.z < -0.7"), "it is seen flying there"); b.execute("step(3)"); ok(b.eval("MADE.re7mp_vr_handgun.shown == false"), "and gone when it has landed")
a, b = pair(); a.execute(ROOM + "THEM.z = -4 " + SWING % "0.005"); ok(a.eval("#THROWN == 0 and CFG.vr.x.n.mags_dropped == 1"), "let go slowly: no throw")
a, b = pair(); a.execute(ROOM + "FLOOR = -9 THEM.z = -4 " + SWING % "0.08"); ok(a.eval("#THROWN == 0 and CFG.vr.x.n.not_thrown == 1"), "a pit: it stays with me")
for w in (a, b): ok(w.eval("next(CFG.vr.x.err) == nil and CFG.vr.errors == 0 and CFG.vrplay.errors == 0"), "no errors " + str(w.eval("CFG.vr.x.last_error or CFG.vrplay.last_error")))
# the bag: the real give.throw
k = src.index("function give.throw("); body = src[k:src.index("\ngive.item = give_item", k)]
L = LuaRuntime(); L.execute("""NOW = 1 os = { clock = function() return NOW end } BAG, NOTES, TAKE = 25, {}, true CFG = { friend = { present = function() return false end }, marg = { jobs = {} } }
 function peer_present() return true end function inventory_object() return {} end function give_note(t) NOTES[#NOTES + 1] = t end
 function call_str(_, m, id, n, last) assert(m == "reduceItem" and last == true) if TAKE then BAG = BAG - n end return true, "true" end
 give = { ground = true, droppable = function() return true end, would_empty_entry = function(_, n) return n >= BAG end, total_of = function() return BAG, true end, trail = function() end, crumb = function() end, clean = function() end }
 function job() local j = table.remove(CFG.marg.jobs) if j then j() end end """ + body)
ok(L.eval("give.throw('B', 10, 1, 2, 3, 1.5) == true and BAG == 25"), "the bag is not touched from the frame"); L.execute("job()")
ok(L.eval("BAG == 15 and give.pending_drop.spot.y == 2 and math.abs(give.pending_drop.at - 2.3) < 1e-6"), "out of the bag in the game's turn, on the ground when it lands")
ok(L.eval("(give.throw('B', 1, 1, 2, 3, 1)) == false"), "one at a time"); ok(L.eval("(function() give.pending_drop = nil return (give.throw('B', 15, 1, 2, 3, 1)) == false end)()"), "never the last ones")
L.execute("TAKE = false give.throw('B', 5, 1, 2, 3, 1) job()"); ok(L.eval("give.pending_drop == nil and #NOTES == 1"), "did not leave the bag: nothing is put on the ground (no doubling)")
# (13.192) the torch and the wrist
LAMP = """
local VH = CFG.vrhands
CAMQ = { w = 1, x = 0, y = 0, z = 0 }
CAMX = obj({ get_Rotation = function() return CAMQ end, get_Position = function() return HEAD end, get_Child = function() return LX end, get_Next = function() return nil end, get_GameObject = function() return CAMGO end })
CAMGO = obj({ get_Transform = function() return CAMX end, get_Components = function() return { get_elements = function() return {} end } end, get_Name = function() return "cam" end })
-- the torch hangs on the camera, its light goes along its +Z (so it is turned half round)
LQ, LP = { w = 0, x = 0, y = 1, z = 0 }, { x = 0.1, y = 0, z = 0 }
LX = obj({ get_LocalRotation = function() return LQ end, set_LocalRotation = function(q) LQ = q end, get_LocalPosition = function() return LP end, set_LocalPosition = function(p) LP = p end,
  get_Rotation = function() return VH.mul(CAMQ, LQ) end, set_Rotation = function(q) LQ = VH.mul(VH.inv(CAMQ), q) end, get_Position = function() return { x = HEAD.x + LP.x, y = HEAD.y + LP.y, z = HEAD.z + LP.z } end,
  set_Position = function(p) LP = { x = p.x - HEAD.x, y = p.y - HEAD.y, z = p.z - HEAD.z } end, get_Child = function() return nil end, get_Next = function() return nil end, get_GameObject = function() return LGO end })
LAMPON = true
local td = { get_full_name = function() return "via.render.SpotLight" end, get_method = function(_, n) return n:find("Intensity$") and not n:find("Vol") or n == "set_ShadowEnable" end }
LC = obj({ get_Enabled = function() return LAMPON end, get_Intensity = function() return 7 end }) LC.get_type_definition = function() return td end
LGO = obj({ get_Transform = function() return LX end, get_Components = function() return { get_elements = function() return { LC } end } end, get_DrawSelf = function() return true end, get_Name = function() return "HandLight" end })
sdk.get_primary_camera = function() return obj({ get_GameObject = function() return CAMGO end }) end
CFG.mold = { items = function(a) return a and a.get_elements(a) end }
-- a made object whose component takes the torch's numbers
local old = CFG.body.create
CFG.body.create = function(n) if n ~= "re7mp_vr_light" then return old(n) end LIGHT = {} return obj({ get_Transform = function() return obj({ set_Position = function(p) LIGHT.p = p end, set_Rotation = function(q) LIGHT.q = q end }) end, set_DrawSelf = function(v) LIGHT.shown = v end,
  createComponent = function() return obj({ set_Intensity = function(v) LIGHT.power = v end, set_ShadowEnable = function(v) LIGHT.shadow = v end }) end }) end
function beam() local d = CFG.vrplay.turned(VH.mul(CAMQ, LQ), { x = 0, y = 0, z = 1 }) return string.format("%.1f %.1f %.1f", d.x + 0.001, d.y + 0.001, d.z + 0.001) end
function home() return math.abs(LQ.y) > 0.9999 and math.abs(LP.x - 0.1) < 1e-6 and math.abs(LP.z) < 1e-6 end
"""
a, b = pair(); a.execute(LAMP + "THEM.z = -6 at(LH, -0.3, 1.1, -0.3) step(3)"); b.execute(LAMP)
ok(a.eval("CFG.vrplay.lamp.c ~= nil and CFG.vrplay.lamp.c.axis.z == 1"), "the torch is found by where it shines, and its axis")
ok(a.eval("beam()") == "1.0 0.0 0.0" and a.eval("math.abs(LP.z + 0.3) < 0.01 and OUT[#OUT] == 'l|h'"), "it shines along the left hand's fingers, from the hand: " + a.eval("beam()"))
a.execute("CAMQ = { w = math.cos(0.3), x = 0, y = math.sin(0.3), z = 0 } step(0.1)"); ok(a.eval("beam()") == "1.0 0.0 0.0", "my head turns: the beam stays with the hand")
a.execute("CAMQ = { w = 1, x = 0, y = 0, z = 0 } step(0.1)"); send(a, b); b.execute("step(3)"); send(a, b); b.execute("CFG.vrplay.receive('l|h') step(0.2)")
ok(b.eval("LIGHT ~= nil and LIGHT.power == 7 and LIGHT.shadow == false and LIGHT.shown == true"), "the other game makes a light with its own torch's numbers"); b.execute("step(4)"); ok(b.eval("LIGHT.shown == false"), "nothing heard any more: it is out")
a.execute("re8vr.was_gripping_weapon = true step(0.5)"); ok(a.eval("beam()") == "0.0 0.0 -1.0" and a.eval("OUT[#OUT] == 'l|g'"), "both hands on the gun: along the gun"); a.execute("re8vr.was_gripping_weapon = false step(0.1)")
a.execute("CFG.vr.x.set.torch = false step(0.6)"); ok(a.eval("home() and OUT[#OUT] == 'l|0'"), "switched off: the game's own torch, exactly where it was")
a.execute("step(12) pstat.hp, pstat.max = 500, 1000 GUN.m['getWeaponGunSaveData()'] = function() return obj({}, { BulletInfoList = { get_elements = function() return { obj({}, { LoadNum = 7 }) } end } }) end at(LH, 0, 1.55, -0.4) step(2)")
ok(a.eval("MADE.re7mp_vr_tag_wrist ~= nil and MADE.re7mp_vr_tag_wrist.shown and MADE.re7mp_vr_tag_wrist.g.msg == 'You  [|||||.....]   7 + 25'"), "looking at the left wrist: health, loaded + spare: " + str(a.eval("MADE.re7mp_vr_tag_wrist and MADE.re7mp_vr_tag_wrist.g.msg")))
ok(a.eval("MADE.re7mp_vr_tag_wrist2.shown and MADE.re7mp_vr_tag_wrist2.g.msg:sub(1, 3) == 'Zed'"), "and the other player above it")
a.execute("at(LH, -0.3, 0.8, 0) step(0.6)"); ok(a.eval("MADE.re7mp_vr_tag_wrist.shown == false"), "hand down: gone")
a.execute("CFG.busy.busy = true step(0.2) CFG.busy.busy = false step(1)")
for w in (a, b): ok(w.eval("next(CFG.vr.x.err) == nil and CFG.vr.errors == 0 and CFG.vrplay.errors == 0 and CFG.vrplay.light_errors == nil"), "no errors " + str(w.eval("CFG.vr.x.last_error or CFG.vr.last_error or CFG.vrplay.last_error")))
# (13.193) used by hand, healing, feeling
HANDS = """
HIS = { update_player_gestures = function(self) SAW = self.inventory end } RE8VR = {} setmetatable(re8vr, { __index = function(_, k) return HIS[k] end }) --[[ as measured in the game on 1 Jan: what is put into the table RE8VR is never looked at ]] re8vr.inventory = "bag"
function thing(tn, x, y, z) local o = obj({ get_GameObject = function() return obj({ get_Name = function() return "thing" end, get_Transform = function() return obj({ get_Position = function() return { x = x, y = y, z = z } end }) end }) end })
  o.get_type_definition = function() return { get_full_name = function() return tn end } end return o end
function shown(o) HELP[1]({ 0, o }) HELP[2]({ get_address = function() return 1 end }) end
function look(o, s) for _ = 1, math.floor(s / 0.02 + 0.5) do shown(o) step(0.02) end end
"""
def hands():
    w = world(); w.execute(HANDS + "WEAP = re8vr.weapon re8vr.weapon = nil THEM.z = -6 step(1)"); return w
a = hands(); a.execute("HERB = thing('app.InteractItem', -0.3, 1.0, -0.5) at(LH, -0.3, 1.1, -0.2) look(HERB, 0.2)")
ok(a.eval("pad(0) == 0"), "looked at, the hand not there: nothing"); a.execute("at(LH, -0.3, 1.05, -0.45) look(HERB, 0.5)"); ok(a.eval("pad(0) == 0"), "an item is not taken by touching it")
a.execute("GL = true look(HERB, 0.04)"); ok(a.eval("pad(32) == 192 and CFG.vr.x.n.used == 1 and CFG.vr.x.hold == nil"), "grip on it: the game's use button, no magazine or item of mine as well")
a.execute("look(HERB, 1.5)"); ok(a.eval("CFG.vr.x.n.used == 1 and pad(0) == 0"), "once"); a.execute("GL = false look(HERB, 0.1)")
a.execute("CFG.aim.eye.blocked = function(o, b) return b.z < -0.5 end BTN = thing('app.InteractSendFsm', 0.3, 1.2, -0.6) at(RH, 0.3, 1.2, -0.2) look(BTN, 1.3) for k = 1, 6 do at(RH, 0.3, 1.2, -0.2 - 0.055 * k) look(BTN, 0.02) end")
ok(a.eval("CFG.vr.x.n.used == 2"), "a button: pushed without the grip"); a.execute("look(BTN, 2)"); ok(a.eval("CFG.vr.x.n.used == 2"), "resting on it does not push again")
a.execute("step(1) DOOR = thing('app.InteractDoor', -0.9, 1.0, -0.6) at(LH, -0.2, 1.2, -0.2) look(DOOR, 1.3) for k = 1, 6 do at(LH, -0.2, 1.2, -0.2 - 0.055 * k) look(DOOR, 0.02) end"); ok(a.eval("CFG.vr.x.n.used == 3"), "a door: pushed anywhere on it, its place is the hinge")
a.execute("function shove(n) re8vr.weapon = WEAP at(RH, 0.3, 1.2, -0.1) look(BTN, 1.5) for k = 1, 6 do at(RH, 0.3, 1.2, -0.1 - n * k) re8vr.last_muzzle_pos = { x = 0.3, y = 1.2, z = RH.z - 0.25 } look(BTN, 0.02) end end state.gun_shot_at = NOW + 1.4 shove(0.03)"); ok(a.eval("CFG.vr.x.n.used == 3"), "gun in that hand, just fired: no push")
a.execute("at(RH, 0.3, 1.2, -0.1) re8vr.last_muzzle_pos.z = -0.35 look(BTN, 1) state.gun_shot_at = nil shove(0.03)"); ok(a.eval("CFG.vr.x.n.used == 4"), "pushed with the gun, the muzzle first")
a.execute("HERB = thing('app.InteractItem', 0.3, 1.0, -0.5) at(RH, 0.3, 1.2, -0.4) look(HERB, 1.5) GR = true look(HERB, 0.1)"); ok(a.eval("CFG.vr.x.n.used == 4"), "aiming a little way off an item does not take it")
a.execute("GR = false at(RH, 0.3, 1.05, -0.45) look(HERB, 0.2) GR = true look(HERB, 0.1)"); ok(a.eval("CFG.vr.x.n.used == 5"), "the gun hand right at it, grip: taken")
b = hands(); b.execute("re8vr.weapon = WEAP BAGLIST[#BAGLIST + 1] = { id = 'RemedyM', count = 1 } at(RH, 0.1, 1.1, -0.35) at(LH, -0.2, 1.25, -0.15) step(0.1) GL = true step(0.1) CHEST1 = CFG.vr.x.hold and CFG.vr.x.hold.list[1].mine GL = false step(0.1) N = BUZZ at(LH, -0.12, HEAD.y - 0.12, HEAD.z + 0.18) step(0.1) FELT = BUZZ - N GL = true step(0.1)")
ok(b.eval("not CHEST1 and FELT == 1"), "my last bottle is not at the chest; a tick behind the head")
ok(b.eval("CFG.vrplay.mine == 'medicine' and CFG.vr.x.hold.list[1].mine == true"), "left hand behind the head + grip: my last bottle, for me only")
b.execute("at(LH, 0.1, 1.22, -0.35) step(0.3)"); ok(b.eval("pad(0) == 0"), "just begun to pour: not yet"); b.execute("step(0.26)"); ok(b.eval("pad(0) == 256 and CFG.vr.x.hold == nil and CFG.vrplay.mine == nil"), "poured over the right arm: the game's heal button")
b.execute("re8vr:update_player_gestures()"); ok(b.eval("SAW == nil and re8vr.inventory == 'bag'"), "REFramework's gesture over the shoulder finds no bottle, and its inventory is given back")
b.execute("CFG.vr.x.set.heal = false re8vr:update_player_gestures()"); ok(b.eval("SAW == 'bag'"), "mine switched off: its own works as before")
b.execute("GL = false pstat.hp, pstat.max = 900, 1000 step(0.5) N = BUZZ pstat.hp = 700 step(0.1)"); ok(b.eval("BUZZ == N + 2"), "a blow is felt in both hands"); b.execute("N = BUZZ state.gun_shot_n = 1 step(0.1)"); ok(b.eval("BUZZ == N + 1"), "a shot in the hand with the gun")
b.execute("pstat.hp = 200 step(0.1) N = BUZZ step(2.3)"); ok(b.eval("BUZZ - N >= 6 and BUZZ - N <= 12"), "low health: a heartbeat")
d = hands(); d.execute("""FLAG, OR = false, { x = 0, y = HEAD.y, z = 0 } vrmod.get_standing_origin = function() return { x = OR.x, y = OR.y, z = OR.z } end vrmod.set_standing_origin = function(_, o) OR = o end
CFG.vr.x.crouching = function() return FLAG end TOP = HEAD.y
function go(s) for _ = 1, math.floor(s / 0.02 + 0.5) do local was = PRS step(0.02) PRS = (pad(0) & 1024) ~= 0 if PRS and not was then FLAG = not FLAG end ROK = ROK or (PAD & 512) ~= 0 end end go(1)""")
ok(d.eval("not FLAG and not ROK"), "standing: no crouch"); d.execute("HEAD.y = TOP - 0.5 go(3)"); ok(d.eval("FLAG and ROK and CFG.vr.x.DUCK_KEYS[CFG.vr.x.ducked.key] == 'RRight' and math.abs(TOP - 0.4 - OR.y) < 0.01"), "ducked: the first button did nothing, the second is the one; the view lifted")
d.execute("go(3)"); ok(d.eval("FLAG"), "stays down"); d.execute("HEAD.y = TOP go(2)"); ok(d.eval("not FLAG and math.abs(OR.y - TOP) < 0.01"), "up again, the view's height as before"); d.execute("FLAG = true go(3)"); ok(d.eval("FLAG"), "crouched with the button: left alone")
# (13.195) hands at walls: a plane, hands with knuckles, REFramework's arm call
WALL = """
re8vr.weapon = nil WN, WD = { x = 0, y = 0, z = 1 }, -0.5 function side(p) return p.x * WN.x + p.y * WN.y + p.z * WN.z - WD end CFG.aim.eye.blocked = function(a, b) return side(b) < 0 end
local P, VH = CFG.vrplay, CFG.vrhands
HND = { l = { p = {}, q = { w = 1, x = 0, y = 0, z = 0 } }, r = { p = {}, q = { w = 1, x = 0, y = 0, z = 0 } } } SCENE = 0
KN = { l = { IndexF1 = { x = .09, y = 0, z = .03 }, MiddleF1 = { x = .09, y = 0, z = .01 }, PinkyF1 = { x = .08, y = 0, z = -.04 } }, r = { IndexF1 = { x = -.09, y = 0, z = -.03 }, MiddleF1 = { x = -.09, y = 0, z = -.01 }, PinkyF1 = { x = -.08, y = 0, z = .04 } } }
function knuckle(m, n) local h, k = HND[m], n == "Hand" and { x = 0, y = 0, z = 0 } or KN[m][n] local t = P.turned(h.q, k) return { x = h.p.x + t.x, y = h.p.y + t.y, z = h.p.z + t.z } end
JJ = {} XF = obj({ getJointByName = function(n) if n == "Head" then return nil end local m, k = n:sub(1, 1):lower(), n:sub(3) if k ~= "Hand" and not KN[m][k] then return nil end
  JJ[n] = JJ[n] or obj({ get_Position = function() return knuckle(m, k) end, get_Rotation = function() return HND[m].q end }) return JJ[n] end })
CFG.vr.rig = function() return { l = XF:call("getJointByName", "L_Hand"), r = XF:call("getJointByName", "R_Hand") }, XF end
GOAL = { l = { p = {} , q = {} }, r = { p = {}, q = {} } } OFFQ = P.about_z(0.6) -- (the goal's axes are not the joint's)
for m, n in pairs({ l = "left", r = "right" }) do local g = GOAL[m]
  re8vr[n .. "_hand_ik_transform"] = obj({ get_Position = function() return g.p end, get_Rotation = function() return g.q end, set_Position = function(v) g.p = { x = v.x, y = v.y, z = v.z } end, set_Rotation = function(q) g.q = { w = q.w, x = q.x, y = q.y, z = q.z } end })
  re8vr[n .. "_hand_ik"] = obj({ calc = function() HND[m].p, HND[m].q = g.p, VH.mul(g.q, OFFQ) end }) end
re8vr.set_hand_joints_to_tpose = function() end
CTRL = { l = P.about_z(0.3), r = P.about_z(-0.3) }
HIS.update_hand_ik = function(self) for m, h in pairs({ l = LH, r = RH }) do GOAL[m].p, GOAL[m].q = { x = h.x, y = h.y, z = h.z }, CTRL[m] end
  self.last_left_hand_position, self.last_right_hand_position = { x = LH.x, y = LH.y, z = LH.z }, { x = RH.x, y = RH.y, z = RH.z } self.left_hand_ik:call("calc") self.right_hand_ik:call("calc") end
CFG.vr.x.own_arms()
function run(s) for _ = 1, math.floor(s / 0.02 + 0.5) do re8vr:update_hand_ik() re8vr:update_hand_ik() step(0.02) end re8vr:update_hand_ik() end
function palm(m) local a, i, l = knuckle(m, "Hand"), knuckle(m, "IndexF1"), knuckle(m, "PinkyF1") local M = knuckle(m, "MiddleF1")
  local f, o = { x = M.x - a.x, y = M.y - a.y, z = M.z - a.z }, { x = i.x - l.x, y = i.y - l.y, z = i.z - l.z }
  local c = P.unit({ x = f.y * o.z - f.z * o.y, y = f.z * o.x - f.x * o.z, z = f.x * o.y - f.y * o.x }) local s = m == "l" and -1 or 1
  return s * (c.x * WN.x + c.y * WN.y + c.z * WN.z), P.unit(f).y end -- (1 = the palm looks into the wall)
"""
e = hands(); e.execute(WALL + "at(LH, -0.2, 1.3, -0.25) at(RH, 0.2, 1.3, -0.25) run(0.5)")
ok(e.eval("CFG.vr.x.arms_why == 'wrapped' and not CFG.vr.x.wall.l and math.abs(HND.l.p.z + 0.25) < 0.001"), "away from the wall: the arm is REFramework's")
e.execute("at(LH, -0.2, 1.3, -0.7) run(0.02) at(LH, -0.2, 1.3, -0.42) run(0.5) at(LH, -0.2, 1.3, -0.7) at(RH, 0.2, 1.3, -0.45) run(0.5)")
ok(e.eval("math.abs(side(HND.l.p) - 0.045) < 0.004 and math.abs(side(HND.r.p) - 0.045) < 0.004"), "pushed 20 cm through: both hands stay at the wall")
ok(e.eval("palm('l') > 0.99 and palm('r') > 0.99 and select(2, palm('l')) > 0.3 and select(2, palm('r')) > 0.3"), "both palms flat on it, fingers up %s" % str(e.eval("string.format('%.2f %.2f', palm('l'), palm('r'))")))
ok(e.eval("CFG.vrplay.f_text == nil or CFG.vrplay.f_mine ~= nil"), "fingers straight")
e.execute("GL = true run(0.5)"); ok(e.eval("side(HND.l.p) > 0.055 and palm('l') < 0.9"), "grip: a closed hand is only stopped"); e.execute("GL = false run(0.4)")
e.execute("LASTZ, JUMP = nil, 0 for k = 0, 40 do at(LH, -0.2, 1.3, -0.5 + k * 0.006) run(0.02) local z = HND.l.p.z if LASTZ then JUMP = math.max(JUMP, math.abs(z - LASTZ)) end LASTZ = z end"); ok(e.eval("JUMP < 0.03 and not CFG.vr.x.wall.l and math.abs(HND.l.p.z - LH.z) < 0.001"), "taken away: no jump (%s m)" % str(e.eval("JUMP")))
e.execute("WN = CFG.vrplay.unit({ x = 1, y = 0, z = 1 }) WD = -0.45 at(LH, -0.3, 1.3, -0.30) run(0.4) at(LH, -0.35, 1.3, -0.5) at(RH, 0.3, 1.2, 0) run(0.5)"); ok(e.eval("math.abs(side(HND.l.p) - 0.045) < 0.01 and palm('l') > 0.99"), "a slanted wall: the palm turns with it %s" % str(e.eval("string.format('%.3f %.2f', side(HND.l.p), palm('l'))")))
e.execute("re8vr.was_gripping_weapon = true run(0.1)"); ok(e.eval("not CFG.vr.x.wall.l"), "both hands on the gun: left alone")
e.execute("""re8vr.was_gripping_weapon = false WN, WD = { x = 0, y = 0, z = 1 }, -0.5 at(LH, -0.2, 1.3, -0.2) BP = { x = -0.2, y = 1.3, z = -0.49 } local BJ = obj({ get_Name = function() return "push_button_01" end, get_Position = function() return BP end, set_Position = function(v) BP = { x = v.x, y = v.y, z = v.z } end })
CFG.mold = CFG.mold or {} CFG.mold.items = function(x) return x end BXF = obj({ get_Joints = function() return { BJ } end, get_Parent = function() return nil end, get_Position = function() return { x = -0.2, y = 1.3, z = -0.49 } end })
B2 = obj({ get_GameObject = function() return obj({ get_Name = function() return "sm_Button" end, get_Transform = function() return BXF end }) end }) B2.get_type_definition = function() return { get_full_name = function() return "app.InteractSendFsm" end } end
function push(z, s) at(LH, -0.2, 1.3, z) for _ = 1, math.floor(s / 0.02 + 0.5) do shown(B2) run(0.02) end end U0 = CFG.vr.x.n.used or 0 push(-0.2, 1) for k = 1, 25 do push(-0.2 - k * 0.0025, 0.02) end for k = 1, 60 do push(-0.2625 - k * 0.0035, 0.02) end push(-0.49, 0.5)""")
ok(e.eval("math.abs(BP.z + 0.502) < 0.001"), "slowly pressed: the button sank 12 mm (%s)" % str(e.eval("BP.z"))); ok(e.eval("CFG.vr.x.n.used == U0 + 1"), "and was used once"); ok(e.eval("math.abs(side(HND.l.p) - 0.033) < 0.003"), "the hand goes in with it")
e.execute("push(-0.2, 0.6)"); ok(e.eval("math.abs(BP.z + 0.49) < 0.0005 and CFG.vr.x.sink == nil"), "let go: up again, exactly where it was")
for w in (a, b, d, e): ok(w.eval("next(CFG.vr.x.err) == nil and CFG.vr.errors == 0 and CFG.vrplay.errors == 0"), "no errors " + str(w.eval("CFG.vr.x.last_error or CFG.vr.last_error or CFG.vrplay.last_error")))
raise SystemExit(bad)
