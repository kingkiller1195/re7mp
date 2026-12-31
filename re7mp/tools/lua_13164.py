# 13.164: the hand's menu in a headset with A and B, where the other one is in words, a trump of words that goes first, the gun and the watch by their distance, the engine's memory.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13164.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
addon = (root / "addons/vr.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b, s=src): i = s.index(a); return s[i:s.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the hand's menu
L = LuaRuntime(); L.execute('''NOW, A, B, T, UP, GRIP, GO, PING = 10, false, false, false, true, true, 0, {} os = { clock = function() return NOW end } BUTTON = 0xF HOOK = nil
 state = { remote_name = "Bob", remote = {} } function peer_present() return true end function chat_add() end draw = { text = function() end }
 vrmod = { is_hmd_active = function() return true end, get_right_joystick = function() return "R" end, get_left_joystick = function() return "L" end, get_action_a_button = function() return "a" end, get_action_b_button = function() return "b" end,
  get_action_trigger = function() return "t" end, get_action_joystick_click = function() return "c" end, is_action_active = function(_, x, s) return x == "a" and s == "R" and A or x == "b" and s == "R" and B or x == "t" and s == "L" and T end }
 local names = { Decide = 1, RDown = 2, RLeft = 4 } DEV = { b = 0, d = 0, call = function(s, m, v) if m == "get_Button" then return s.b elseif m == "set_Button" then s.b = v elseif m == "get_ButtonDown" then return s.d elseif m == "set_ButtonDown" then s.d = v end end }
 sdk = { find_type_definition = function(n) return { get_method = function() return n end, get_field = function(_, f) return { get_data = function() return names[f] end } end } end, hook = function(m, f) HOOK = f end, to_managed_object = function() return { get_field = function() return DEV end } end }
 FINDER = { on = false, active = function() return FINDER.on end, where = function() return { text = "12 m, to the left, 1 floor above" } end }
 api = { pings = { by_mode = function(m) PING[#PING + 1] = m FINDER.on = true end, finder = FINDER } }
 CFG = { busy = {}, menu = {}, dw = {}, tapejoin = {}, tvask = {}, vsync = {}, cutskip = {}, stuck = { press = function() end }, tp = { go = function() GO = GO + 1 CFG.tp.last_text = "moved you 6 m to Bob's place (you were at (1, 2, 3))" end } }
 TOLD = {} V = { on = true, n = { calls_opened = 0, calls_done = 0 }, note = function() end, buzz = function() end, grips = function() return GRIP end, headset = function() return true end, hand_is_up = function() return UP end, tell = function(t, ttl, first) TOLD[#TOLD + 1] = t assert(first == true) end,
  question = function() return CFG.tapejoin.incoming and CFG.tapejoin or nil end } CFG.vr = V
 function go(n) for _ = 1, n or 5 do NOW = NOW + 0.1 V.call_tick(NOW) V.find_tick(NOW) end end''')
L.execute(cut("function V.ab()", "-- Every question the mod draws", addon)); L.execute(cut("V.call = { UP_M", "\n", addon)); L.execute(cut("function V.asking()", "-- (13.60) WORDS IN THE HEADSET", addon))
L.execute("go(8)"); ok(L.eval("TOLD[1]") == "A: go to Bob. B: where is Bob? Left stick in: last checkpoint", "hand up and grip: the menu is said")
L.execute("A = true go(6)"); ok(L.eval("GO == 1 and TOLD[2] == \"moved you 6 m to Bob's place\""), "A: to them, once, and what came of it is said")
L.execute("A = false go(2) B = true go(6)"); ok(L.eval("#PING == 1 and PING[1] == 3 and TOLD[3] == 'Bob: 12 m, to the left, 1 floor above'"), "B: where they are, in words")
L.execute("B = false n = #TOLD go(60)"); ok(L.eval("#TOLD - n") == 2, "said again every three seconds while the finder runs"); L.execute("FINDER.on = false")
L.execute("DEV.b, DEV.d = 15, 7 HOOK({ 0, 0 })"); ok(L.eval("DEV.b == 8 and DEV.d == 0"), "with the menu open the game does not get A and B, the rest it does")
L.execute("UP = false go(2) DEV.b = 15 HOOK({ 0, 0 })"); ok(L.eval("DEV.b == 15"), "hand down: it gets them all")
L.execute("A = true UP = true go(10)"); ok(L.eval("GO == 1"), "an A that was down before the menu opened does nothing"); L.execute("A = false go(2)")
L.execute("CFG.stuck.theirs = 1 n = #PING A = true go(6) A = false go(2) T = true go(3) T = false go(3) CFG.stuck.theirs = nil"); ok(L.eval("GO == 1 and #PING == n"), "a question stands: A belongs to it, nobody is moved")
L.execute("T = true go(25) T = false go(3)"); ok(L.eval("GO == 2"), "the trigger, where it comes, still counts: held = go to them")
L.execute("CFG.dw.dead, CAM = true, 0 CFG.dw.go_to_friend = function() CAM = CAM + 1 end A = true go(3) A = false go(2) B = true go(3) B = false go(2) T = true go(3) T = false go(3)"); ok(L.eval("CAM == 2 and GO == 2"), "dead: the camera goes to them")
ok(L.eval("V.call.inputs.a > 0 and V.call.inputs.b > 0 and V.call.inputs.trigger > 0"), "what came is counted for the report")
# --- the gun and the watch
L = LuaRuntime(); L.execute('''sdk = { typeof = function(t) return t end } N = 0
 function mesh(front, kids) N = N + 1 local o = { id = N, front = front, sets = 0 } o.get_address = function() return o.id end o.call = function(_, m, v) if m == "get_IgnoreDepth" then return o.front elseif m == "set_IgnoreDepth" then o.front = v o.sets = o.sets + 1
   elseif m == "get_GameObject" or m == "get_Transform" then return o elseif m:find("getComponent") then return o elseif m == "get_Child" then return kids and kids[1] elseif m == "get_Next" then return o.nxt end end return o end
 MAG = mesh(true) SIGHT = mesh(false) MAG.nxt = SIGHT GUN, WATCH, OTHER = mesh(true, { MAG }), mesh(true), mesh(true)
 LIST = { call = function(_, m, i) return m == "get_Count" and 1 or OTHER end } PL = {} CFG = { myself = {} } S = CFG.myself S.vr = {}
 function S.parts(p) return p and { get_field = function(_, f) return ({ CodexMesh = WATCH, WeaponMesh = GUN, OtherMeshList = LIST })[f] end } end
 HAND, BODY = mesh(true), mesh(false) S.b = { all = { { mc = HAND, front = true }, { mc = BODY, front = false } }, flat = true }''')
L.execute("local S = CFG.myself\n" + cut("S.low, S.seen = {}, {}", "function S.skin(player, draw)"))
def fronts(): return L.eval("tostring(GUN.front) .. tostring(MAG.front) .. tostring(WATCH.front) .. tostring(OTHER.front) .. tostring(HAND.front)")
L.execute("S.layer(PL, true)"); ok(fronts() == "false" * 5, "a character with an ordinary piece: gun, its magazine, watch and hands go by their distance")
L.execute("S.layer(PL, true)"); ok(L.eval("GUN.sets == 1 and HAND.sets == 1"), "set once, not again and again")
L.execute("OLD = GUN GUN = mesh(true) S.layer(PL, true)"); ok(L.eval("GUN.front") is False, "another gun in the hand: the same")
L.execute("S.layer(PL, false)"); ok(fronts() == "true" * 5 and L.eval("OLD.front") is True and L.eval("BODY.front == false and SIGHT.front == false"), "Ethan is back: they are as they were, and what never was in front stays so")
ok("S.layer(player, b.flat == true or S.vr.on == true)" in src, "with a headset on, for every character")
# --- the engine's memory
L = LuaRuntime(); L.execute('''USED = { [1] = 100 * 1048576, [2] = 0 } CALLED = 0 local function f(n, v) return { is_static = function() return v ~= nil end, get_name = function() return n end, get_data = function() return v end } end CRUMB = {} CFG = { busy = {} }
 tracer = { crumb_idle = function(s) CRUMB[#CRUMB + 1] = s return true end, crumb = function(s) CRUMB[#CRUMB + 1] = s end }
 sdk = { find_type_definition = function(n) if n == "via.memory" then return { get_method = function(_, m) return { call = function(_, o, id) CALLED = CALLED + 1 return m == "getUsedSize" and USED[id] or 512 * 1048576 end } end } end
   return { get_fields = function() return { f("value__"), f("Default", 1), f("Sound", 2), f("Max", 9) } end } end }''')
L.execute(cut("CFG.heap = { EVERY_S", "-- (13.162, 31 Dec, the owner: \"look at the performance\", VR)"))
L.execute("CFG.heap.look(0) USED[1] = 300 * 1048576 CFG.heap.look(5) n = CALLED CFG.heap.look(11) USED[1] = 200 * 1048576 CFG.heap.look(22) R = CFG.heap.report()")
ok(L.eval("n == 4 and #CRUMB == 4 and R.looks == 3"), "every ten seconds; the first two times with a crumb")
ok(L.eval("R.heaps.Default.first_mb == 100 and R.heaps.Default.last_mb == 200 and R.heaps.Default.most_mb == 300 and R.heaps.Default.size_mb == 512 and R.heaps.Sound == nil and R.heaps.Max == nil"), "first, last, highest and size of each heap")
L.execute("CFG.heap.at, tracer.heap_suspect, n = -100, true, CALLED CFG.heap.look(40)"); ok(L.eval("CALLED == n and CFG.heap.off ~= nil"), "the last session ended inside it: not asked")
# --- the walk over the level in pieces
L = LuaRuntime(); L.execute("""CLOCK, CALLS = 0, 0 os = { clock = function() return CLOCK end } CFG = { busy = {} } enemy = {} type_ = type
 function build(n, ems) LIST = {} for i = 1, n do local o = { i = i, name = ems[i] or "obj" .. i, ok = true } LIST[i] = o
   o.call = function(s, m) CALLS = CALLS + 1 CLOCK = CLOCK + 0.000004 if not s.ok then error("gone") end if m == "get_Name" then return s.name elseif m == "get_Valid" then return s.ok elseif m == "get_Next" then return LIST[s.i + 1] else return s end end end end
 function scene_object() return { call = function() return LIST[1] end } end
 function walk() local n, most = 0, 0 while true do local t = CLOCK local r = enemy.walk.step(CLOCK) n = n + 1 most = math.max(most, CLOCK - t) if r ~= nil then return r, n, most end if MID then MID(n) end end end""")
L.execute(cut("enemy.walk = { SLICE_S", "local function find_enemy_roots(prev_list, walked)"))
L.execute("build(1200, { [5] = 'Em3000', [900] = 'Em4000', [901] = 'Em4000x', [1200] = 'Em6400CH92Battle' }) R, N, M = walk()")
ok(L.eval("#R == 3 and R[1].name == 'Em3000' and R[3].name == 'Em6400CH92Battle' and N > 5 and M < 0.0019"), "1200 objects: all enemies found, in %d pieces of %.1f ms at most" % (L.eval("N"), L.eval("M") * 1000))
L.execute("local hit MID = function(n) if n == 3 and not hit then hit = true enemy.walk.xf.ok = false table.remove(LIST, enemy.walk.xf.i) for i, o in ipairs(LIST) do o.i = i end end end R = walk() MID = nil")
ok(L.eval("#R == 3 and enemy.walk.n.again == 1"), "the object it stands at is gone: begun again, nobody missed")
L.execute("build(300, { [5] = 'Em3000' }) R = walk()"); ok(L.eval("R") is False, "much shorter than the last: not believed, done in one go")
L.execute("CFG.busy.busy = true"); ok(L.eval("enemy.walk.step(CLOCK)") is False, "a load: not in pieces")
raise SystemExit(1 if bad else 0)
