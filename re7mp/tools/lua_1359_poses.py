# The other player's body holding things, the narrow gap, and the chainsaw that is taken out of the hand (13.59), against a small stand-in of the game:
# py -3.12 tools/lua_1359_poses.py (needs lupa). The functions are cut out of lua/re7mp.lua.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i + 1)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# ---- the hold pose
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW = 100 state = { pose = {}, speed = 0 } HAVE = {}
CFG = { gmot = { n = {}, ITEM_SET = 200, MISS_RETRY = 60, note = function() end }, jack = { active = function() return false end }, run = { remote = function(_, sp) return sp > 3 end }, wmesh = {},
  mbank = { on = true, act_on = true, REMOTE_TTL = 6, ACT_TTL = 6, overlay_remote = function() end } }''')
L.execute(cut("CFG.gmot.GUN_POSE = true", "-- Is this clip in that weapon set"))
L.execute('''function CFG.gmot.gun_exists(rec, set, bank, id) assert(bank == 0) return id ~= 2002 or error("a tree node was asked for") end''')
L.execute(cut("function CFG.gmot.gun_wanted(", "-- The slot's wish"))
L.execute(cut("function CFG.gmot.gun_synth(", "function CFG.gmot.act_layer("))
L.execute('''function their(set, motion, hands, speed, legs) local M, G = CFG.mbank, CFG.gmot
  state.speed = speed M.remote = { at = NOW, type = set } M.gun_last = nil M.gun_remote = motion and { at = NOW, type = set, motion = motion, mask = 120, blend = 0, rep = hands } or nil
  G.cur = { type = set, gun_legs = true } local r = { type = set } return G.gun_synth(r, NOW), G.gun_synth_left(r, NOW) end''')
their = L.globals().their
r, l = their(30, 2001, 1, 0); ok(r and r.motion == 2001 and r.mask == 120 and l is None, "knife, standing: one hand")
r, l = their(30, 2002, 1, 1.4); ok(r and r.motion == 2020 and l is None, "knife, walking: the knife's walk, one hand")
r, l = their(50, 2001, 2, 0); ok(r and l and l.mask == 110 and l.layer == 4 and l.motion == 2001, "chainsaw, standing: both hands (no gun flag)")
r, l = their(50, 2002, 2, 1.4); ok(r and l and l.motion == 2020, "chainsaw, walking: both hands")
r, l = their(50, 2002, 2, 0); ok(r and r.motion == 2001, "still told as moving while the body stands: the standing pose, not the tree")
for s, two in ((120, True), (110, True), (100, False), (30, False)):
    r, l = their(s, 2001, 0, 0); ok(r and (l is not None) == two, f"set {s} from an older build: {'two hands' if two else 'one hand'}")
r, l = their(100, 2100, 0, 0); ok(l is not None, "an aimed handgun from an older build: two hands")
r, l = their(200, 2001, 1, 1.4); ok(r is None, "the item set with nothing in the hand (healing): no pose")
L.execute("CFG.wmesh.got = { key = 'wp1250' }")
r, l = their(200, 2002, 1, 1.4); ok(r and r.motion == 2020 and l is None, "the candle, walking: held up")
r, l = their(30, None, 0, 1.4); ok(r is None, "a set without a told pose and without the gun flag: nothing")
r, l = their(0, 2001, 0, 0); ok(r is None, "bare hands: nothing")
w = cut("local hold = set > 0 and G.gun_wanted", "elseif G.MELEE_SETS"); ok("gun_a = hold" in w, "the legs take the set of what is held")

# ---- the narrow gap
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("CFG = { jack = { BANK = 30, n = {} } } state = { speed = 0 }")
L.execute(cut("function CFG.jack.mirrored(", "function CFG.jack.want("))
L.execute('''T = 10 function go(s, sp, id) state.speed = sp local w for _ = 1, s * 20 do T = T + 0.05 w = CFG.jack.sidestep({}, id or 11, "pl0000_Hands_Sideways_move", T) end return w.step, w.speed, w.key end''')
go = L.globals().go
a = go(0.5, 0.4); b = go(0.5, 0.4); c = go(1, 0.4); d = go(5, 0); e = go(0.1, 0.4); f = go(0.1, 0.4, 12)
ok(a == b and a[1] == 1.0 and a[2] == "30/11/0", "one step plays through"); ok(c[0] != a[0], "and starts again when it is through")
ok(d[1] == 0.0 and d[0] == c[0], "it stands still while they stand"); ok(e[1] == 1.0 and e[0] == c[0], "goes on from there"); ok(f[0] != e[0], "the other way: from its start")

# ---- the chainsaw and the empty hand
def hand(broken=False, knife=True, held="app.WeaponChainSaw", short=True):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''sdk = { typeof = function(t) return t end, find_type_definition = function(t) return { get_field = function(_, f) assert(f == "Right") return { get_data = function() return 0 end } end,
        get_fields = function() return { { is_static = function() return true end, get_name = function() return "MeleeAimStart" end, get_data = function() return 7 end } } end } end }
    tracer = { crumb = function() end } say = function() end LOG = {}
    function wep(t, id) return { t = t, id = id, get_type_definition = function() return { get_full_name = function() return t end } end, call = function(_, m) assert(m == "get_weaponID") return id end,
        get_field = function(_, f) return f ~= "OnEquipHandler" and 1 or nil end } end
    SAW, KNIFE = wep("app.WeaponChainSaw", 60), wep("app.Weapon", 1190) RIGHT = nil BROKEN, SHORT = false, true BAG = {}
    EQ = { get_field = function() return { call = function() return 2 end } end, call = function(_, m, w, h) if m == "get_equipWeaponRight" then return RIGHT end LOG[#LOG + 1] = m
        if m:find("^equipWeapon") then assert(h == 0) if BROKEN then error("Invoke threw an exception") end if type(w) == "number" then w = KNIFE end RIGHT = w return end
        if m == "applyEquipWeapon" then assert(h == 0 and type(w) == "table") if SHORT then RIGHT = w end return end error("no method " .. m) end }
    MELEE = { call = function(_, m) assert(m == "get_actionID") return 7 end }
    P = { call = function(_, m, t) return t == "app.EquipManager" and EQ or t == "app.PlayerMelee" and MELEE or nil end } function player_object() return P end
    function item(id, w) return { id = id, item = { call = function(_, m) if m == "get_weapon" then return w end return false end } } end function inventory_items() return BAG end
    CFG = { marg = { jobs = setmetatable({}, { __newindex = function(_, _, f) f() end }) }, stuck = { i_am_down = function() return false end } }''')
    L.execute(cut("CFG.aimfix = {", "function CFG.aimfix.update("))
    g = L.globals(); g.BROKEN, g.SHORT = broken, short
    L.execute("BAG = { item('ChainSaw', SAW)" + (", item('Knife', KNIFE)" if knife else "") + " }")
    L.execute({"app.WeaponChainSaw": "RIGHT = SAW", "knife": "RIGHT = KNIFE", None: "RIGHT = nil"}[held]); return L
