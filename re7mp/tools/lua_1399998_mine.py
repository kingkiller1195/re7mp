# 13.99998: a Molded the host's game cannot run is run by the joiner's, and handed back. py -3.12 tools/lua_1399998_mine.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
def joiner():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''state = { role = "join", local_pos = { x = 0, y = 0, z = 3 }, remote = { pos = { x = 0, y = 0, z = 50 } } } sent = {} function net_send(k, t) sent[#sent + 1] = t end HP, DEAD, UP = 700, false, true
function read_health() return HP end function enemy_is_dead() return DEAD end enemy = { remote = {}, base = function(n) return n end } PUT = {}
CFG = { story = { my_chapter = function() return CH or 5 end }, spawns = { MSG = 48 }, pnote = { other_paused = function() return false end }, molded = { copies = {}, kept = {}, dead_ids = {}, n = {}, scan_at = 0, SCAN_EVERY = 1, note = function(t) NOTE = t end, is_bug = function() return false end,
 brain = function(c, on) c.on = on end, warp = function(c, e) PUT = e end, visible = function() end, repool = function() end, is_there = function() return true end, holds_me = function() return false end } }
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } M = CFG.molded N = "Em4000_7adbf49c7151" POS = { x = 0, y = 0, z = 0 }
c = { id = "7adbf49c7151", xf = { call = function() return POS end }, go = { call = function(_, m) return UP end } } M.copies[N] = c''')
    L.execute(cut("CFG.molded.mine, CFG.molded.MINE_M", "\nfunction CFG.molded.holds_me(name) -- (13.99991)")); return L
E_ = lambda y=0, z=0, more="": "{ alive = true, rx = 0, ry = %s, rz = %s, qx = 0, qy = 0, qz = 0, qw = 1 %s }" % (y, z, more)
L = joiner(); L.execute("c.lost_at = 10 a = M.give_me(N, c, nil, 10.5) b = M.give_me(N, c, nil, 11.1)")
ok(L.eval("a") is False and L.eval("b") is True and L.eval("c.on") is True and L.eval("M.copies[N]") is None, "gone for a second, the host 50 m away: my own game runs it")
L.execute("M.mine_tick(11.2) M.mine_tick(11.5) M.mine_tick(12.3)"); ok(L.eval("#sent") == 2 and L.eval("sent[1]") == "m|7adbf49c7151|0.00|0.00|0.00|700", "told once a second: place and health")
L.execute(f"state.remote.pos.z = 8 enemy.remote[N] = {E_(0, 20)} M.mine_tick(13) M.mine_tick(14)"); ok(L.eval("M.mine[N] ~= nil"), "the host is back, but its Molded stands elsewhere: not yet")
L.execute(f"enemy.remote[N] = {E_(0, 1)} M.mine_tick(15) M.mine_tick(15.6)"); ok(L.eval("M.mine[N]") is None and L.eval("M.scan_at") > 14, "it stands beside mine: a copy again")
L = joiner(); L.execute("c.lost_at = 10 M.give_me(N, c, nil, 12) CFG.deadhide = { mark = function() MARK = true end } DEAD = true M.mine_tick(13)"); ok(L.eval("MARK") and L.eval("sent[#sent]") == "d|7adbf49c7151" and L.eval("M.dead_ids[c.id]") is True, "killed here: the host is told, and it does not come out again")
L = joiner(); L.execute("c.lost_at = 10 M.give_me(N, c, nil, 12) UP = false M.mine_tick(13)"); ok(L.eval("sent[#sent]") == "e|7adbf49c7151", "my own game puts it away: told")
L = joiner(); L.execute(f"a = M.give_me(N, c, {E_(-2.9)}, 10) b = M.give_me(N, c, {E_(-3.4)}, 10.6) d = M.give_me(N, c, {E_(-5.6)}, 10.8)")
ok(L.eval("a") is False and L.eval("b") is False and L.eval("d") is True and abs(L.eval("PUT.ry") + 2.8) < 0.001, "it drops through the floor on the host: mine is put back up, at the height of before the fall, and runs")
L.execute("c.s = { get_field = function() return 2 end } M.unpool = function() end UP = false M.mine_tick(12) a = M.mine[N] and M.mine[N].again for i = 1, 5 do M.mine_tick(12 + i / 2) end"); ok(L.eval("a") == 1 and L.eval("M.mine[N]") is None, "it falls here too: put back up to 3 times, then left")
L = joiner(); L.execute("R = false for i = 0, 40 do R = R or M.give_me(N, c, { alive = true, rx = 0, ry = -i * 0.12, rz = 0, qw = 1 }, 10 + i * 0.1) end"); ok(L.eval("R") is False, "down a stair (1.2 m a second): not a fall")
for what, do in (("the host is close by", "state.remote.pos.z = 6"), ("I am far away myself", "state.local_pos.z = 40"), ("a pause", "CFG.pnote.frozen = true"), ("it is dead", "c.dead_here = true"), ("in Nightmare", "CH = 31"), ("I am dead and only watch", "CFG.dw = { dead = true }")):
    L = joiner(); L.execute(do + " c.lost_at = 10 a = M.give_me(N, c, nil, 12)"); ok(L.eval("a") is False, "not when " + what)
# the host
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''state = { role = "host", local_pos = { x = 0, y = 0, z = 50 } } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } sdk = { typeof = function() end, get_managed_singleton = function() return { call = function() KILLED = true P.IsAlive = false end } end }
S = { on = true, want = {}, n = {}, note = function(t) NOTE = t end } enemy = { roots = {} } HEALTH = nil WARP = nil P = { IsAlive = true }
BODY = { get_address = function() return 1 end, call = function(_, m) if m == "get_UpdateSelf" then return true end return { call = function(_, k, v) if k:find("^warp") then WARP = v end end } end }
function jobs() local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end
CFG = { marg = { jobs = {} }, mold = { points = { { id = "7adb", s = { get_field = function(_, f) return P[f] end } } } }, molded = { BACK_M = 14, is_there = function() return true end, unpool = function() OUT = true end, find_comp = function() return { call = function(_, m, h) if m:find("^setHealth") then HEALTH = h end return 3000 end } end }, kill = { host_kill = function() HK = true P.IsAlive = false end } }''')
L.execute(cut("S.mine, S.MINE_TTL", "\nfunction S.receive(payload)"))
L.execute("a = S.mine_receive('g|7adb', 1) S.mine_receive('m|7adb|1.00|-2.90|2.00|340', 1) S.mine_tick(1.5)"); ok(L.eval("a") is False and L.eval("next(S.want)") is None, "host far away: only kept in mind")
L.execute("state.local_pos.z = 8 S.mine_tick(2)"); ok(L.eval("S.want['7adb'] ~= nil"), "back beside it: mine is brought out")
L.execute("P.EnemyInstance = BODY S.mine_tick(2.5) jobs()"); ok(L.eval("OUT") and abs(L.eval("WARP.y") + 2.85) < 0.001 and L.eval("HEALTH") == 340, "and stands where theirs was, with its health")
L.execute("P.IsSpawned, P.IsAlive = true, false sent = {} net_send = function(_, m) sent[#sent + 1] = m end S.MSG = 48 S.mine_tick(2.8) S.mine_tick(3) P.IsAlive = true"); ok(L.eval("#sent") == 1 and L.eval("sent[1]") == "x|7adb", "it is dead in my game: the joiner is told, once a second")
L.execute("S.mine_receive('d|7adb', 3) enemy.roots = { { spawn = '7adb' } } S.mine_tick(3) S.mine_tick(4.1)"); ok(L.eval("HK") is True and L.eval("S.mine['7adb']") is None, "killed by the joiner: mine dies")
L.execute("P.IsAlive, P.EnemyInstance = true, nil S.mine_receive('d|7adb', 5) S.mine_tick(5) for _, f in ipairs(CFG.marg.jobs) do f() end S.mine_tick(6.1)"); ok(L.eval("KILLED") is True and L.eval("S.mine['7adb']") is None, "also when it has no body here")
L.execute("S.mine_receive('m|7adb|1|1|1|5', 7) S.mine_tick(13)"); ok(L.eval("S.mine['7adb']") is None, "no word for 5 s, and it did not fall: forgotten")
L.execute("P.IsAlive, P.EnemyInstance, P.suspendType, S.want, state.local_pos.z = true, nil, 2, {}, 60 S.mine_receive('m|7adb|1|1|1|5', 20) S.mine_receive('e|7adb', 21) S.mine_tick(30) a = next(S.want) state.local_pos.z = 3 S.mine_tick(90)"); ok(L.eval("a") is None and L.eval("S.want['7adb'] ~= nil"), "fallen, and nobody runs it: brought out when I come there")
L.execute("WARP, P.EnemyInstance = nil, BODY S.mine_tick(90.5) jobs() S.mine_tick(91)"); ok(L.eval("WARP ~= nil") and L.eval("S.mine['7adb']") is None, "with the place and health it had")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
