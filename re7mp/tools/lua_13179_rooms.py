# 13.179: a room the joiner stands in, with an enemy there, is not put away in the host's game (story). Outside the game, with stand-ins that behave as READ in re7.exe
# (type, method and field names from the dump). Run: py -3.12 tools/lua_13179_rooms.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += c is not True; print("ok   " if c is True else "FAIL ", what)
GAME = '''NOW, CHAPTER, THEIRS, PEER, DEAD, CUT, SENT = 100, 5, 5, true, false, false, {} os = { clock = function() return NOW end }
 function net_send(k, t) SENT[#SENT + 1] = t end function peer_present() return PEER end
 state = { role = "host", remote = { pos = { x = 0, y = 0, z = 0 } } } enemy = { roots = { { name = "Em4000_a", last_flags = 1, last_x = 5, last_y = 0, last_z = 0 } } } E1 = enemy.roots[1]
 CFG = { marg = { jobs = {} }, busy = {}, menu = {}, dw = { remote_dead = function() return DEAD end }, guard = { cutscene = function() return CUT end }, spawns = { want = {} }, waves = { MSG = 78 }, mold = { items = function(l) return l end },
  story = { my_chapter = function() return CHAPTER end, their_chapter = function() return THEIRS end } }
 WANT, ROOMS, ORDERS, STARTS = {}, {}, {}, 0
 function room(id, on, always) local r = { UniqueId = id, isAllTimeActivate = always or false, requestCount = 0, on = on, listed = true } r.set_field = function(_, f, v) assert(r[f] ~= nil, f) r[f] = v end
  r.get_field = function(_, f) assert(r[f] ~= nil, f) return r[f] end r.add_ref = function() return r end
  r.call = function(_, w) assert(w == "get_LoadTarget") return { call = function(_, g) assert(g == "get_Active") return r.on end } end ROOMS[id] = r return r end
 function look(r) if WANT[r.UniqueId] or r.isAllTimeActivate then if not r.on then r.on = true STARTS = STARTS + 1 end else r.on = false end end -- updateActivate(EnvLoadReceiver)
 function game() for _, r in pairs(ROOMS) do if r.listed then look(r) end end end -- the game's own turn: only what the host's sensor touches
 man = { isRequestDrawOff = false, HideRequest_ALLObject = false } man.get_field = function(_, f) if f == "CurrentOrderList" then return { call = function(_, w, i) if w == "get_Count" then return #ORDERS end return { call = function() return ORDERS[i + 1] end } end } end assert(man[f] ~= nil, f) return man[f] end
 man.call = function(_, w, id) assert(w == "isExistActivateEnvSceneList", w) return WANT[id] == true end
 act = { call = function(_, w, r) assert(w == "updateActivate(app.EnvLoadReceiver)", w) look(r) end }
 ctl = { call = function(_, w, id) assert(w == "getEnvLoatReceiver") local r = ROOMS[id] return r and r.on and r or nil end }
 sdk = { typeof = function(t) assert(t == "app.EnvLoadReceiver") end, get_managed_singleton = function(t) return ({ ["app.EnvCullingController"] = man, ["app.EnvActivateManager"] = act, ["app.AsyncLoadManager"] = { get_field = function(_, f) assert(f == "PrimaryCtlr") return ctl end } })[t] end }
 function scene_object() return { call = function() local l = {} for _, r in pairs(ROOMS) do l[#l + 1] = r end return l end } end
 MS, SAY = 16, "15" function step(s) local till = NOW + s while NOW < till do NOW = NOW + MS / 1000 if SAY and NOW - (SAID or 0) > 2 then SAID = NOW CFG.rooms.heard("r|" .. SAY) end
   CFG.rooms.tick(NOW) local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end game() end end
 room(15, true) room(10, true) room(20, false) room(105, true, true) WANT = { [15] = true, [10] = true } '''
def new():
    L = LuaRuntime(); L.execute(GAME); L.execute(cut("CFG.rooms = {", "-- (13.165, 31 Dec, the owner's list: \"Invisible molded")); L.execute("CFG.rooms.story.on = true"); L.execute("T = CFG.rooms.story"); return L