L = hand(); L.execute("CFG.aimfix.before_cut('cut')"); ok(L.eval("RIGHT == KNIFE and CFG.aimfix.n.saw_swapped == 1"), "the chainsaw in my hand is swapped for the knife")
L = hand(held="knife"); L.execute("CFG.aimfix.before_cut('cut')"); ok(L.eval("#LOG == 0"), "something else in my hand: left alone")
L = hand(held=None); L.execute("CFG.aimfix.before_cut('cut')"); ok(L.eval("#LOG == 0 and CFG.aimfix.n.errors == 0"), "an empty hand: left alone")
L = hand(knife=False); L.execute("CFG.aimfix.before_cut('cut')"); ok(L.eval("RIGHT == SAW and #LOG == 0"), "no other weapon: never the chainsaw for itself")
L = hand(broken=True); L.execute("CFG.aimfix.before_cut('cut')"); ok(L.eval("RIGHT == SAW and CFG.aimfix.n.errors == 0"), "refused: nothing worse than before")
L = hand(broken=True, held=None); L.execute("for t = 1, 6 do CFG.aimfix.step(t * 0.5) end"); ok(L.eval("RIGHT == KNIFE and CFG.aimfix.n.short_way == 1 and CFG.aimfix.n.freed == 1"), "an endless aim, equipWeapon refuses: the short way")
L = hand(broken=True, held=None, short=False); L.execute("for t = 1, 100 do CFG.aimfix.step(t * 0.5) end"); ok(L.eval("CFG.aimfix.n.failed == 5"), "that fails too: five tries, then quiet")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
