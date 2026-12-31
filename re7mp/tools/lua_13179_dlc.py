# 13.179: Not a Hero's sliding trams (CFG.tram), Joe's gauntlets, whose keys answer in splitscreen, the engine's memory in the log.
# Outside the game, with stand-ins (real type and field names, from the dump; rails and places from the level's files). Run: py -3.12 tools/lua_13179_dlc.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# ---- the trams
TRAM = cut("CFG.tram = {", "function CFG.lucasgas.tick()")
def game(role):
    L = LuaRuntime()
    L.execute('''NOW, SENT = 100, {} os = { clock = function() return NOW end } function say() end function peer_present() return true end function net_send(k, m) SENT[#SENT + 1] = m end
 state, FOUND = { role = "ROLE", local_pos = { x = 105, y = -75, z = -214 } }, 0 Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
 function tram(x, z, yaw) local p, q = { x = x, y = -76.81, z = z }, { x = 0, y = math.sin(yaw / 2), z = 0, w = math.cos(yaw / 2) } local tr = { call = function(_, m, v) if m == "get_Position" then return p elseif m == "get_Rotation" then return q elseif m == "set_Position" then p = v SETS = (SETS or 0) + 1 end end }
   return { moving = false, pos = function() return p end, roll = function(dx, dz) p = { x = p.x + dx, y = p.y, z = p.z + dz } end, call = function() return { call = function() return tr end } end, get_field = function(s, f) assert(f == "IsMoving") return s.moving end } end
 T = { tram(110.45, -217.66, -math.pi / 2), tram(108.49, -213.02, math.pi / 2), tram(111.65, -214.05, 0), tram(116.28, -212.9, 0) }
 sdk = { typeof = function(t) return t end, find_type_definition = function(t) return t end } function scene_object() return { call = function(_, m, t) assert(t == "app.CH8TramPuzzle") FOUND = FOUND + 1 return T end } end
 CFG = { busy = { busy = false }, marg = { jobs = {} }, mold = { items = function(a) return a end }, story = { my_chapter = function() return CH or 35 end } }
 function go(t) for _ = 1, math.floor(t * 50 + 0.5) do NOW = NOW + 0.02 CFG.tram.tick(NOW) local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end end
 function push(i, dx, dz, s) T[i].moving = true for _ = 1, 50 * s do T[i].roll(dx / 50 / s, dz / 50 / s) go(0.02) end T[i].moving = false end'''.replace("ROLE", role))
    L.execute(TRAM); L.execute("go(0.1)"); return L
def carry(a, b):
    out = [a.eval(f"SENT[{i}]") for i in range(1, a.eval("#SENT") + 1)]; a.execute("SENT = {}")
    for m in out: b.execute("CFG.tram.heard(MSG, NOW)".replace("MSG", repr(m)))
    return out
