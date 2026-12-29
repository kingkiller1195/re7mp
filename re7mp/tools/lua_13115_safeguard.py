# 13.115: what a run counts as, the 30 seconds, the warning, and above all: no false alarms. The real code of the script under lupa: py -3.12 tools/lua_13115_safeguard.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''T, PEER, DIFF, SM, ROWS, state, BODY = 0, true, 1, { LoadSlotNo = 0, SaveSlotNo = 0 }, {}, { role = "host" }, {}
SENT, SAID, FILE, CUT, PLAYERS = {}, {}, nil, false, 2
os.clock = function() return T end net_on = function(_, f) HEAR = f end net_send = function(_, p) SENT[#SENT + 1] = p end chat_add = function(_, t) SAID[#SAID + 1] = t end
peer_present = function() return PEER end player_object = function() return BODY end DIFFICULTY = { [0] = "Easy", "Normal", "Madhouse" }
RE7 = { current_difficulty = function() return DIFF end } json = { dump_file = function(_, t) FILE = t end }
sdk = { get_managed_singleton = function() return { get_field = function(_, k) return SM[k] end } end }
CFG = { friend = { present = function() return false end }, srun = { me = { ctl = false }, st = "off" }, savedir = { state = "coop", read_labels = function() return ROWS end }, menu = { open = false }, guard = { cutscene = function() return CUT end },
    bal = { GONE_S = 15, choice = nil, players = function() return PLAYERS end } }''')
ex(cut("CFG.runs = { MSG = 96", "\n-- (13.9998, 26 Dec, docs/FILMING"))
ex('''M, U = CFG.srun.me, CFG.runs
function set(rank, on) CFG.bal.choice = { on = on ~= false, name = U.RANK[rank], rank = rank, team = true } end
function go(s) for _ = 1, s * 4 do T = T + 0.25 U.update(T) end end
function new_game() M.opening, M.ctl, M.loaded_at, M.quiet, SAID = true, false, nil, T, {} go(1) M.opening, M.ctl, M.k = nil, true, 0 end
function load(slot) M.ctl, M.load, M.quiet = false, true, nil go(3) SM.LoadSlotNo = slot M.load, M.quiet, M.loaded_at = false, T, T go(0.25) end
function now() return U.cur and (U.cur.settled and "" or "?") .. U.cur.rank .. "/" .. U.cur.diff or "none" end
function warned() return U.warn ~= nil end''')
go = ev("go"); now = ev("now"); warned = ev("warned")
def start(rank=3, diff=2, on=True): ex(f"set({rank}, {str(on).lower()}) DIFF = {diff} state.role = 'host' PEER = true PLAYERS = 2 new_game()"); go(40)
start(); ok(now() == "3/2" and not warned() and ev("#SAID") == 0, "Nightmare, Madhouse from the start: counts as that, no warning, nothing said")
start(1, 1); ok(now() == "1/1" and not warned() and ev("#SAID") == 0 and ev("U.cur.downs") == 0, "Two players, Normal: found out in the first 30 s without a word")
start(); ex("set(1)"); go(10); ok(warned() and now() == "3/2", "lowered: a warning at once, nothing counted"); ok(19 <= ev("U.warn.left") <= 21, "... with the seconds left")
ex("set(3)"); go(1); ok(not warned() and now() == "3/2" and ev("#SAID") == 0, "set back after 10 s: nothing happened")
ex("set(1)"); go(31); ok(now() == "1/2" and ev("#SAID") == 1 and ev("U.cur.downs") == 1, "30 s of play: it counts as Two players, said once"); go(60); ok(not warned() and ev("#SAID") == 1, "... and then it is quiet")
ex("set(3)"); go(120); ok(now() == "1/2" and not warned(), "back up afterwards: it stays what it was, no complaint")
start(1, 1); ex("set(3) DIFF = 2"); go(100); ok(now() == "1/1" and not warned(), "made harder: never a warning, and it does not go up")
print("     no false alarms:")
start(); ex("set(0, false) M.load, M.quiet = true, nil"); go(90); ex("set(3) M.load, M.quiet = false, T"); go(5); ok(now() == "3/2", "changed and changed back during a load of 90 s")
start(); ex("set(0, false) CFG.menu.open = true"); go(300); ok(now() == "3/2", "a lower setting while a menu is open for five minutes: the clock stands"); ex("CFG.menu.open = false set(3)"); go(2); ok(now() == "3/2", "... set back there")
start(); ex("set(0, false) CUT = true"); go(200); ok(now() == "3/2", "a cutscene is no play"); ex("CUT = false set(3)")
start(); ex("PEER = false set(1)"); go(200); ok(now() == "3/2" and not warned(), "the other player gone: nothing counts, no warning"); ex("PEER = true set(3)"); go(20); ok(now() == "3/2", "... and back")
start(); ex("DIFF = nil"); go(200); ok(now() == "3/2" and not warned(), "a difficulty that cannot be read"); ex("DIFF = 7"); go(100); ok(now() == "3/2", "... or makes no sense"); ex("DIFF = 2")
start(); ex("DIFF = 1"); go(2); ex("DIFF = 2"); go(60); ok(now() == "3/2" and ev("#SAID") == 0, "a wrong reading for 2 s after a Retry")
start(); ex("CFG.bal.choice.rank = nil"); go(200); ok(now() == "3/2" and not warned(), "an older launcher that does not say how hard: not known, not lower")
start(); ex("CFG.bal.choice = nil"); go(200); ok(now() == "3/2", "the balancing file not there")
start(); ex("ROWS = { [4] = { run = U.pack(U.cur) } } set(1)"); go(40); ok(now() == "1/2", "(lowered for good)"); ex("set(3) load(4)"); go(40); ok(now() == "3/2" and not warned(), "the older save loaded: it counts as Nightmare again")
ex("set(1) load(4)"); go(5); ok(warned() and now() == "3/2", "the same save loaded with an easier preset on: a warning, and time to set it back"); ex("set(3)"); go(40); ok(now() == "3/2", "... done in time")
ex("set(1) DIFF = 1 new_game()"); go(10); ex("ROWS = { [5] = { run = U.pack(U.cur) } } load(5)"); go(5); ok(not warned() and now()[0] == "?", "saved in the first 30 s of a run and loaded: not judged yet, no warning"); go(40); ok(now() == "1/1" and ev("#SAID") == 0, "... and then judged quietly")
print("     and nobody slips through:")
start(); ex("for _ = 1, 8 do set(0, false) go(25) set(3) go(3) end"); ok(now() == "0/2", "to and fro, 25 s easy and 3 s hard, eight times: it counts")
start(); ex("set(0, false)"); go(31); ok(now() == "0/2", "balancing switched off")
start(); ex("PLAYERS = 4 CFG.bal.choice.team = false"); go(31); ok(now() == "0/2", "four players without \"harder with three and four\""); start(); ex("CFG.bal.choice.team = false"); go(60); ok(now() == "3/2", "... with two players that box means nothing")
start(); ex("DIFF = 0"); go(31); ok(now() == "3/0", "the game's own difficulty lowered to Easy")
start(); ex("CFG.srun.st = 'run' CFG.bal.choice.srun = true"); go(31); ok(now() == "0/2", "speedrun mode plays without balancing"); ex("CFG.srun.st = 'off'")
start(); ex("PEER = false M.k = 2"); go(5); ex("PEER = true M.k = 3"); go(5); ok(ev("U.cur.k") == 3 and ev("U.cur.with") == 1, "two parts passed alone, one together: the record knows")
print("     the joiner:")
ex("SENT = {} set(3)"); go(12); ok(ev("SENT[1]") == "r|3", "the host says how hard its balancing is")
start(); ex("state.role, U.host_rank, CFG.bal.choice = 'join', nil, { on = false, rank = 0 }"); go(100); ok(now() == "3/2" and not warned(), "not heard from the host yet: not known (the joiner's own switch does not matter)")
ex("function hear(r, s) for _ = 1, s do HEAR('r|' .. r) go(1) end end hear(3, 40)"); ok(now() == "3/2", "the host plays Nightmare"); ex("hear(1, 10)"); ok(warned(), "the host lowers it: the joiner is warned too"); ex("hear(1, 25)"); ok(now() == "1/2", "... and it counts for the joiner")
ex("HEAR('r|x') HEAR(nil) HEAR('r|99')"); ok(True, "nonsense from the net is ignored")
ex("state.role = 'host' FILE, U.told, U.told_at = nil, nil, nil"); start(); ok(ev("FILE and FILE.active == true and FILE.rank == 3"), "the launcher is told about the run"); ok(ev("U.n.errors == 0"), f"no errors: {ev('tostring(U.last_error)')}")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
