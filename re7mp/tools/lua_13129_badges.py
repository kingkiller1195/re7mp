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
CFG = { friend = { present = function() return BOT end }, srun = { me = {} }, runs = {}, endless = { on = true, round = function() return ROUND end } }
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
ex("CFG.srun.me = nil CFG.endless.round = function() error('x') end"); go(5); ok(ev("CFG.badges.n.errors") > 0, "an error is counted, nothing breaks")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
