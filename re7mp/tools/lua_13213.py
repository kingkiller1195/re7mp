# 13.213, the review of 13.211 and 13.212: the cop's second script waits for the first, the second TV always lets go, the speed comes back first, the item menu is not the game. Run: py -3.12 tools/lua_13213.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the cop: the real row, the real trig_run
L = LuaRuntime(); row = cut('    { pat = "^600_Event_Dave_NearWaitByWindow_FFS$"', "\n    { pat").rstrip().rstrip(",")
row = row[:row.index(" end },") + 6] if " end }," in row else row
L.execute("""NOW, BEGUN, SAID = 0, 0, {} FAR = nil GS = { m = {}, n = {}, SCENE_WAIT_S = 60, begin = function() BEGUN = BEGUN + 1 end, trigger_of = function() return { get_field = function() return true end } end, note = function(t) SAID[#SAID + 1] = t end, state = function(f) return f.st end }
 CFG = { gsync = GS } R = { name = "600_Event_Dave_NearWaitByWindow_FFS", go = { call = function() return true end } }""")
L.execute(cut("function GS.by_name(name)", "\nfunction GS.runaway_wait")); L.execute(cut("function GS.trig_run(", "\n-- (13.199)")); L.execute("U = " + row)
run = lambda t: L.execute("NOW = %s GS.trig_run('k', R, LIST, NOW, U)" % t)
L.execute("F = { st = 'state00' } GS.m.far = { name = '600_Event_Dave_FarWaitByWindow_FFS', fsm = F } LIST = { { at = 0, to = 'fired' } }"); run(1)
ok(L.eval("BEGUN == 0 and #LIST == 1"), "his first scene still runs here: the second waits, and is not forgotten")
L.execute("F.st = 'StateEnd'"); run(9); ok(L.eval("BEGUN == 1 and #LIST == 0"), "the first is over: the second begins")
L.execute("F.st, R.ran_on, LIST = 'state00', nil, { { at = 0, to = 'fired' } }"); run(121); ok(L.eval("BEGUN == 1 and #LIST == 0"), "never over: left to my own player, nothing forced")
L.execute("GS.m = {} R.ran_on, LIST = nil, { { at = 200, to = 'fired' } }"); run(201); ok(L.eval("BEGUN == 1 and #LIST == 1"), "the first is not loaded here: the second would run into its dead end, so it waits")
# --- the second TV
T = LuaRuntime(); T.execute("""NOW, FREE, GIVEN, ST, PLAY = 0, false, 0, "TV_On", false
 PO = { call = function(_, m, v) if m == "get_isPlayerNoneOperatable" then return not FREE end if m:find("switchPlayer") then GIVEN = GIVEN + 1 FREE = true end end }
 GE = { call = function() return PLAY end } function player_object() return { call = function(_, _, t) return t == "app.PlayerOrder" and PO or GE end } end
 sdk = { typeof = function(t) return t end } CFG = { tvask = { n = {} }, gsync = { state = function() return ST end } } T = CFG.tvask
 function go(s) for _ = 1, s * 10 do NOW = NOW + 0.1 T.let_go(NOW) end end function sit() R = { fsm = 1, i_watch = NOW } T.watch = { r = R, at = NOW } FREE, GIVEN = false, 0 end""")
T.execute(cut("function CFG.tvask.let_go(now)", "\nfunction CFG.tvask.update(now)"))
T.execute("sit() go(60)"); ok(T.eval("GIVEN == 0 and T.watch ~= nil"), "the video runs: nothing is touched")
T.execute("ST = 'TV_Off_End' go(4)"); ok(T.eval("GIVEN == 1 and FREE and T.watch == nil and R.i_watch == nil"), "over, and still held: let go, once")
T.execute("ST = 'TV_On' sit() FREE = true ST = 'TV_Off_End' go(4)"); ok(T.eval("GIVEN") == 0, "over, and the game let go itself: nothing")
T.execute("ST = 'TV_On' sit() PLAY = true ST = 'TV_Off_End' go(4)"); ok(T.eval("GIVEN") == 0, "a scene holds me: left to the scene")
T.execute("ST, PLAY = 'TV_On', false sit() go(203)"); ok(T.eval("GIVEN") == 1, "hangs for 200 s: let go")
# --- the speed, and the item menu
S = LuaRuntime(); S.execute("C = { n = { stopped = 0 }, fast = 1, QUIET_S = 1, note = function() end, speed = function(v) SPEED = v end } CFG = { vsync = {} }"); S.execute(cut("function C.stop(why, now)", "\nfunction C.tick"))
S.execute("C.stop('over', 1)"); ok(S.eval("SPEED == 1 and C.fast == nil"), "a skipped scene ends at speed 1, also when the voices can not be stopped")
M = LuaRuntime(); M.execute("RE7 = {} sdk = { to_managed_object = function(o) return o end } function thing(n) return { get_type_definition = function() return { get_full_name = function() return n end } end } end")
M.execute(cut("    local function remember_this(args)", "\n    local function raw(args, i)").replace("local function", "function", 1))
ok(M.eval("remember_this({ 0, thing('app.InventoryContextMenu'), 2 }) == false and RE7.captured_gm == nil and remember_this({ 0, thing('app.GameManager'), 2 }) and RE7.captured_gm ~= nil"), "the bag's small menu is not taken for the game")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
