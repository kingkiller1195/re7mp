# 13.178 scenes: no pull after a load both made or a gap in the signal, walking down is no fall, a scene of theirs waits for my menu, hints are no menu, a tape stopped for both, lines ended after a skip.
# Outside the game, with stand-ins. Run: py -3.12 tools/lua_13178_scenes.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW, SENT, SAID, POS = 1000, {}, {}, { 0, 0, 0 } os = { clock = function() return NOW end } function say(t) SAID[#SAID + 1] = t end PEER = true function peer_present() return PEER end
 function net_send(k, m) SENT[#SENT + 1] = m end function net_on() end function has() return false end FLAG_NOPOSE = 32 pstat = {} tracer = { crumb = function() end } HOOK = {} function hook_method(t, m, f) HOOK[t .. "." .. m] = f end
 state = { role = "join", local_pos = { x = 0, y = 1.6, z = 0 }, render_pos = { x = 18, y = 1.6, z = 0 } } function player_object() return {} end give = { player_pose = function() return POS[1], POS[2], POS[3] end } '''
# --- the load check
def check():
    L = LuaRuntime(); L.execute(BASE + '''CFG = { padkeys = { word = function(a) return a end }, DEFAULT_NAME = "x", busy = {}, together = { their_load_at = -100 }, retry = {}, story = { my_chapter = function() return 5 end }, tp = { seated = function() return false end }, stuck = {},
 chap = { SETTLE_S = 10, their_now = function() return 5 end, rank = function() return 2 end, name = tostring }, flow = { on = true, mine_ch = 5, rows = function() return ROWS end }, match = { on = true, n = { steps = 0 } } } ROWS = {}
 function go(t) for _ = 1, t do NOW = NOW + 1 CFG.loadcheck.update(NOW) end end function load() CFG.busy.ended_at = NOW end''')
    L.execute(cut("CFG.loadcheck = { on = true", "\nfunction CFG.loadcheck.report")); L.execute("CFG.loadcheck.tp_tick = function() MOVED = (MOVED or 0) + 1 CFG.loadcheck.tp = nil end"); return L
L = check(); L.execute("CFG.retry.shared_at = NOW - 6 load() go(30)")
ok(L.eval("MOVED == nil and CFG.loadcheck.n.tp_not_needed == 1 and CFG.stuck.toast:find('18 m away') ~= nil"), "a Retry both made: not pulled over, a line says how far they are")
L = check(); L.execute("CFG.together.their_load_at = NOW - 40 load() go(30)"); ok(L.eval("MOVED == nil"), "both loaded the same save from the title: not pulled over")
L = check(); L.execute("CFG.together.their_load_at = NOW - 40 load() ROWS = { { mine = 25, theirs = 1400, chapter_theirs = 5 } } go(15) ROWS = {} go(20)"); ok(L.eval("MOVED == 1"), "both loaded, but my save was far behind (17:33 on 30 Dec): brought as before")
L = check(); L.execute("CFG.retry.shared_at = NOW - 6 load() ROWS = { { mine = 900, theirs = 1000, chapter_theirs = 5 } } go(15) ROWS = {} go(20)")
ok(L.eval("MOVED == nil"), "a shared Retry, 'behind' only because they were quicker (04:22 on 31 Dec): not pulled over")
L = check(); L.execute("load() go(30)"); ok(L.eval("MOVED == 1"), "only I loaded, into their running game: brought as before")
L = check(); L.execute("CFG.together.their_load_at = NOW load() CFG.loadcheck.jumped_at = NOW go(30)"); ok(L.eval("MOVED == 1"), "a chapter behind and jumped: brought as before")
L = check(); L.execute("CFG.busy.ended_at = NOW go(70) MOVED = nil PEER = false go(3) PEER = true go(10)"); ok(L.eval("MOVED == nil and CFG.loadcheck.n.started_by_peer == 1"), "the signal was gone for 3 s in the middle of play: nobody is moved")
L = check(); L.execute("CFG.busy.ended_at = NOW go(70) MOVED = nil PEER = false go(90) ROWS = { { mine = 1, theirs = 2, chapter_theirs = 5 } } PEER = true go(3) CFG.match.n.steps = 1 ROWS = {} go(5)")
ok(L.eval("MOVED == 1"), "away for 90 s and really behind since: brought")
# --- the floor hold and the journal
L = LuaRuntime(); L.execute(BASE + "CFG = { story = { HOLD_S = 6, HOLD_MAX_FIXES = 60, put_back = 0, crumb = function() end, clean = function() end, note = function() end }, tp = {}, busy = {} } PUT = 0")
L.execute(cut("CFG.tp.moves, CFG.tp.jumps = {}, {}", "\n-- Where the other player's feet are")); L.execute(cut("function CFG.story.hold_tick(now)", "\n-- (13.101, 27 Dec"))
L.execute('''Vector3f = { new = function() return {} end } function CFG.tp.place(p, x, y, z) pcall(CFG.tp.wrote, p, x, y, z) PUT = PUT + 1 POS = { x, y, z } end
 function run(v, t) local v0 = v PUT, POS = 0, { 0, 0, 0 } CFG.story.hold = { until_t = NOW + 6, x = 0, y = 0, z = 0, id = "teleport", fixes = 0, at = NOW, next = NOW, from = { x = 99, y = 0, z = 0 } }
 for _ = 1, t * 20 do NOW = NOW + 0.05 local p0 = PUT v = v0 or v POS[2] = POS[2] - (v0 or FALL) * 0.05 FALL = (FALL or 0) + 9.8 * 0.05 CFG.story.hold_tick(NOW) if PUT > p0 then FALL = 0 end end return PUT end''')
ok(L.eval("run(1.8, 7)") == 0, "down the stairs or a lift after an F4: left alone, also at the end of the hold")
L.execute("FALL = 0"); n = L.eval("run(nil, 5)"); ok(n >= 5 and L.eval("POS[2] > -3"), "a real fall through a floor that is not there: held as before")
ok(L.eval("#CFG.tp.moves > 0 and CFG.tp.moves[1].line > 0 and CFG.tp.moves[1].n >= 1"), "every move is written down with the line that made it")
# --- a scene waits for my menu
L = LuaRuntime(); L.execute(BASE + '''CFG = { padkeys = { word = function(a) return a end }, DEFAULT_NAME = "x", menu = { open = true, which = "MenuHolder_Chapter/InventoryMenu" }, story = { MSG = 12, on = true, force = true, recent = {}, received = 0, watch = {}, NEVER = {}, DEATH_SCENES = {}, n_denied = {},
 denied_why = function() end, event = function() end, note = function() end, follow = function(id) MOVE = (MOVE or 0) + 1 CAM = CFG.story.their_cam end, force_request = function(id) PLAY = id end, close_inventory_for = function() CLOSED = (CLOSED or 0) + 1 return true end } }''')
L.execute(cut("function CFG.story.receive(payload, test)", "\n-- (13.33, the 20 Dec reports"))
SC = "CFG.story.receive('c03e50_01|1.0|2.0|3.0|1.0|2.0|3.0|h5|c')"
L.execute(SC + " NOW = NOW + 0.1 CFG.story.menu_tick(NOW)"); ok(L.eval("MOVE == nil and PLAY == nil and CLOSED == 1"), "my inventory is open: nothing is lost, it is being closed")
L.execute("CFG.menu.open = false NOW = NOW + 1 CFG.story.menu_tick(NOW)"); ok(L.eval("MOVE == 1 and PLAY == 'c03e50_01' and CAM == true and CFG.story.menu_wait == nil"), "closed: the move and the scene, once")
L.execute("MOVE, PLAY = nil, nil CFG.menu.open = true " + SC + " CFG.story.recent.c03e50_01 = NOW + 1 CFG.menu.open = false NOW = NOW + 2 CFG.story.menu_tick(NOW)"); ok(L.eval("MOVE == nil and PLAY == nil"), "my own level started it meanwhile: nothing more")
L.execute("CFG.story.recent = {} CFG.menu.open = false " + SC); ok(L.eval("MOVE == 1 and PLAY == 'c03e50_01'"), "no menu: at once, as before")
# --- what is a menu
L = LuaRuntime(); L.execute(BASE + '''CH = 5 CFG = { lm = { is_open = function(g) return g.on end, all_guis = function() return LIST, "x" end }, story = { my_chapter = function() return CH end }, together = { NOT_IN = { [3] = true, [28] = true } } } state.remote = {}
 function gui(p) return { path = p, gui = { on = false, call = function(_, m) if m == "get_Enabled" then return true end return { call = function() return true end } end } } end
 HINT, TITLE, BAG = gui("SystemObject/MenuManager/TutorialGUI"), gui("GUI_menu"), gui("MenuHolder_Chapter/InventoryMenu") LIST = { HINT, TITLE, BAG }
 function go(t) for _ = 1, t * 20 do NOW = NOW + 0.05 CFG.menu.update(NOW) end return CFG.menu.open end''')
L.execute(cut("CFG.menu = { guis = {}", "\n-- Is MY open menu an inventory-like one")); L.execute(cut("CFG.menu.INV_WORDS", "\nfunction CFG.menu.in_inventory")); L.execute("go(2)")
ok(L.eval("(function() HINT.gui.on = true return go(1) end)()") is False, "the game's hint text is no menu")
ok(L.eval("(function() TITLE.gui.on = true return go(1) end)()") is False, "the title's menu, still showing in the middle of the game, is none")
ok(L.eval("(function() CH = 3 return go(1) end)()") is True, "at the title it is one"); L.execute("CH = 5 go(2)")
ok(L.eval("(function() BAG.gui.on = true return go(1) end)()") is True, "the inventory is one, as before")
# --- the tape
def game():
    L = LuaRuntime(); L.execute(BASE + '''CH, EXITS = 10, 0 GM = { call = function(_, m) if m == "exitFoundFootage" then HOOK["app.GameManager.exitFoundFootage"]() EXITS = EXITS + 1 CH = 5 end end } sdk = { get_managed_singleton = function() return GM end }
 CFG = { padkeys = { word = function(a) return a end }, DEFAULT_NAME = "x", busy = {}, retry = { thaw = function() end }, story = { my_chapter = function() return CH end }, chap = { name = tostring, blockers = function() return WHY end },
 tapejoin = { MSG = 30, n = { replies_in = 0, bad_message = 0 }, ITEMS = {}, TAPE_CHAPTERS = { [7] = true, [10] = true, [11] = true, [12] = true }, tell = function(t) TOLD = t end, note = function() end, item_of = function() end } }''')
    L.execute(cut("CFG.tapejoin.STOP_S, CFG.tapejoin.STOP_CHECK_S", "\n-- may the question be shown?")); L.execute(cut("function CFG.tapejoin.on_message(payload, now)", "\nnet_on(CFG.tapejoin.MSG")); return L
a, b = game(), game(); a.execute("GM:call('exitFoundFootage')"); m = a.eval("SENT[1]"); ok(m == "stop||10", "I stop the tape: told")
b.execute(f"WHY = 'a game menu is open' CFG.tapejoin.on_message('{m}', NOW) CFG.tapejoin.stop_tick(NOW)"); ok(b.eval("EXITS == 0 and TOLD ~= nil"), "theirs waits while a menu of its own is open")
b.execute("WHY = nil CFG.tapejoin.stop_tick(NOW + 1) CFG.tapejoin.stop_tick(NOW + 2)"); ok(b.eval("EXITS == 1 and #SENT == 0"), "then it stops too, once, and does not send it back")
c = game(); c.execute(f"CH = 5 CFG.tapejoin.on_message('{m}', NOW) CFG.tapejoin.stop_tick(NOW)"); ok(c.eval("EXITS == 0"), "not in that tape: nothing")
# --- the rest, by its text
ok("pcall(CFG.vsync.end_lines) -- (13.178)\n    C.quiet_until" in src and "V.end_lines() -- (13.178)\n    V.n.skipped" in src and 'call("requestEndAllMessage")' in src, "a skipped scene and a skipped film end their spoken lines")
ok("pcall(S.menu_tick, now)" in src and "pcall(T.stop_tick, now)" in src and "pcall(T.look, now)" in src, "all of it is asked for every frame")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
