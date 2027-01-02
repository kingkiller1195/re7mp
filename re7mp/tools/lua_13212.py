# 13.212: crawling while down, who an enemy goes for, smoother changes, the opponent's trump card. Run: py -3.12 tools/lua_13212.py   (21 together: lua_13212_21.py)
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- crawling
L = LuaRuntime(); L.execute("""NOW, PRONE, LEG, WISH, NEEDS_LEG, HOOKS = 0, false, false, 0, false, {} pstat = {} function say() end
CFG = { busy = {}, marg = { jobs = {} }, guard = { cutscene = function() return SCENE end } }
local function part(t) return { call = function(_, n) if n == "get_isProne" then return PRONE elseif n == "get_isLegCut" then return STORY == true elseif n == "setReserveProne" then WISH = 3 elseif n == "setReserveStand" then WISH = 1 end end } end
local P = { get_address = function() return 1 end, call = function(_, _, t) return part(t) end } function player_object() return P end
sdk = { typeof = function(t) return t end, to_ptr = function(x) return x end, find_type_definition = function(t) return { get_method = function(_, m) return t .. m end } end, hook = function(m, pre, post) HOOKS[#HOOKS + 1] = post end }
function run(s) for i = 1, math.floor(s / 0.1) do NOW = NOW + 0.1 CFG.crawl.tick(NOW) while #CFG.marg.jobs > 0 do table.remove(CFG.marg.jobs)() end
  LEG = #HOOKS > 0 and HOOKS[1](0) == 1 if WISH == 3 and (not NEEDS_LEG or LEG) then PRONE = true WISH = 0 elseif WISH == 1 and not LEG and not STUCK then PRONE = false WISH = 0 end end end""")
