# 13.158: the 30 Dec Nightmare report: rooms of the joiner, whose kill, a door opened in a room that is off, the compactors' level. Run: py -3.12 tools/lua_13158_nightmare_pair.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 0 os.clock = function() return NOW end SENT = {} function net_send(k, t) SENT[#SENT + 1] = t end function peer_present() return PEER ~= false end function say() end function hook() end
 state = { role = "host" } CHAPTER = 31 function run() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end
 CFG = { marg = { jobs = {} }, busy = {}, story = { my_chapter = function() return CHAPTER end }, waves = { MSG = 78 }, mold = { items = function(l) return l end } }'''
# --- rooms: the game's list, touched by its own player and by ours
L = LuaRuntime(); L.execute(BASE + '''
 function order(id) return { id = id, call = function(o) return id end, add_ref = function(o) return o end } end
 ALL = { order(1), order(2), order(3), order(4) } LIST = {}
 L_ = { call = function(_, w, i) if w == "get_Count" then return #LIST end return LIST[i + 1] end }
 PRE = {} man = { get_field = function() return L_ end, call = function(_, w, o) if PRE[w] then PRE[w]({ 0, 0, o }) end
   if w == "addCurrentOrder" then for _, x in ipairs(LIST) do if x == o then return end end LIST[#LIST + 1] = o else for i, x in ipairs(LIST) do if x == o then table.remove(LIST, i) return end end end end }
 sdk = { get_managed_singleton = function() return man end, typeof = function() end, to_managed_object = function(o) return o end, hook = function(m, pre) PRE[m] = pre end,
   find_type_definition = function() return { get_method = function(_, n) return n end } end }
 function scene_object() return { call = function() return ALL end } end
 function ids() local t = {} for _, o in ipairs(LIST) do t[#t + 1] = o.id end table.sort(t) return table.concat(t, ".") end
 function step(s) NOW = NOW + s CFG.rooms.tick(NOW) run() end''')
L.execute(cut("CFG.rooms = {", "-- (13.122, 29 Dec, docs/ENDLESS.md, the owner:"))
L.execute('step(1) man:call("addCurrentOrder", ALL[1]) step(1)'); ok(L.eval("ids()") == "1", "alone in the room: nothing is added")
L.execute('CFG.rooms.heard("r|3.4") step(1)'); ok(L.eval("ids()") == "1.3.4", "the joiner's rooms are on as well")
L.execute('man:call("addCurrentOrder", ALL[3]) man:call("removeCurrentOrder", ALL[3]) CFG.rooms.heard("r|3.4") step(1)'); ok(L.eval("ids()") == "1.3.4", "the host walks through one and out again: it stays on for the joiner")
L.execute('man:call("addCurrentOrder", ALL[4]) CFG.rooms.heard("r|2") step(1)'); ok(L.eval("ids()") == "1.2.4", "the joiner leaves both: the one the host stands in stays, the other goes")
L.execute('step(8)'); ok(L.eval("ids()") == "1.4", "no word for a while: only the host's own")
L.execute('CFG.rooms.heard("r|3") step(1) CFG.busy.busy = true step(1) CFG.busy.busy = nil LIST = {}'); ok(L.eval("next(CFG.rooms.mine) == nil and CFG.rooms.orders == nil"), "a load forgets everything")
L.execute('state.role = "join" LIST = { ALL[2], ALL[1] } SENT = {} step(1) step(1)'); ok(L.eval("#SENT == 1 and SENT[1]") == "r|1.2", "the joiner tells its rooms once, in order")
ok(src.count("net_on(CFG.waves.MSG") == 1 and "if CFG.rooms and CFG.rooms.heard(p) then return end" in src, "one receiver for the kind, and it hands the rooms on")
# --- whose kill
L = LuaRuntime(); L.execute(BASE + ' CFG.endless = { main = true, CHAPTER = 31, my_kills = 0 } E = CFG.endless')
L.execute(cut("E.CREDIT_S = 8", "function E.scores() --"))
L.execute('NOW = 100 E.theirs("a") NOW = 101 E.theirs("a") E.theirs("b") NOW = 120 E.theirs("a") E.kills = 7 E.split()')
ok(L.eval("E.their_kills") == 3 and L.eval("E.my_kills") == 4, "7 dead, 3 by the joiner (one spawn point twice), 4 by the host")
# --- a door opened in a room that is off
L = LuaRuntime(); L.execute(BASE + ''' ST, LOCKED, OPENED = 0, true, 0 CFG.door = { doors = { x = { d = 1 } }, ours = {}, retry = {}, n = {}, RETRY_S = 1, old_try = function() return OLD end, chapter = function() return CHAPTER end, note = function() end,
 get = function(_, w) if w == "get_doorState" then return ST end return LOCKED end, is_open = function(s) return s >= 3 and s <= 5 end, try = function() LOCKED = false end, open_door = function() OPENED = OPENED + 1 ST = 5 end } D = CFG.door''')
L.execute(cut("CFG.door.asleep, CFG.door.WAKE_TRIES", "CFG.door.NEVER_X") if "CFG.door.NEVER_X" in src else cut("CFG.door.asleep, CFG.door.WAKE_TRIES", "CFG.door.n_never = {"))
L.execute('D.wake_later("x", D.doors.x, "open", 31) D.wake_tick(10)'); ok(L.eval("OPENED == 0 and LOCKED"), "its room is still off: nothing is done")
L.execute('ST = 1 D.wake_tick(20)'); ok(L.eval("OPENED == 1 and not LOCKED"), "awake, and locked again: unlocked and opened")
L.execute('D.wake_tick(30) D.wake_tick(40)'); ok(L.eval("next(D.asleep) == nil and OPENED == 1"), "it stayed open: done")
L.execute('ST = 1 LOCKED = true D.wake_later("x", D.doors.x, "open", 31)'); ok(L.eval("next(D.asleep) == nil"), "a door that was awake is left to the old way")
L.execute('ST = 0 D.wake_later("x", D.doors.x, "open", 31) OLD = true ST = 1 D.wake_tick(60)'); ok(L.eval("next(D.asleep) == nil and LOCKED"), "over a shared retry it is forgotten")
# --- the compactors
L = LuaRuntime(); L.execute(BASE + ''' LV = 0 sdk = { get_managed_singleton = function() return { get_field = function() return LV end, set_field = function(_, _, v) LV = v end, call = function() return 5 end } end } CFG.scrap = { MSG = 79, n = {} } S = CFG.scrap''')
L.execute(cut("function CFG.scrap.crusher()", "function CFG.scrap.tick(now)"))
L.execute('for i = 1, 5 do S.level_tick(i) end'); ok(L.eval("#SENT") == 0, "level 0: nothing to tell")
L.execute('LV = 1 for i = 6, 20 do S.level_tick(i) end'); ok(L.eval("#SENT == 3 and SENT[1]") == "l|1", "mine was upgraded: told three times")
L.execute('SENT = {} S.level_heard(1) S.level_heard(2) run() for i = 21, 30 do S.level_tick(i) end'); ok(L.eval("LV == 2 and #SENT == 0"), "theirs is higher: taken over, and not told back")
L.execute('S.level_heard(1) S.level_heard(9) run()'); ok(L.eval("LV") == 2, "a lower or an impossible one changes nothing")
# --- holds
ok(src.count("most = 12 }") == 3 and "A.rg.MOLD_MOST_S, A.rg.MOLD_REST_S" in src, "a Molded holds 12 s at the most, and then all of them rest")
raise SystemExit(1 if bad else 0)