def at(L, i): return L.eval(f"string.format('%.1f %.1f', T[{i}].pos().x, T[{i}].pos().z)")
h, j = game("host"), game("joiner")
def same(i): return all(abs(h.eval(f"T[{i}].pos().{k}") - j.eval(f"T[{i}].pos().{k}")) < 0.05 for k in "xz")
rails = [h.eval(f"(function() local t = T[{i}].pos() local tr = T[{i}]:call():call() return (CFG.tram.rail(t.x, t.z, tr:call('get_Rotation'))) end)()") for i in range(1, 5)]
ok(rails == ["z-218", "z-213", "x112", "x116"], "each tram has a rail of its own, by its fixed coordinate: " + " ".join(rails))
h.execute("go(3)"); ok(h.eval("#SENT == 0 and SETS == nil"), "nobody pushes: nothing is told, nothing is moved")
h.execute("push(1, 6, 0, 1.5) go(1)"); out = carry(h, j); ok(out[-1] == "m|35|z-218|116.45|1" and len(out) <= 8, f"a push: told as it rolls and where it stopped ({len(out)} messages)")
j.execute("go(5)"); ok(at(j, 1) == "116.5 -217.7" or at(j, 1) == "116.4 -217.7", "the other game's tram stands there: " + at(j, 1)); ok(at(j, 2) == at(h, 2) and j.eval("#SENT") == 0, "the others stand still, and following is not told back")
j.execute("push(1, -6, 0, 1.5) go(1)"); carry(j, h); h.execute("go(5) push(1, 6, 0, 1.5) go(1)"); carry(h, j); j.execute("go(5)")
ok(same(1), "to and fro in turns within 30 s (the old rule dropped the third push): both at " + at(h, 1))
# both push the same one
h, j = game("host"), game("joiner")
for L, d in ((h, 4), (j, -3)): L.execute(f"T[3].moving = true for _ = 1, 50 do T[3].roll(0, {d} / 50) go(0.02) end")
a, b = [h.eval("SENT[#SENT]")], [j.eval("SENT[#SENT]")]
j.execute(f"CFG.tram.heard('{a[0]}', NOW)"); h.execute(f"CFG.tram.heard('{b[0]}', NOW)"); h.execute("SENT = {} T[3].moving = false go(1)"); carry(h, j); j.execute("SENT = {} T[3].moving = false go(5)")
carry(j, h); h.execute("go(3)"); ok(same(3) and at(h, 3).startswith("111.7 -210"), f"both push the same one at once: the host's place in both ({at(h, 3)} / {at(j, 3)})")
# not loaded, load, wrong things
j = game("joiner"); j.execute("K = T T = {} go(4) CFG.tram.heard('m|35|x116|-219.00|1', NOW) go(5) T = K go(6)"); ok(at(j, 4) == "116.3 -219.0", "told while my room was not loaded: done when it is")
j = game("joiner"); j.execute("K = T T = {} go(4) CFG.tram.heard('m|35|x116|-219.00|1', NOW) CFG.busy.busy = true go(1) CFG.busy.busy = false T = K go(6)"); ok(at(j, 4) == "116.3 -212.9", "a load forgets it")
j = game("joiner"); j.execute("for _, m in ipairs({ 'm|35|x116|-400|1', 'm|5|x116|-219|1', 'm|35|x116|abc|1', 'm|35||1|1', 'm|' }) do CFG.tram.heard(m, NOW) end go(5)"); ok(at(j, 4) == "116.3 -212.9" and j.eval("CFG.tram.n.errors") == 0, "too far for a rail, another chapter, broken words: nothing")
j = game("joiner"); j.execute("CH = 5 FOUND = 0 go(10)"); ok(j.eval("FOUND") == 0, "another chapter: never looked for")
j = game("joiner"); j.execute("state.local_pos.x = 20 FOUND = 0 go(10)"); ok(j.eval("FOUND") == 0, "far from the two rooms: never looked for")
ok('if all:find("trampuzzle", 1, true) then return' in cut("function X.refuse_name(all)", "local function dist2d"), "their presses stay with whoever made them")
i = src.index("function X.refuse_name(all)"); ok(src.index('"trampuzzle"', i) < src.index("X.scripted_name(all) and", i), "and that is asked before the mine cart's rule (sm1998)")
ok(src.index('sub(1, 2) == "m|"') < src.index('local ch, n, key = tostring(payload):match("^p|'), "kind 26: the new word before the press")
# ---- the gauntlets
L = LuaRuntime(); L.execute("items = { personal = true }"); L.execute(cut("function items.is_personal(id, cat)", "-- (13.54, 23 Dec) DISCARDED FUEL"))
p = lambda i, c=1: L.eval(f"items.is_personal('{i}', {c})")
ok(p("CH9_WP000") and p("CH9_WP001") and p("CH9_WP006"), "Joe's gauntlets: each player's own"); ok(not any(p(f"CH9_WP00{k}") for k in (2, 3, 4, 5)) and not p("CH9_WP0010"), "his hatchet, knives, spears and bombs are shared as before")
# ---- splitscreen: whose keys
SC = cut("CFG.leave = {", "-" * 94 + "\n-- (12.26) EVENT ENDS")
def ask(coop, vr="nil"):
    L = LuaRuntime()
    L.execute('''NOW, SENT, KEY, TOLD = 100, {}, {}, {} os = { clock = function() return NOW end } function say() end function peer_present() return true end function net_send(k, m) SENT[#SENT + 1] = m end function net_on(k, f) GET = f end function hook_method() end
 reframework = { is_drawing_ui = function() return false end, is_key_down = function(_, k) return KEY[k] == true end } state, pstat, draw = { remote_name = "Ann" }, {}, {} sdk = { find_type_definition = function() end }
 CFG = { localcoop = COOP, vr = VR, busy = {}, menu = {}, mp = { sign = function() return "" end }, ask = { q = {}, take = function() local a = BUTTON BUTTON = nil return a end }, body = { on_title = function() return false end }, savedir = {}, vsync = {}, cutskip = {}, stuck = {}, tvask = {}, retry = {},
  tapejoin = { KEY_YES = 0x59, KEY_NO = 0x4E, mid_text = function(t) DRAWN = DRAWN or t end } }
 function go(t) for _ = 1, t * 20 do NOW = NOW + 0.05 if CFG.leave.q then CFG.leave.update(NOW) end DRAWN = nil CFG.leave.draw(NOW) end end function press(k) go(0.2) KEY[k] = true go(0.2) KEY[k] = false end'''.replace("COOP", coop).replace("VR,", vr + ",", 1))
    L.execute(SC); L.execute("GET('quit|desk||') go(1)"); return L
