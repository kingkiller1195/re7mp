# 13.178: how the other player's body moves: the watch lifted once, no old saved clip at a hand-over, crouched legs by the game's clip with the arms free, a hit while crouched, an empty layer 0, two ways of
# walking at once. Outside the game, with stand-ins (names and numbers from the 31 Dec reports). Run: py -3.12 tools/lua_13178_anims.py
import json, pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b, after=""): i = src.index(a, src.index(after)); return src[i:src.index(b, i + 1)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def lua(v):
    if isinstance(v, dict): return "{" + ",".join(f"[{json.dumps(k)}]={lua(x)}" for k, x in v.items()) + "}"
    if isinstance(v, list): return "{" + ",".join(lua(x) for x in v) + "}"
    return "nil" if v is None else json.dumps(v)
clips = json.loads((root / "data/re7mp/defaults.json").read_text(encoding="utf-8"))["clips"]
clips = clips if isinstance(clips, dict) else {c["label"]: c for c in clips}

# --- the saved clips, the real ones from defaults.json
L = LuaRuntime()
L.execute('''NOW, DRIVES, LABEL = 100, false, "idle" state = { pose = {}, speed = 0 } JOINTS = {}
 Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
 local function quat(e) local function m(a, b) return { w = a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z, x = a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y, y = a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, z = a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w } end
  local c, s = math.cos, math.sin return m({ w = c(e.y/2), x = 0, y = s(e.y/2), z = 0 }, m({ w = c(e.x/2), x = s(e.x/2), y = 0, z = 0 }, { w = c(e.z/2), x = 0, y = 0, z = s(e.z/2) })) end
 XF = { call = function(_, _, nm) local j = JOINTS[nm] if not j then j = { q = { w = 1, x = 0, y = 0, z = 0 }, p = { x = 0, y = 1, z = 0 }, call = function(s, m, v)
   if m == "set_LocalEulerAngle" then s.e, s.q = v, quat(v) elseif m == "get_LocalRotation" then return s.q elseif m == "set_LocalRotation" then s.q = v elseif m == "get_LocalPosition" then return s.p elseif m == "set_LocalPosition" then s.p = v end end } JOINTS[nm] = j end return j end }
 CFG = { body = { go = {}, xf = XF }, gmot = { drives = function() return DRIVES end } }
 CFG.clip = { XFADE = 0.4, BLEND = 0.25, preview = 1, play = true, errors = 0, P = { joints = {} }, LABELS = {}, FALLBACK = {}, SEEN = {}, note = function(t) CFG.clip.SEEN[#CFG.clip.SEEN + 1] = t end, choose = function() return LABEL end, get = function(l) return LIB[l] end }''')
L.execute("LIB = {}")
for k in ("inventory", "crouch", "idle"): L.execute(f"LIB[{k!r}] = {lua({x: clips[k][x] for x in ('body', 'dur', 'rate', 'ids', 'speed') if x in clips[k]})}")
L.execute(cut("function CFG.clip.lerp(", "-- Ethan's object and his two hand objects"))
L.execute(cut("function CFG.clip.pose_at(", "-- (10.8) THE ARMS OF ANOTHER SAVED CLIP"))
L.execute("function CFG.clip.arms_over() end")
L.execute(cut("CFG.clip.HOLD = {", "function CFG.clip.tick(now)"))
L.execute('''function run(s, f) for _ = 1, math.floor(s * 50) do NOW = NOW + 0.02 CFG.clip.play_tick(NOW) if f then f() end end end
 function arm() local e = JOINTS.L_Forearm.q return { e.w, e.x, e.y, e.z } end function dist(a, b) local d = 0 for i = 1, 4 do d = d + a[i] * b[i] end return 2 * math.acos(math.min(1, math.abs(d))) end
 LABEL = "inventory" run(3) up = arm() worst = 0 run(60, function() worst = math.max(worst, dist(arm(), up)) end)''')
h = L.eval("LIB.inventory._hold"); print("      the hold: from %.2f s for %.2f s; the arm moves by %.0f degrees at most in a minute" % (h["from"], h["len"], L.eval("math.deg(worst)")))
ok(1.2 < h["from"] < 2.5 and L.eval("math.deg(worst) < 12"), "the watch: lifted once, then held for a minute")
L.execute("LIB.inventory._hold = false P = CFG.clip.P P.clip = nil run(3) up = arm() worst = 0 run(60, function() worst = math.max(worst, dist(arm(), up)) end)")
ok(L.eval("math.deg(worst) > 40"), "(the old way, for comparison: it fell and was lifted again)")
L.execute("LIB.inventory._hold = nil LABEL = 'crouch' run(1) DRIVES = true run(5) for _, j in pairs(JOINTS) do j.q = { w = 1, x = 0, y = 0, z = 0 } end DRIVES, LABEL, CFG.clip.SEEN = false, 'inventory', {} run(0.02) first = 0 for _, j in pairs(JOINTS) do first = math.max(first, dist({ j.q.w, j.q.x, j.q.y, j.q.z }, { 1, 0, 0, 0 })) end run(1)")
ok(L.eval("#CFG.clip.SEEN == 1 and CFG.clip.SEEN[1] == 'Play: inventory' and CFG.clip.P.clip == LIB.inventory"), "after the game's clips: the inventory at once, not the crouch of five seconds ago")
ok(L.eval("math.deg(first) < 25 and CFG.clip.P.q0 == nil"), "and it is eased over from how the body stood (%.0f degrees in the first frame)" % L.eval("math.deg(first)"))

# --- the game's clips
L = LuaRuntime()
L.execute('''NOW = 100 os = { clock = function() return NOW end } function pcall_ok() end tracer = { crumb = function() end } state = { pose = {}, speed = 0 } LOW, OWN = nil, false pstat = {}
 CFG = { friend = { body = { own_on = function() return OWN end } }, low = { remote = function() return LOW end }, run = { remote = function(_, sp) return sp > 3 end }, vrhands = {}, clip = { get = function() return {} end, src = {} },
  jack = { rebuilds = 0, rebuild_at = 0, want = function() return nil, false end, active = function() return false end }, mbank = { on = true, act_on = true, act_received = 5, REMOTE_TTL = 3.5, ACT_TTL = 3.5, ids = {}, tally = {}, OVERLAY = {}, overlay_remote = function() end },
  gmot = { on = true, n = { tree_skipped = 0, missing = 0, crawl = 0, crawl_walk = 0, crawl_idle_pair_skipped = 0, dir_F = 0, dir_B = 0, dir_L = 0, dir_R = 0, dir_missing = 0, no_clip = {} }, missing = {}, miss_logged = 0, BLEND = 6, MISS_RETRY = 10,
   note = function() end, pair_ok = function() return true end, arms_guard = function() return false end, carried_low = function() return false end, gun_wanted = function() end, set_now = function() return 0 end, MELEE_SETS = {}, ITEM_SET = 200 } }
 function CFG.clip.choose() local P, sp = state.pose, state.speed if (P.menu or 0) > 0.5 and (P.crouch or 0) <= 0.5 then return "inventory" end return CFG.gmot.legs_label() end
 G, M = CFG.gmot, CFG.mbank G.num = function(l, m) return l[m] end G.clips, G.by_key = {}, {}
 for _, r in ipairs({ { 11, "Hands_StandDamage_Loop", 284 }, { 12, "Hands_Crouch_Loop", 192 }, { 20, "Hands_WalkB_Loop", 78 }, { 21, "Hands_WalkR_Loop", 68 }, { 22, "Hands_Walk_Loop", 66 }, { 23, "Hands_WalkL_Loop", 68 },
   { 40, "Hands_WalkCrouchB_Loop", 96 }, { 41, "Hands_WalkCrouchR_Loop", 68 }, { 42, "Hands_WalkCrouch_Loop", 72 }, { 43, "Hands_WalkCrouchL_Loop", 68 }, { 212, "Hands_WalkSupine_Loop", 90 }, { 310, "Hands_Supine_to_Stand", 66 } }) do
  G.clips[r[2]] = { bank = 0, id = r[1], frames = r[3], name = r[2] } G.by_key["0/" .. r[1]] = { frames = r[3], name = r[2] } end
 G.by_key["0/304"], G.by_key["0/201"], G.by_key["0/1"] = { frames = -1, name = "pl0000_SupineToStand" }, { frames = -1, name = "pl0000_SupineMove" }, { frames = -1, name = "pl0000_Move" }''')
L.execute(cut("    NAMES = {", "    -- (10.7) Ethan's layer 0 plays", "\nCFG.gmot = {").replace("    NAMES = {", "G.NAMES = {", 1).rstrip().rstrip(","))
L.execute("G.OWN_CLIP = { crouch = true, crouch_walk = true, inventory = true } G.TREE_NODES = {}")
L.execute(cut("    DIR_NAMES = {", "    DIR_BIAS = ", "\nCFG.gmot = {").replace("    DIR_NAMES = {", "G.DIR_NAMES = {", 1).rstrip().rstrip(","))
L.execute("G.DIR_BIAS, G.DIR_HOLD, G.DIR_MIN_SPEED = 1.25, 0.3, 0.25")
L.execute(cut("function CFG.gmot.is_tree_node(", "-- (12.5) PRESSING A BUTTON"))
L.execute(cut("CFG.gmot.MENU_WAIT_S", "-- (10.8) WHAT PLAYS FOR EACH THING IT DOES").split("\ndo\n")[0])
L.execute(cut("function CFG.gmot.legs_label()", "function CFG.gmot.arms_guard("))
L.execute('''function want(crouch, menu, sp, motion) state.pose, state.speed = { crouch = crouch, menu = menu }, sp M.remote = { bank = 0, motion = motion, type = 0, at = NOW } local w = G.want({ type = 0 }, NOW) return w and w.id or nil, G.label end''')
w = L.globals().want
ok(w(1, 0, 0, 0)[0] == 12 and L.eval("G.own_label == nil"), "crouched: the game's crouch clip, so the arm layers play (their Idle node is not taken for standing)")
ok(w(1, 0, 1, 1)[0] == 42 and w(1, 0, 0, 2)[0] == 12, "crouched and walking: the crouched walk; a run's last step does not stand him up")
L.execute("LOW = 0.4"); ok(w(1, 0, 0, 0)[0] == 12, "crouched with the camera low: still a crouch, as before"); L.execute("LOW = nil")
ok(w(1, 0, 0, 610)[0] == 610 and w(1, 0, 0, 700)[0] == 700, "hit or thrown while crouched: the hit, the fall")
ok(w(0, 0, 0, 304)[0] == 310 and w(0, 0, 1, 201)[0] == 212 and w(0, 0, 1, 1)[0] == 22, "getting up and crawling on the back: the plain clips; the Move node is skipped as before")
L.execute("OWN = true"); ok(w(1, 0, 0, 0)[0] is None and L.eval("G.own_label") == "crouch", "Ethan's friend: the saved crouch, as before"); L.execute("OWN = false")
L.execute("G.clips.Hands_Crouch_Loop = nil"); ok(w(1, 0, 0, 0)[0] is None and L.eval("G.own_label") == "crouch", "a bank without the clip: the saved crouch"); L.execute("G.clips.Hands_Crouch_Loop = { bank = 0, id = 12, frames = 192 }")
L.execute("M.act_remote = nil"); a = w(0, 1, 0, 0); L.execute("NOW = NOW + 0.3 M.act_remote = { bank = 0, motion = 2700, at = NOW, layer = 1 }"); b = w(0, 1, 0, 0); L.execute("M.act_remote = nil for _ = 1, 20 do NOW = NOW + 0.1 c = want(0, 1, 0, 0) end")
ok(a[0] == 0 and b[0] == 0 and L.eval("c") == 0, "the inventory: the legs stand, their arm clip lifts the watch, and the saved clip does not come after it")
L.execute("NOW = NOW + 5 n = nil for i = 1, 12 do NOW = NOW + 0.1 local id = want(0, 1, 0, 0) if id == nil and not n then n = i end end"); ok(5 <= (L.eval("n") or 0) <= 8, "no arm clip told (a puzzle, an older build): the saved clip after 0.6 s")

# --- layers
L.execute('''LAY = {} function layer(i) local l = { get_Frame = 0, get_EndFrame = 0, get_BlendRate = 0, call = function(s, m, v) if m == "set_BlendRate" then s.get_BlendRate = v elseif m == "set_Frame" then s.get_Frame = v elseif m == "set_Speed" then s.speed = v elseif m == "set_JointMaskID" then s.mask = v end end } LAY[i] = l return l end
 layer(0) rec = { type = 0, m = { getLayerCount = 7, call = function(_, m, i) return LAY[i] end } } G.act_layer = function(_, i) return LAY[i] or layer(i) end G.lost = nil
 function CFG.gmot.change(l, b, id, blend, frame) l.id, l.get_MotionID, l.get_Frame, l.ease = id, id, frame or 0, blend l.pending = G.by_key["0/" .. id].frames return true end''')
L.execute(cut("CFG.gmot.LOCO_BLEND = 12.0", "-- Plays a pair on layer 0")); L.execute(cut("function CFG.gmot.layer_check(", "-- (13.178, the owner: \"Fix Mia's"))
L.execute('''G.cur = { key = "0/0/0", bank = 0, id = 0, at = NOW - 3, how = "their clip", label = "idle" } LAY[0].get_MotionID, LAY[0].get_EndFrame = 4294967295, 284 G.layer_check(rec, NOW) a = G.cur ~= nil and not G.n.layer_lost
 LAY[0].get_EndFrame = 0 G.layer_check(rec, NOW) b = G.cur == nil and G.n.layer_lost == 1 and next(G.missing) == nil''')
ok(L.eval("a") and L.eval("b"), "layer 0 lost its clip: played again; a running one without a number is left alone")
L.execute('''for i = 1, 6 do NOW = NOW + 0.3 G.cur = { key = "0/0/0", bank = 0, id = 0, at = NOW - 0.2, bound = true, how = "their clip" } G.layer_check(rec, NOW) end''')
ok(L.eval("G.n.layer_lost") == 3 and L.eval("G.cur ~= nil"), "it does not help: no more than three times in a row")
L.execute('''NOW = NOW + 20 G.cur = { key = "0/22/0", bank = 0, id = 22, at = NOW - 0.5, how = "clip name x" } G.layer_check(rec, NOW) a = G.missing["0/22/0"] ~= nil and G.cur == nil NOW = NOW + 11 G.layer_check(rec, NOW)''')
ok(L.eval("a") and L.eval("next(G.missing) == nil"), "a clip that never bound: another way for ten seconds, not for good")
L.execute('''G.cur = { key = "0/22/0", bank = 0, id = 22, dir = "F", label = "walk", layer_speed = 1 } LAY[0].get_Frame, LAY[0].get_EndFrame = 33, 66 f, e = G.go_on(LAY[0], { bank = 0, id = 20, dir = "B", label = "walk" }) f2, e2 = G.go_on(LAY[0], { bank = 0, id = 27, dir = "F", label = "run" }) f3, e3 = G.go_on(LAY[0], { bank = 30, id = 1, label = "scripted" })''')
ok(L.eval("f == 39 and e == 12 and f2 == 0 and e2 == 12 and f3 == 0 and e3 == 6"), "another way of the same walk goes on at the same part of the step; a scripted move begins as before")
L.execute('''function slant(vx, vz, n) state.vel, state.render_fwd, state.speed = { x = vx, z = vz }, { 0, 0, 1 }, 2 for _ = 1, n do NOW = NOW + 0.1 local d = G.direction(NOW) local c = G.clips[G.DIR_NAMES.walk[d]] if c.id ~= G.cur.id then G.cur = { key = "x", bank = 0, id = c.id, dir = d, label = "walk", layer_speed = 1 } LAY[0].get_EndFrame = c.frames end
  G.diag_drive(rec, NOW) for _, l in pairs(LAY) do if l.pending then l.get_EndFrame, l.pending = l.pending, nil end l.get_Frame = (l.get_Frame + 6 * (l.speed or 1)) % math.max(1, l.get_EndFrame) end end end
 slant(0, 2, 5) a = G.diag == nil slant(-1, 1.4, 1) b = LAY[6].get_BlendRate == 0 slant(-1, 1.4, 6)''')
ok(L.eval("a") and L.eval("b"), "straight on: one way; the second way begins unseen")
ok(L.eval("LAY[6].id == 21 and LAY[6].mask == 100 and math.abs(LAY[6].get_BlendRate - 1 / 2.4) < 0.02"), "forward and to the right: the walk to the right is mixed in by its share, legs and hip only (%.2f)" % L.eval("LAY[6].get_BlendRate"))
ok(L.eval("math.abs(LAY[6].get_Frame / 68 - LAY[0].get_Frame / 66) < 0.06"), "both feet at the same part of the step")
L.execute("slant(1, 1.4, 8)"); ok(L.eval("LAY[6].id") == 23, "to the left: the other clip, after the first one is out")
L.execute("slant(0, 2, 8)"); ok(L.eval("G.diag == nil and LAY[6].get_BlendRate == 0"), "straight on again: gone")
L.execute("slant(-1, 1.4, 5) CFG.jack.rebuilds = 1 slant(-1, 1.4, 1)"); ok(L.eval("LAY[6].get_BlendRate == 0"), "the body's banks were set up again: taken off first")
# --- whose kill
L = LuaRuntime()
L.execute('NOW = 10 os = { clock = function() return NOW end } enemy = { hit = { my_attack_at = 9.5 } } V = {} INFO = { call = function() return { call = function() return NAME end } end }')
L.execute(cut("function V.killed(info)", "function V.update(now)", "CFG.pvoice = {"))
kill = L.eval("function(n) NAME = n V.due = nil V.killed(INFO) return V.due ~= nil end")
ok(kill("Pl0000") and kill("wp1110") and not kill("Em3000") and not kill("sm1684_Bag") and not kill("AutoTurret"), "a kill of mine is said; one by an enemy, a trap or a thing of the level is not")
L.execute("NOW = 30"); ok(not kill("Pl0000"), "nor one long after my last shot")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
