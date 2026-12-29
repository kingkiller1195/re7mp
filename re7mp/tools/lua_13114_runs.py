# 13.114: the run's record and the label of a co-op save. The real code of the script under lupa: py -3.12 tools/lua_13114_runs.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''T, PEER, DIFF, SM, ROWS, state, BODY = 0, true, 1, { LoadSlotNo = 0, SaveSlotNo = 0 }, {}, { role = "host" }, {}
os.clock = function() return T end
peer_present = function() return PEER end player_object = function() return BODY end
RE7 = { current_difficulty = function() return DIFF end }
sdk = { get_managed_singleton = function() return { get_field = function(_, k) return SM[k] end } end }
SENT, SAID, FILE = {}, {}, nil net_on = function(_, f) HEAR = f end net_send = function(k, p) SENT[#SENT + 1] = p end chat_add = function(_, t) SAID[#SAID + 1] = t end
DIFFICULTY = { [0] = 'Easy', 'Normal', 'Madhouse' } json = { dump_file = function(_, t) FILE = t end }
CFG = { friend = { present = function() return false end }, srun = { me = { ctl = false }, st = "off" }, savedir = { state = "coop", read_labels = function() return ROWS end },
    bal = { GONE_S = 15, choice = { on = true, name = "Two players (recommended)" }, players = function() return 2 end } }''')
ex(cut("CFG.runs = { MSG = 96", "\n-- (13.9998, 26 Dec, docs/FILMING"))
ex('''M, U = CFG.srun.me, CFG.runs
function short() return (U.pack(U.cur):gsub('^v2;[^;]+(;%d+;%d+);%d+;%d;%d;%d+;', '%1;')) end
function go(s) for _ = 1, s * 4 do T = T + 0.25 U.update(T) end return U.cur and short() or "none" end
function new_game() M.opening, M.ctl, M.loaded_at, M.quiet = true, false, nil, T go(1) M.opening, M.ctl, M.k = nil, true, 0 end
function load(slot, title) if title then M.ctl = false end M.load, M.quiet = true, nil go(3) SM.LoadSlotNo = slot M.load, M.quiet = false, T if title then M.loaded_at = T end go(1) end''')
g = ev("function(s) return (go(s)) end")
g(5); ok(ev("U.cur == nil"), "nothing before a run begins")
ex("new_game()"); ok(g(60) in (";0;2;Two players/1=60", ";0;2;Two players/1=59"), "a new game: 60 s on Two players, Normal"); one = ev("U.pack(U.cur)"); first_id = ev("U.cur.id")
ex("m = U.mark(1)"); ok(ev("m.bal == 'Two players' and m.diff == 1 and m.n == 1 and m.run ~= nil"), "saved: the name without '(recommended)', the difficulty, the record")
ex("ROWS = { [3] = { slot = 3, run = m.run } }")
a = ev("U.pack(U.cur)"); ex("PEER = false"); g(30); ok(ev("U.pack(U.cur)") == a, "the other player gone for 30 s: nothing is added, nothing changed")
ex("m = U.mark(2)"); ok(ev("m.bal == 'Two players'"), "a save right then keeps the name the run was played on"); ex("PEER = true")
ex("M.load, M.quiet = true, nil"); a = ev("U.pack(U.cur)"); g(20); ok(ev("U.pack(U.cur)") == a, "a load of 20 s adds nothing"); ex("M.load, M.quiet = false, T"); g(1)
ok(ev("U.cur.id") == first_id, "a Retry (the same save number): the run goes on")
ex("DIFF = nil"); a = ev("U.pack(U.cur)"); g(20); ok(ev("U.pack(U.cur)") == a, "a difficulty that cannot be read is no change"); ex("DIFF = 1")
ex("CFG.bal.choice = { on = true, name = 'Nightmare' }"); ok("Nightmare/1=10" in g(10), "another preset is noted beside the first"); ok("Two players/1=" in ev("U.pack(U.cur)"), "... and the first is kept")
ex("CFG.bal.choice = { on = false, name = 'Nightmare' }"); ok("Off/1=5" in g(5), "switched off: noted as Off"); ex("CFG.bal.choice = { on = true, name = 'Nightmare' }")
ex("load(3, true)"); ok(ev("U.cur ~= nil and U.cur.id") == first_id and "Nightmare/1=1" not in ev("U.pack(U.cur)").split("Two")[0] and "Off" not in ev("U.pack(U.cur)"), "the older save loaded from the title: its own record is back, the later changes are not in it")
ex("load(9, true)"); ok(ev("U.cur == nil"), "a save without a record: not tracked"); g(10); ex("m = U.mark(3)"); ok(ev("m.bal == 'Nightmare' and m.run == nil"), "... its label still says what it is played on")
ex("load(3, false)"); ok(ev("U.cur ~= nil and U.cur.id") == first_id, "another save from the pause menu: found by its number")
ex("CFG.savedir.state = 'single'"); ex("load(9, true) load(3, true)"); ok(ev("U.cur == nil"), "single-player saves: never a record"); ex("CFG.savedir.state = 'coop'")
ex("state.role, PEER = 'join', false"); g(1); ex("PEER, CFG.bal.host_v = true, nil new_game()"); r = g(10); ok("Off" not in r, "JOINER, just connected, the host has not said anything: not known, not 'Off'")
ex("CFG.bal.host_v, CFG.bal.host_name = {}, 'Hard' function U_tick() CFG.bal.host_at = T end"); ex("for _ = 1, 40 do CFG.bal.host_at = T go(0.25) end"); ok("Hard/1=" in ev("U.pack(U.cur)"), "the host's preset is noted on the joiner's PC too")
ex("CFG.bal.host_v = nil"); ok("Off/1=" in g(20), "the host switched it off: Off")
ok(ev("U.pack(U.unpack('v2;12-3;4;2;3;1;2;0;Two players/1=60,Hard/2=5'))") == "v2;12-3;4;2;3;1;2;0;Two players/1=60,Hard/2=5" and ev("U.unpack('v1;12-3;4;2;Hard/2=5').rank") == 0 and ev("U.unpack('nonsense') == nil and U.unpack(nil) == nil"), "the record reads back as it was written; nonsense is no record")
ex("for i = 1, 40 do U.add(U.cur, 'P' .. i, 1, 1) end"); ok(ev("#U.cur.sets") <= 12 and len(ev("U.pack(U.cur)")) < 600, "it cannot grow without end")
ok(ev("U.n.errors == 0"), f"no errors on the way: {ev('tostring(U.last_error)')}")
ex("RE7 = nil sdk = nil"); ex("m = U.mark(9)"); ok(ev("m.n == 9"), "with the game out of reach a save is still told to the launcher")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
