# 13.129: the facts the script writes for the launcher's badges. The real code of the script under lupa: py -3.12 tools/lua_13129_badges.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); ev, ex = L.eval, L.execute
ex('''T, PEER, BOT, FILE, ROUND = 0, true, false, nil, nil
os.clock = function() return T end peer_present = function() return PEER end
json = { dump_file = function(_, t) FILE = t WRITES = (WRITES or 0) + 1 end, load_file = function() return OLD end }
CFG = { friend = { present = function() return BOT end }, srun = { me = {} }, runs = {}, endless = { on = true, round = function() return ROUND end },
    party = { playing = function() return PARTY end }, story = { my_chapter = function() return MINE end, their_chapter = function() return THEIRS end }, mp = { lobby4 = function() return false end }, team = { list = {} },
    stuck = { i_am_down = function() return DOWN end }, retry = {}, bal = { players = function() return PLAYERS or 2 end }, biorand = { active = function() return SEED end }, duel = { LIVES = 10 } }
pstat = { revive_stats = { done = 0 } } HOOKS = {}
sdk = { find_type_definition = function(t) return { get_method = function(_, m) return t .. "." .. m end } end, hook = function(k, pre) HOOKS[k] = function(a) return pre(a or { nil, thing(true) }) end end, to_managed_object = function(o) return o end }
function thing(own) return { get_type_definition = function() return { is_a = function() return own end } end } end
function tape(name, clear) return { nil, { get_type_definition = function() return { is_a = function() return true end, get_name = function() return name end } end, call = function() return clear end } } end
function go(n) for _ = 1, n or 1 do T = T + 0.5 CFG.badges.update(T) end end
function run(id, k, with, settled) CFG.runs.cur = { id = id, k = k, with = with, rank = 3, diff = 2, settled = settled ~= false } end''')
block = cut("CFG.badges = { FILE", "\n-- (13.9998, 26 Dec, docs/FILMING")
ex(block); go = ev("go")
go(10); ok(ev("FILE") is None, "nothing happened: nothing is written")
ex("ROUND = 1"); go(5); ok(ev("FILE.live.round") == 1 and ev("WRITES") == 1, "round 1 is told as it is now")
for r in range(2, 8): ex(f"ROUND = {r}"); go(3)
ok(ev("FILE.round") == 7 and ev("WRITES") == 7 and ev("FILE.live.round") == 7, "each new highest round once"); ex("ROUND = 3"); go(5); ok(ev("FILE.round") == 7 and ev("FILE.live.round") == 3 and ev("WRITES") == 8, "a new run from the start does not lower it")
ex("CFG.endless.on = false ROUND = 40"); go(3); ok(ev("CFG.badges.round") == 7 and ev("FILE.live.round") == 0, "ordinary Nightmare counts for nothing")
ex("run('a', 7, 7) CFG.srun.me.k = 7"); go(5); ok(ev("#CFG.badges.runs") == 0, "the last part before the end: not finished")
ex("CFG.srun.me.k = 8"); go(20); ok(ev("#FILE.runs") == 1 and ev("FILE.runs[1].with") == 8 and ev("FILE.runs[1].together") and ev("FILE.runs[1].rank") == 3, "the end, with a second player: once, all eight parts"); ok(ev("FILE.live.id") == "a" and ev("FILE.live.k") == 8, "... and told as the part it is now")
ex("run('b', 5, 5) BOT = true"); go(5); ok(ev("FILE.runs[2].with") == 5 and not ev("FILE.runs[2].together"), "with Ethan's friend: not together")
ex("BOT = false PEER = false run('c', 7, 7)"); go(5); ok(not ev("FILE.runs[3].together"), "the other player gone at the end")
ex("PEER = true run('d', 7, 7, false)"); go(5); ok(ev("#FILE.runs") == 3, "a run that was not judged yet"); ex("CFG.runs.cur = nil"); go(5); ok(ev("#FILE.runs") == 3, "a save that is not tracked")
ex("OLD = FILE OLD.live = { round = 9, id = 'old', k = 4 }"); ex(block); go(2); ok(ev("FILE.live.round") == 0 and ev("FILE.live.id") == "", "after a restart: what went on last time is wiped"); ex("ROUND = 2 CFG.endless.on = true"); go(5); ok(ev("CFG.badges.round") == 7 and ev("#CFG.badges.runs") == 3, "after a restart: what was written stays")
ex("run('a', 7, 7)"); go(5); ok(ev("#CFG.badges.runs") == 3, "... and the same run is not told twice")
# (13.149) DLC ends, helping, falls, 21
ex("CFG.runs.cur = nil CFG.srun.me = {} MINE, THEIRS = 29, 29"); go(3); ok(ev("FILE.live.ep") == "bed" and ev("FILE.live.both"), "both in Bedroom: told")
ex("HOOKS['app.Cp7ResultControlBase.startControl'](tape('Cp7BedRoomResultControl', false))"); go(2); ok(ev("#FILE.eps") == 0, "a game over there: nothing")
ex("HOOKS['app.Cp7ResultControlBase.startControl'](tape('Cp7NightmareResultControl', true))"); go(2); ok(ev("#FILE.eps") == 0, "another tape: nothing")
ex("HOOKS['app.Cp7ResultControlBase.startControl'](tape('Cp7BedRoomResultControl', true)) MINE = 28"); go(2); ok(ev("#FILE.eps") == 1 and ev("FILE.eps[1].key") == "bed" and ev("FILE.eps[1].both") and ev("FILE.live.ep") == "", "its real end, told once, together")
ex("MINE, THEIRS = 37, 35"); go(3); ok(ev("FILE.live.ep") == "eoz" and not ev("FILE.live.both"), "in different DLCs")
ex("HOOKS['app.CH9EndingControl.changeStepMovie']() HOOKS['app.CH9EndingControl.changeStepCredit']()"); go(3); ok(ev("#FILE.eps") == 2 and ev("FILE.eps[2].n") == 2 and not ev("FILE.eps[2].both"), "End of Zoe alone: one line for its three steps, not together")
ex("PARTY, MINE, THEIRS = true, 28, 28"); go(3); ex("HOOKS['app.BirthdayGameMaster.notifyGameClear']()"); go(2); ok(ev("FILE.eps[3].key") == "bir" and ev("FILE.eps[3].both"), "the birthday")
ex("T = T + 200 MINE, PARTY = 4, false"); go(2); ex("HOOKS['app.CH9EndingControl.changeStepMovie']()"); go(2); ok(ev("#FILE.eps") == 3 and ev("CFG.badges.n.not_in_it") == 1, "an 'end' of a DLC nobody was in: nothing (13.151, seen at every level jump)")
ex("MINE = 37"); go(3); ex("HOOKS['app.CH9EndingControl.changeStepMovie']({ nil, thing(false) })"); go(2); ok(ev("#FILE.eps") == 3 and ev("CFG.badges.n.strangers") == 1, "somebody else's call on the same function: nothing")
ex("CFG.runs.cur = nil CFG.badges.n.errors = 0"); go(5); ok(ev("CFG.badges.n.errors") == 0, "no run going on: no errors"); ex("MINE = 28")
ex("PARTY = false MINE = nil pstat.revive_stats.done = 2"); go(2); ok(ev("FILE.helped") == 2, "helped somebody up twice"); ex("BOT = true pstat.revive_stats.done = 3"); go(2); ok(ev("CFG.badges.helped") == 2, "Ethan's friend does not count"); ex("BOT = false")
ex("run('n', 0, 0)"); go(3); ok(ev("FILE.falls.n") == 0, "a new run: nobody was down yet")
ex("DOWN = true"); go(4); ex("DOWN = false"); go(1); ex("pstat.remote = { downed = true }"); go(4); ok(ev("FILE.falls.n") == 2, "mine and theirs, each once")
ex("run('m', 3, 3)"); go(3); ok(ev("FILE.falls.m") is None, "a run that was begun without this: not known")
ex("PLAYERS, SEED = 4, true run('n', 7, 7) CFG.runs.cur.players = 4 CFG.srun.me.k = 8"); go(3); ok(ev("FILE.runs[#FILE.runs].falls") == 2 and ev("FILE.runs[#FILE.runs].players") == 4 and ev("FILE.runs[#FILE.runs].seed"), "the end says players, seed and falls")
ex("function t21(id, r, lost, hand, target, phase, life) CFG.badges.table21({ id = id, round = r, lost = lost, hand = hand, target = target, phase = phase, life = life }) end")
ex("t21(5, 1, 'they', 'kj', 21, 'r', 10) t21(5, 1, 'they', 'kj', 21, 'r', 10)"); ok(ev("FILE.duel.exact") == 1 and ev("FILE.duel.won") == 0, "21: a round won with exactly 21, once however often it is drawn")
ex("t21(5, 2, 'me', 'kj', 21, 'r', 9) t21(5, 3, 'they', 'kc', 17, 'o', 9)"); ok(ev("FILE.duel.exact") == 1 and ev("FILE.duel.won") == 1 and ev("FILE.duel.clean") == 0, "a game won, a life was lost"); ex("t21(6, 4, 'they', 'kc', 21, 'o', 10)"); ok(ev("FILE.duel.won") == 2 and ev("FILE.duel.clean") == 1, "and one without")
ex("pstat.remote.downed = false OLD = FILE"); ex(block); go(2); ok(ev("CFG.badges.helped") == 2 and ev("CFG.badges.duel.won") == 2 and ev("#CFG.badges.eps") == 3 and ev("CFG.badges.falls.n") == 2, "all of it is still there after a restart")
ex("CFG.srun.me = nil CFG.endless.round = function() error('x') end"); go(5); ok(ev("CFG.badges.n.errors") > 0, "an error is counted, nothing breaks")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
