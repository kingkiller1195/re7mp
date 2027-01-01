# 13.182: the report of 1 Jan (autosave of both, hatch Jack, Mia's health, the wall, the line said every frame, a retry that fell further, cards on the title screen). Stand-ins, no game. Run: py -3.12 tools/lua_13182.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).resolve().parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i + 1)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- a line started again in every frame
L = LuaRuntime(); L.execute("V = { n = {} }"); L.execute(cut("V.AGAIN_S, V.last_start", "-- inside the hook, after the game started a line"))
L.execute("TOLD = 0 for i = 0, 2400 do if not V.every_frame('Em3000', 'a', i / 20) then TOLD = TOLD + 1 end end"); ok(L.eval("TOLD") == 1, "the same line 20 times a second for two minutes: told once")
ok(L.eval("V.every_frame('Em3000', 'b', 120) == false and V.every_frame('Em3000', 'a', 125) == false"), "another line, and the same one after a pause: told")
# --- a retry that fell further here
L = LuaRuntime(); L.execute("F = { peer = {} } CFG = { retry = { QUIET_S = 90 } }"); L.execute(cut("F.RETRY_LAG_S = 5", "F.REARM_S, F.MAX_REVERTS"))
L.execute("CFG.retry.shared_at = 100 F.peer[1] = { num = 1100, fell_at = 102 }"); ok(L.eval("F.behind_after_retry(1, 800, 105)") is True, "they fell to 1100, I to 800: pulled up")
ok(not L.eval("F.behind_after_retry(1, 1100, 105)"), "both at 1100: played again, nothing is pulled"); L.execute("F.peer[1] = { num = 1200 }"); ok(not L.eval("F.behind_after_retry(1, 1100, 105)"), "their fall is not known yet: no")
# --- Mia
L = LuaRuntime(); L.execute("W = {} enemy = { hit = { R = { wrote = {} } } } CFG = { ids = { family = function(n) return n:lower() end } } P = { n = {}, write = function(_, h, m) W[#W + 1] = h .. '/' .. m return 'x' end } function note() end R0 = { name = 'Em2000' }")
L.execute(cut("P.MIA_S = 2", "-- JOINER, called for every copy"))
L.execute("r = {} function t(now, mine, lmax, host, max, nm) return P.mia_up({ name = nm or 'Em2000' }, r, { max = max }, mine, lmax, host, now) end")
L.execute("t(0, 1, 700, 2000, 2000) t(1, 1, 700, 2000, 2000)"); ok(L.eval("#W") == 0, "she has just got up: not written at once")
L.execute("t(2.1, 1, 700, 1900, 2000)"); ok(L.eval("#W == 1 and W[1] == '1900/2000' and r.max == 2000"), "after 2 s: the host's health and maximum")
ok(L.eval("t(3, 1900, 2000, 1900, 2000)") is False and L.eval("t(9, 1400, 2000, 1700, 2000)") is False, "then the ordinary way again, a hit of mine is not undone")
ok(L.eval("t(10, 1, 700, 1, 700)") is False, "the host's at her end as well: left alone"); ok(L.eval("t(11, 1, 700, 700, 700, 'Em3000')") is False, "Jack: not this rule")
# --- the wall
L = LuaRuntime(); L.execute("jx = 10 CFG = {} state = {} K = { jack = function() return { go = { call = function() return { call = function() return { x = jx, z = 13 } end } end } } end }")
L.execute(cut("function K.seen(u, rp)", "function K.update(now)")); L.execute("u = { key = 'wall' } rp = { x = 13.2, z = 13 }")
L.execute("state.render_fwd = { -1, 0, 0 }"); ok(L.eval("K.seen(u, rp)") is True, "walking backwards, eyes on Jack: it waits"); L.execute("state.render_fwd = { 1, 0, 0 }"); ok(L.eval("K.seen(u, rp)") is False, "turned away: he may")
# --- the autosave of both, between two games
A = '''NOW = 0 os.clock = function() return NOW end SENT = {} JOBS = {} SAVED = 0 CAN = true BEHIND = 0 GUARD = nil
function say() end function net_on(k, f) HEAR = f end function net_send(k, p) SENT[#SENT + 1] = p end function peer_present() return true end
local function obj(n, x) local p = { x = x, y = 0, z = 0 } return { call = function(_, m) if m == 'get_Name' then return n end return { call = function() return p end } end } end
WHO, WHERE, ME = obj('50_AutoSave', 5), obj('RetryPos', 6), obj('Pl0000', 1)
function player_object() return ME end function scene_object() return { call = function(_, _, n) return n == '50_AutoSave' and WHO or n == 'RetryPos' and WHERE or nil end } end
sm = { f = false, get_field = function(s) return s.f end, call = function(s, m, who, where) if m == 'isNowSaving' then return false end PRE({ 0, 0, who, where, 0 }) if CAN then s.f = true SAVED = SAVED + 1 LAST = { who, where } end POST(1) s.f = false end }
sdk = { get_managed_singleton = function() return sm end, to_int64 = function(a) return type(a) == 'number' and a or a == nil and 0 or 1 end, to_managed_object = function(a) return a end }
function hook_method(_, _, a, b) PRE, POST = a, b return true end
state, pstat = { remote_name = 'P' }, {} CFG = { marg = { jobs = JOBS }, busy = {}, guard = { why = function() return GUARD end }, chap = { rank = function(c) return c == 5 and 1 or nil end }, story = { my_chapter = function() return 5 end }, loadcheck = { parts = function() return { behind = BEHIND } end } }
function run(to) while NOW < to do NOW = NOW + 0.1 CFG.saveboth.update(NOW) while #JOBS > 0 do table.remove(JOBS, 1)() end end end
'''
code = cut("CFG.saveboth = { on = true", "-- (13.182, 1 Jan, the owner: \"put the rank cards")
def game():
    L = LuaRuntime(); L.execute(A); L.execute(code); L.execute("run(1)"); return L