L.execute(cut("CFG.crawl = { on = true", "function H.lock_update(now)"))
L.execute("run(3)"); ok(L.eval("not PRONE and CFG.crawl.n.asked == 0"), "not down: nothing is asked")
L.execute("pstat.downed = true run(2)"); ok(L.eval("PRONE and CFG.crawl.may_move() and #HOOKS == 0"), "down: I crawl and may move, without the leg's answer")
L.execute("pstat.downed = false run(5)"); ok(L.eval("not PRONE and not CFG.crawl.may_move() and CFG.crawl.n.up == 1"), "helped up: I stand again")
L.execute("NEEDS_LEG = true pstat.downed = true run(6)"); ok(L.eval("PRONE and CFG.crawl.leg == true"), "a game that wants the cut leg: its question is answered yes")
L.execute("pstat.downed = false run(3)"); ok(L.eval("not PRONE and CFG.crawl.leg == nil and not LEG"), "... and not any more once I am up")
L.execute("SCENE = true pstat.downed = true run(3)"); ok(L.eval("not PRONE"), "not in a scene"); L.execute("SCENE = false pstat.downed = false run(1) NEEDS_LEG = 'never' HOOKS = {} CFG.crawl.hooked = true pstat.downed = true run(20)")
ok(L.eval("CFG.crawl.n.gave_up == 1 and not CFG.crawl.may_move() and CFG.crawl.leg == nil"), "never lets me: given up, I lie pinned as before"); ok(L.eval("CFG.crawl.n.errors") == 0, "no errors " + str(L.eval("CFG.crawl.last_error")))
# (13.213) two ways to stay on the floor for good
L.execute("pstat.downed = false NEEDS_LEG = false run(6) pstat.downed = true NOW = NOW + 1 CFG.crawl.tick(NOW) LATE = CFG.marg.jobs CFG.marg.jobs = {} pstat.downed = false run(1.5) for _, f in ipairs(LATE) do f() end run(0.1)")
ok(L.eval("PRONE"), "helped up while the game still lays me down: it lays me down after that"); L.execute("run(6)"); ok(L.eval("not PRONE and CFG.crawl.mine == nil"), "... and I am stood up again")
L.execute("pstat.downed = true run(3) STUCK = true pstat.downed = false run(20)"); ok(L.eval("PRONE and CFG.crawl.mine == true"), "the game keeps me low for 20 s: not given up"); L.execute("STUCK = false run(8)"); ok(L.eval("not PRONE and CFG.crawl.mine == nil"), "... and up as soon as it lets me")
L.execute("pstat.downed = true run(3) STORY = true STUCK = true pstat.downed = false run(3)"); ok(L.eval("CFG.crawl.mine == nil"), "the story cut my leg: left to it")
# --- whom an enemy goes for
E = LuaRuntime(); E.execute("""NOW, HP = 100, 1 os.clock = function() return NOW end enemy = { hit = { joiner_hit = {} } } pstat = {} A = { pick = {}, health_frac = function() return HP end } R = { name = "Em3000" } PK = { who = "me", at = 90 } A.pick.Em3000 = PK""")
E.execute(cut("A.threat = { on = true", "function A.amb.look(ev)")); w = lambda dm=5, dt=8: E.eval(f"A.threat.want(R, PK, {dm}, {dt}, NOW, WHO)")
ok(w() is None, "nothing happened: no opinion")
E.execute("NOW = 101 HP = 0.97 enemy.hit.joiner_hit.Em3000 = 100.9"); ok(w() is None, "a scratch from the joiner is not enough"); E.execute("NOW = 102 HP = 0.90 enemy.hit.joiner_hit.Em3000 = 101.9"); ok(w() == "them", "the joiner hurts it more: it turns to them")
ok(w(5, 30) is None, "not across half the house"); E.execute("WHO = { down = true }"); ok(w() is None, "not to one who is down"); E.execute("WHO = nil PK.who, PK.at = 'them', 102 NOW = 103 HP = 0.6")
ok(w() is None, "the host's big hit, but it has only just turned: it stays 3 s"); E.execute("NOW = 105.5"); ok(w() == "me", "then it goes for the host"); E.execute("NOW = 140 PK.at = 100"); ok(w() is None, "half a minute later all is forgotten"); E.execute("HP = 0"); ok(w() is None, "health that reads 0: left to the old rules")
E.execute("CFG = { ids = { family = function() return 'em3600' end }, tgt = { think_of = function() return { get_field = function() return 2 end } end } }"); E.execute("do " + cut("A.amb = { MODE = 2", "-- (13.212) AN ENEMY REMEMBERS") + " end")
E.execute("NOW = 200 PK.at = 198"); ok(E.eval("A.amb.want(R, 'me', 3.5, 2.5)") == "me", "her ambush: no change 2 s after the last"); E.execute("PK.at = 190"); ok(E.eval("A.amb.want(R, 'me', 3.5, 2.5)") == "them", "but after a while"); E.execute("PK.at = 199"); ok(E.eval("A.amb.want(R, 'me', 3.5, 0.8)") == "them", "and at once for somebody at the hole")
# --- the changes of the body's clips
G = LuaRuntime(); G.execute("CFG = { gmot = { n = {}, BLEND = 6.0, by_key = { ['0/2'] = { frames = 60 } }, num = function(l, n) return n == 'get_Frame' and 15 or 30 end } }"); G.execute(cut("CFG.gmot.LOCO_BLEND = 12.0", "-- Plays a pair on layer 0"))
go = lambda c, want: G.eval(f"(function() CFG.gmot.cur = {c} local a, b = CFG.gmot.go_on({{}}, {want}) return a .. ' ' .. b end)()")
ok(go("{ id = 1, label = 'walk', dir = 'F' }", "{ bank = 0, id = 2, label = 'run', dir = 'F' }") == "30.0 12.0", "walk into run: the same part of the step"); ok(go("{ id = 1, label = 'walk', dir = 'F' }", "{ bank = 0, id = 2, label = 'crouch_walk', dir = 'F' }").endswith("18.0"), "down into a crouch takes longer")
ok(go("{ id = 1, label = 'walk', dir = 'F' }", "{ bank = 0, id = 2, label = 'run', dir = 'L' }") == "0.0 12.0", "another way at another pace: from the start"); ok(go("{ id = 1, label = 'heal' }", "{ bank = 0, id = 2, label = 'walk', dir = 'F' }") == "0.0 6.0", "everything else as before")
# --- the opponent's trump card
S = LuaRuntime(); S.execute("""DONE = {} ASK = 0 CFG = { marg = { jobs = {} } } local m = { get_field = function() return ASK end, call = function(_, n, a, b, c) DONE[#DONE + 1] = n .. a .. tostring(b) .. c end } V = { n = {}, master = function() return m end, slides = { 7, 9 } }"""); S.execute(cut("function V.slide(now)", "function V.play_his(now)"))
S.execute("V.slide(10) V.slide(10.2) for _, j in ipairs(CFG.marg.jobs) do j() end"); ok(S.eval("#DONE == 1 and DONE[1]") == "requestDealItem1false7", "a card slides to him"); S.execute("ASK = 3 V.slide(12)"); ok(S.eval("#V.slides") == 1, "the table is still at one: the next waits")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
