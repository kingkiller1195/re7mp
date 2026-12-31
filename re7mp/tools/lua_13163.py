# 13.163: 21: a trump card of mine that begins after my turn, and taking a card / staying with VR controllers. Outside the game, with stand-ins. Run: py -3.12 tools/lua_13163.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); L.execute('''NOW = 10 os = { clock = function() return NOW end } SAID, MOVES, HOOK = {}, {}, {} function machine(st) return { st = st, set = 0 } end
 sdk = { to_managed_object = function(a) return a end, to_int64 = function(v) return v end, to_ptr = function(v) return v end, PreHookResult = { SKIP_ORIGINAL = "skip" }, typeof = function(t) return t end }
 V = { n = {}, f = { pl = machine("Select"), ci = machine("Remove") }, s = {}, state_of = function(f) return f.st end, send_to = function(f, s) f.st = s f.set = f.set + 1 end, say = function(t) SAID[#SAID + 1] = t end, move = function(m) MOVES[#MOVES + 1] = m end }
 function card(ty, it) return { ty = ty, it = it, get_field = function(s, f) return f == "Type" and s.ty or s.it end, get_address = function(s) return s end } end''')
L.execute(cut("    V.OVER = {", '    local MA, MG, F = "app.CardGameMaster"') + '''local SKIP, F, MG = "skip", "F.", "MG" local function hook(t, m, pre, post) HOOK[t .. m] = { pre, post } end\n''' + cut('    hook(F .. "CardGameUseItem", "start"', "    hook(MA, \"isFingerNum0\""))
def start(card, pl, hold="nil"): return L.eval("(function() V.f.pl.st = '%s' V.hold = %s C = %s return HOOK['F.CardGameUseItemstart'][1]({ 0, C }) end)()" % (pl, hold, card))
ok(start("card(2, 54)", "InventoryEndCheck") is None and start("card(2, 54)", "Select") is None, "in my turn: played as ever")
ok(L.eval("HOOK['F.CardGameUseItemupdate'][1]({ 0, C })") is None, "and goes on")
for st in ("NoDraw", "stay", "BKTakeCardCheck", "GoTo_BKDrawStart_PlayFirst", "End", "DrawCard"):
    if start("card(2, 54)", st) != "skip": ok(False, "after my turn, at " + st)
ok(start("card(2, 54)", "stay") == "skip" and L.eval("HOOK['F.CardGameUseItemupdate'][1]({ 0, C })") == "skip" and L.eval("#MOVES") == 0, "right after my stay (the report): it does not begin, its update neither, nothing is told")
ok(start("card(2, 34)", "Select", "NOW") == "skip", "my turn's machine says Select, but his move is waited for: not either")
ok(start("card(1, 34)", "End", "NOW") is None, "his cards are not touched")
L.execute("HOOK['MGsetUseItemPre'][1]({ 0, 0, 2, 45 })"); ok(L.eval("MOVES[1]") == "t45", "a card that is played is told as before")
ok(L.eval("HOOK['MGaddBankerHandItem'][1]()") == "skip" and L.eval("HOOK['MGaddBankerHandItem'][2]()") == 0, "the game's man gets no cards")
i = src.index("if V.kept and now - V.kept.at > 0.05"); L.execute("function rest(now) " + src[i:src.index("\n    end\n", i) + 9] + " end"); start("card(2, 54)", "stay"); L.execute("NOW = NOW + 0.1 rest(NOW)")
ok(L.eval("V.f.ci.st == 'stay' and V.kept == nil and V.kept_note > NOW"), "the machine of my cards is put back to rest, and it is said")
ok('CardItems_Action = "ci"' in src, "that machine is looked for at the table")
# --- the controllers
L = LuaRuntime(); L.execute('''NOW, HMD, A, B, CH, JOBS, TOLD = 0, true, false, false, 30, {}, {} V = { on = true, f = { pl = { st = "End" } }, state_of = function(f) return f.st end, send_to = function(f, s) f.st = s DONE = (DONE or "") .. s .. " " end }
 CFG = { busy = {}, menu = {}, tapejoin = {}, tvask = {}, vsync = {}, tp = { SEATED = { [30] = true } }, story = { my_chapter = function() return CH end }, marg = { jobs = JOBS }, vr = { ab = function() return HMD, A, B end, tell = function(t) TOLD[#TOLD + 1] = t end } }
 function go(n) for _ = 1, n or 3 do NOW = NOW + 0.1 CFG.table21vr.tick(NOW) local j = JOBS JOBS = {} CFG.marg.jobs = JOBS for _, f in ipairs(j) do f() end end end''')
L.execute(cut("CFG.table21vr = { n =", "function CFG.table21vr.report()"))
L.execute("A = true go()"); ok(L.eval("DONE == nil"), "not my turn: nothing")
L.execute("V.f.pl.st = 'Select' go()"); ok(L.eval("DONE == nil and #TOLD == 1"), "my turn: said; the A that was still down does nothing")
L.execute("A = false go() A = true go()"); ok(L.eval("DONE") == "BanTakeCardCheck ", "A: a card is taken, once")
L.execute("V.f.pl.st = 'Select' go() A = false go() B = true go()"); ok(L.eval("DONE") == "BanTakeCardCheck NoDraw ", "back to my turn, let go, B: I stay")
L.execute("DONE = nil B = false V.f.pl.st = 'End' go() V.f.pl.st = 'Select' go() CFG.menu = { open = true, which = 'MenuHolder/PauseMenuGUI' } A = true go() CFG.menu = {} go()"); ok(L.eval("DONE == nil"), "an A in the pause menu is none at the table, nor the same A after it")
L.execute("A = false go() CFG.tapejoin.incoming = {} A = true go() CFG.tapejoin.incoming = nil go()"); ok(L.eval("DONE == nil"), "nor one that answers a question of the mod's")
L.execute("A = false go() HMD = false A = true go() HMD = true CH = 5 V.on = false go()"); ok(L.eval("DONE == nil and #JOBS == 0"), "no headset, or not at the table: nothing")
raise SystemExit(1 if bad else 0)