L = ask("{ on = true, player = 2, keyboard = false }"); ok("Player 2: hold A = yes   hold B = no" in L.eval("DRAWN") and " Y " not in L.eval("DRAWN"), "splitscreen, a controller: " + L.eval("DRAWN").split("LOST.")[1].strip())
L.execute("press(0x59) press(0x4E)"); ok(L.eval("CFG.leave.q ~= nil and #SENT == 0"), "Y and N typed there answer nothing for them"); L.execute("BUTTON = true go(0.1)"); ok(L.eval("SENT[1] == 'ans|yes||' and CFG.leave.act.kind == 'desk'"), "their own A does")
L = ask("{ on = true, player = 1, keyboard = true }"); ok("Player 1: Y = yes   N = no  (Alt+Tab" in L.eval("DRAWN"), "splitscreen, the keyboard: Y and N"); L.execute("press(0x4E)"); ok(L.eval("SENT[1]") == "ans|no||", "and they answer")
L = ask("{ on = false }"); ok("LOST.   Y or hold A = yes   N or hold B = no   (" in L.eval("DRAWN"), "not splitscreen: the words as before (the headset's own are made from them)"); L.execute("press(0x59)"); ok(L.eval("SENT[1]") == "ans|yes||", "and the keys")
L = ask("nil", "{ headset = function() return true end, tell = function(t) TOLD[#TOLD + 1] = t end }"); L.execute("for _ = 1, 100 do NOW = NOW + 0.25 CFG.leave.say('Press a button: your game closes when its main menu is there.', 1) end"); ok(L.eval("#TOLD") == 2, "a headset is told what is only drawn, once in 20 s")
b = cut("function CFG.table21vr.tick(now)", "function CFG.table21vr.report()"); ok("CFG.leave.q.vis" in b and "CFG.stuck.theirs" in b, "a held A for these questions takes no card at the 21 table")
b = cut("function R.ride_tick(now)", "function R.cam(now)"); ok("R.other_question() then R.keys = {}" in b, "a held B for another question is no 'get out' of the car")
# ---- the engine's memory in the log
L = LuaRuntime(); L.execute('''NOW, SAID, USED = 0, {}, 40 function say(t) SAID[#SAID + 1] = t end tracer = { crumb_idle = function() end } CFG = {}
 sdk = { find_type_definition = function(t) if t == "via.memory" then return { get_method = function(_, m) return { call = function(_, _, id) if m == "getTotalSize" then return 251 * 1048576 end return USED * 1048576 end } end } end
  return { get_fields = function() return { { is_static = function() return true end, get_name = function() return "Default" end, get_data = function() return 1 end } } end } end }''')
L.execute(cut("CFG.heap = {", "function CFG.heap.report()")); L.execute("for i = 1, 60 do CFG.heap.look(i * 10) end"); n = L.eval("#SAID"); ok(n == 2 and L.eval("SAID[1]") == "engine memory: Default 40 of 251 MB", f"the engine's memory: a line every 5 minutes ({n} in 10)")
L.execute("USED = 220 for i = 61, 70 do CFG.heap.look(i * 10) end"); ok(L.eval("SAID[3]:find('Default IS NEARLY FULL', 1, true) ~= nil and #SAID <= 4"), "and at once when a heap is nearly full, once")
print("FAILED: %d" % bad if bad else "all ok"); raise SystemExit(bad != 0)