H, J = game(), game()
H.execute("sm:call('saveFileAutoRequest', WHO, WHERE) run(1.5)"); m = H.eval("SENT[1]"); ok(H.eval("#SENT") == 1 and m == "s|5|50_AutoSave:5.0:0.0:0.0|RetryPos:6.0:0.0:0.0|1", "my game saves: told once")
J.globals().M = m; J.execute("HEAR(M) run(3)"); ok(J.eval("SAVED") == 0, "the other game waits for the story steps"); J.execute("run(5)"); ok(J.eval("SAVED == 1 and LAST[1] == WHO and LAST[2] == WHERE and #SENT == 0"), "then saves too, at the same place, and does not tell it back")
J.execute("HEAR(M) run(12)"); ok(J.eval("SAVED") == 1, "the same save again: it has that one")
J.execute("CFG.busy.busy = true run(13) CFG.busy.busy = false HEAR(M) GUARD = 'a cutscene' run(30)"); ok(J.eval("SAVED") == 1, "after a load again, but not in a scene"); J.execute("GUARD = nil run(31)"); ok(J.eval("SAVED") == 2, "after the scene: now")
J.execute("CFG.busy.busy = true run(32) CFG.busy.busy = false HEAR(M) BEHIND = 1 run(40)"); ok(J.eval("SAVED") == 2, "my story is still behind: it waits for it"); J.execute("BEHIND = 0 run(41)"); ok(J.eval("SAVED") == 3, "caught up: saved")
J.execute("CFG.busy.busy = true run(42) CFG.busy.busy = false pstat.downed = true HEAR(M) run(110)"); ok(J.eval("SAVED == 3 and CFG.saveboth.todo == nil"), "never while I am down; given up after a minute")
J.execute("pstat.downed = false CAN = false HEAR(M) run(115)"); ok(J.eval("SAVED == 3 and CFG.saveboth.n.refused == 1"), "the game cannot save now: respected")
# --- (13.183) the same object saves again
H, J = game(), game(); J.globals().O = "s|5|50_AutoSave:5.0:0.0:0.0|RetryPos:6.0:0.0:0.0"
H.execute("sm:call('saveFileAutoRequest', WHO, WHERE) run(1.5) CAN = true sm:call('saveFileAutoRequest', WHO, WHERE) run(2)"); J.globals().M = H.eval("SENT[1]"); J.globals().M2 = H.eval("SENT[2]")
ok(str(H.eval("SENT[2]")).endswith("|2"), "the same object saves again: told as its second")
J.execute("HEAR(M) run(6) HEAR(M2) run(12)"); ok(J.eval("SAVED") == 2, "the other game makes both"); J.execute("HEAR(M) HEAR(O) run(18)"); ok(J.eval("SAVED") == 2, "an old trigger walked into late, or word from 13.182: it has that one")
# --- down waits for the scene
L = LuaRuntime(); L.execute("H, pstat, HOLD = {}, {}, true CFG = { jack = { mine = function() return HOLD end }, guard = { cutscene = function() return false end } }"); L.execute(cut("H.DOWN_WAIT_S = 20", "\nfunction H.go_down("))
ok(L.eval("H.down_waits(0) and H.down_waits(19)") is True and L.eval("H.down_waits(21)") is False, "held by Jack: not down yet, 20 s at the most")
L.execute("HOLD = false"); ok(L.eval("H.down_waits(30)") is False and L.eval("pstat.down_wait == nil"), "let go: down now")
# --- the rest, as it stands in the script
ok('s.to == "CheckEnemy") then return nil end' in src, "the hatch: the first half of the joiner's step counts")
ok("79, 80, 83, 91, 101, 104 }" in src and src.count("MSG = 104") == 1, "kind 104 travels to players 3 and 4, and is used once")
# --- cards
L = LuaRuntime(); L.execute("T_ = {} OUT = {} TITLE = true CFG = { body = { on_title = function() return TITLE end } } imgui = { get_display_size = function() return { x = 1920, y = 1080 } end } draw = { filled_rect = function(x, y, w, h, c) OUT[#OUT + 1] = y + h end, text = function(t) OUT[#OUT + 1] = t end }")
L.execute(cut("CFG.titlecards = { on = true", "-- At the start: a cutscene that was being played"))
L.execute("FILE = { time = os.time(), cards = { { name = 'Anna', rank = 'Survivor', host = true, body = 0x0A0A0C, label = 0xEFE7D0, stripe = 0xF0982E }, { name = 'Bo', rank = 'Guest', body = 1, label = 2, stripe = 3 } } } json = { load_file = function() return FILE end } CFG.titlecards.draw(5) EARLY = #OUT CFG.titlecards.draw(18)"); ok(L.eval("EARLY") == 0, "the plain cards wait for the painted ones (13.185)")
t = [x for x in L.globals().OUT.values()]; ok("Anna" in t and "Host" in t and "Bo" in t and max(x for x in t if not isinstance(x, str)) <= 1080 - 24, "two cards, inside the screen")
L.execute("OUT = {} TITLE = false CFG.titlecards.draw(9)"); ok(L.eval("#OUT") == 0, "not in the game"); L.execute("TITLE = true FILE.time = 1 CFG.titlecards.draw(20)"); ok(L.eval("#OUT") == 0, "nor from a launcher that is closed")
ok(L.eval("CFG.titlecards.colour(0xF0982E)") == 0xFF2E98F0, "red and blue the right way round")
print("all good" if not bad else "%d FAILED" % bad); raise SystemExit(bad > 0)