def away(L): L.execute("WANT[15] = nil ROOMS[15].listed = false step(1)")
L = new(); L.execute("step(2)"); ok(L.eval("ROOMS[15].isAllTimeActivate and not ROOMS[10].isAllTimeActivate and T.n.alone == 0"), "both there: only the joiner's room is marked, nothing changes yet")
L.execute("step(10)"); away(L); ok(L.eval("ROOMS[15].on and T.held[15].alone ~= nil and T.n.alone == 1 and STARTS == 0"), "the host walks off: the room stays, nothing was started")
L.execute("SAY = '10.15' WANT[10] = true step(3)"); ok(L.eval("T.held[15] ~= nil and T.held[10] ~= nil"), "in a doorway: both, no switching"); L.execute("SAY = '10' step(3)"); ok(L.eval("T.held[15] ~= nil"), "just left it: still kept")
L.execute("step(4)"); ok(L.eval("T.held[15] == nil and not ROOMS[15].on and not ROOMS[15].isAllTimeActivate and T.n.put_away == 1"), "left for good: the game puts it away though the host's sensor had dropped it")
L = new(); L.execute("step(2) for i = 1, 4 do room(30 + i, true) WANT[30 + i] = true end SAY = '31.32.33.34' step(6) k = 0 for _ in pairs(T.held) do k = k + 1 end"); ok(L.eval("k == 2"), "two at the most")
L = new(); L.execute("SAY = '20' step(3)"); ok(L.eval("not ROOMS[20].on and next(T.held) == nil and T.n.would_need_loading >= 1 and STARTS == 0"), "a room that is off is never switched on, only counted")
L = new(); L.execute("SAY = '105' step(3)"); ok(L.eval("next(T.held) == nil and ROOMS[105].isAllTimeActivate"), "the hall the game keeps on itself is not touched")
L = new(); L.execute("ROOMS[15].requestCount = 1 step(3)"); ok(L.eval("next(T.held) == nil"), "a room the level shuts is not kept"); L.execute("ROOMS[15].requestCount = 0 step(1) ROOMS[15].requestCount = 1 step(1)"); ok(L.eval("next(T.held) == nil and T.n.kept == 1"), "shut while it is kept: let go")
L = new(); L.execute("E1.last_x = 60 step(3)"); ok(L.eval("next(T.held) == nil"), "no enemy: nothing"); L.execute("CFG.spawns.want.x = {} step(1)"); ok(L.eval("T.held[15] ~= nil"), "one is on its way: kept")
L.execute("CFG.spawns.want = {} E1.last_flags = 0 step(12)"); ok(L.eval("next(T.held) == nil"), "nobody left for a while: let go")
for what, code in (("dead", "DEAD = true"), ("gone", "PEER = false"), ("another chapter", "THEIRS = 6"), ("Jack's scene hides rooms", "man.isRequestDrawOff = true"), ("switched off", "T.on = false"), ("silent", "SAY = nil step(6)")):
    L = new(); L.execute("step(2)"); away(L); L.execute(code + " step(1.5)"); ok(L.eval("next(T.held) == nil and not ROOMS[15].on and not ROOMS[15].isAllTimeActivate"), "let go: " + what)
L = new(); L.execute("step(2)"); away(L); L.execute("CFG.busy.busy = true CFG.rooms.tick(NOW)"); ok(L.eval("next(T.held) == nil and not ROOMS[15].isAllTimeActivate and #CFG.marg.jobs == 0"), "a load: at once, and no call into the level")
L.execute("step(3) CFG.busy.busy = nil SAY = nil step(6)"); ok(L.eval("not ROOMS[15].on and next(T.after) == nil and ROOMS[105].on"), "what the load left on is put away afterwards")
L = new(); L.execute("step(2)"); away(L); L.execute("CHAPTER = 7 step(1)"); ok(L.eval("next(T.held) == nil and not ROOMS[15].isAllTimeActivate"), "a tape: let go"); L.execute("CHAPTER = 6 THEIRS = 6 SAY = nil step(5)"); ok(L.eval("next(T.after) == nil"), "another chapter: the old rooms are forgotten")
L = new(); L.execute("CHAPTER, THEIRS = 4, 4 step(3)"); ok(L.eval("T.n.kept == 0"), "not in the guest house")
L = new(); L.execute("step(6)"); away(L); L.execute("MS = 18 step(8)"); ok(L.eval("T.held[15] ~= nil"), "a little slower: stays"); L.execute("MS = 30 step(9)"); ok(L.eval("T.held[15] == nil and T.n.slow == 1 and not ROOMS[15].on"), "clearly slower for seconds: let go")
L.execute("WANT[15] = true ROOMS[15].listed, ROOMS[15].on = true, true MS = 16 step(20)"); ok(L.eval("T.held[15] == nil"), "and not tried again soon"); L.execute("step(170)"); ok(L.eval("T.held[15] ~= nil"), "but later")
L = new(); L.execute("step(2)"); away(L); L.execute("E1.last_y = -9 step(1)"); ok(L.eval("T.n.fell == 1"), "one that falls all the same is counted")
L = new(); L.execute("state.role = 'join' ORDERS = { 15, 10 } step(1)"); ok(L.eval("SENT[1] == 'r|10.15' and next(T.held) == nil"), "the joiner tells the rooms it stands in and keeps nothing")
ok(L.eval("CFG.rooms.report().story.counts ~= nil"), "it is in the report")
raise SystemExit(1 if bad else 0)
