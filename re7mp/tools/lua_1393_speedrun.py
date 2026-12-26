# (13.9993) The speedrun clock (CFG.srun) in a made-up world: a host and a joiner, each with its own copy of the block, messages passed between them. Run: py -3.12 tools/lua_1393_speedrun.py
import pathlib, lupa.lua54 as lua
T = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
a = T.index("CFG.srun = {"); BLOCK = T[a:T.index("end -- do (CFG.srun)", a)] + "end"
FILES, NOW, WALL = {}, [100.0], [1_800_000_000]
class Game:
    def __init__(s, role, disk):
        s.L = L = lua.LuaRuntime(unpack_returned_tuples=True); s.out = []; s.disk = disk; s.role = role
        g = L.globals(); g.py_now = lambda: NOW[0]; g.py_wall = lambda: WALL[0]; g.py_send = lambda p: s.out.append(p)
        L.execute("""
        os = { clock = py_now, time = py_wall, date = function() return "d" end }
        state, chats, draws, tps = { role = "", remote_name = "Other" }, {}, {}, 0
        CH, LOAD, SCENE, PEER, NUM = 3, false, false, true, {}
        function say() end function chat_add(_, t) chats[#chats + 1] = t end
        function net_send(k, p) assert(k == 90 and #p <= 180, p) py_send(p) end
        function net_on(_, f) HANDLER = f end
        function peer_present() return PEER end function player_object() return {} end
        DIFFICULTY, RE7 = { [1] = "Normal" }, { current_difficulty = function() return 1 end }
        imgui, draw = { load_font = function() end }, { filled_rect = function() end, text = function(t) draws[#draws + 1] = t end }
        CFG = { flow = { flows = {} }, bal = { players = function() return 2 end }, mp = { sign = function() return "" end }, story = { my_chapter = function() return CH end },
          busy = { busy = false }, opening = { title_now = function() return CH == 3 end }, guard = { why = function() return SCENE and "scene" or nil end }, vsync = {}, friend = { present = function() return false end },
          tp = { n_done = 0, go = function() if TPNO then return end tps = tps + 1 CFG.tp.n_done = tps end } }
        json = { load_file = function() return DISK end, dump_file = function(_, d) DISK = d end }
        function put(ch, t) CH = ch CFG.flow.flows = {} for k, v in pairs(t or {}) do CFG.flow.flows[k] = { name = k, num = v } end end
        """)
        L.execute("state.role = '%s'" % role)
        if disk is not None: g.DISK = L.eval(disk)
        L.execute(BLOCK); s.R = L.globals().CFG.srun
    def put(s, ch, **n): s.L.globals().put(ch, s.L.table_from(n))
    def load(s, v): s.L.globals().CFG.busy.busy = v
    def ev(s, c): return s.L.eval(c)
H, J = Game("host", None), Game("join", None); H.R.on = True
def run(sec, wall=True):
    for _ in range(round(sec / 0.05)):
        NOW[0] += 0.05
        for x, y in ((H, J), (J, H)):
            x.R.update(NOW[0])
            for p in x.out: y.L.globals().HANDLER(p)
            x.out.clear()
    WALL[0] += round(sec)
n = [0, 0]
def check(ok, what): n[0 if ok else 1] += 1; print("" if ok else "FAIL " + what, end="" if ok else "\n")
def near(x, y, d=0.6): return x is not None and abs(x - y) <= d
run(3); check(H.R.st == "off" and J.R.host_on is True and J.ev("CFG.srun.rows(0)[1][1]") == "SPEEDRUN", "waiting for a new game is shown to both")
H.put(4, c01_MainFlow=1000); J.put(4, c01_MainFlow=1000); run(5); check(H.R.st == "off", "a loaded save starts no run")
for g in (H, J): g.put(3)
run(1)
for g in (H, J): g.put(2)
run(5); H.put(4, c01_MainFlow=25); J.put(4, c01_MainFlow=25); run(3); check(H.R.st == "off", "in the car: not yet"); H.put(4, c01_MainFlow=50); run(4); check(H.R.st == "off", "one has control: not yet")
J.put(4, c01_MainFlow=50); run(.6); check(H.R.st == "run" and J.R.st == "run" and H.R.id == J.R.id, "both have control: the clock runs in both")
run(60); check(near(H.R.t, 60.3, 1) and near(H.R.t, J.R.t), "a minute: %s %s" % (H.R.t, J.R.t))
t = H.R.t; J.load(True); run(20); check(near(H.R.t, t, .8) and near(J.R.t, t, .8), "the joiner loads: the clock stands %s" % (H.R.t - t)); J.load(False)
t = H.R.t; H.put(13); run(4); check(near(H.R.splits[1], t, 1.2) and J.R.splits[1] == H.R.splits[1], "the first one there makes the split, in both"); x = H.R.splits[1]
J.put(13); run(4.5); check(H.R.splits[1] == x, "the second one changes nothing")
c = H.L.eval("{ on = true, both = true, ammo = 200 }"); B = H.L.table(choice=c); H.R.balancing(B)
check(B.choice.on is False and B.choice.both is False and B.choice.ammo == 200, "balancing is put aside"); H.R.balancing(B); check(B.choice.on is False, "twice is the same")
main = dict(c03_1_MainFlow=1200, c03_2_MainFlow=400); 
for g in (H, J): g.put(5, **main)
run(5); check(H.R.splits[2] is None, "the main house is not over at 400")
for g in (H, J): g.put(5, c03_2_MainFlow=800); 
run(5); check(H.R.splits[2] is not None and H.R.splits[3] is None, "it is at 800")
for g in (H, J): g.put(10)
run(5); check(H.R.k == 2 and J.R.k == 2, "a tape changes nothing")
# the host's game crashes and comes back from its file 100 s later
H.R.save(NOW[0]); disk = H.L.globals().DISK; t = H.R.t
H2 = Game("host", None); src = disk.run; r = H2.L.table(id=src.id, t=src.t, k=src.k, wall=src.wall, host=True, key=src.key, splits=H2.L.table_from([src.splits[1], src.splits[2]]))
H2.L.globals().DISK = H2.L.table(run=r, best=H2.L.table()); H2.R.on = True; H = H2; H.put(3); NOW[0] += 100; WALL[0] += 100
run(2); H.put(5, c03_2_MainFlow=800); run(4); check(H.R.st == 'off', 'it waits until the other one is back in the story'); J.put(5, c03_2_MainFlow=800); run(2)
check(H.R.st == "run" and near(H.R.t, t + 108, 4) and H.R.splits[2] is not None and H.R.void is None and J.R.id == H.R.id, "a crash: the run goes on, the time counted: %s" % (H.R.t - t))
run(20)  # (what comes within 15 s of a load from the title counts as a save from further on)
J.R.f4(NOW[0], "F4"); check(J.ev("tps") == 0 and J.R.void is None, "F4 asks first")
J.R.shut_out(NOW[0]); J.R.f4(NOW[0], "F4"); check(J.ev("tps") == 1 and J.R.void is None, "free behind a shut door")
for g in (H, J): g.put(5, c03_2_MainFlow=800, c03_3_MainFlow=1500, c03_4_MainFlow=1400, c03_5_MainFlow=1300)
run(5); check(H.R.splits[5] is not None and H.R.splits[3] == H.R.splits[5], "a part that was not seen gets the next one's time")
for g in (H, J): g.put(6, c04_1_MainFlow=1100, c04_2_MainFlow=600)
run(5)
J.put(17)
run(2); check(H.R.st == "done" and J.R.st == "done" and H.R.new_best and J.R.new_best and H.R.splits[8] == J.R.splits[8], "the ending movie: finished, best time in both")
t = H.R.t; run(5); check(H.R.t == t, "and the clock stands")
check(H.ev("DISK.best['2 players, Normal'].splits[8]") == H.R.splits[8] and H.ev("DISK.run") is None, "the file has the best run")
c = H.L.eval("{ on = false, srun = true }"); H.R.kept_choice = H.L.eval("{ on = true, name = 'mine' }"); B = H.L.table(choice=c); H.R.balancing(B); check(B.choice.name == "mine", "balancing comes back after the run")
# a second run, cheated
for g in (H, J): g.put(3)
run(1)
for g in (H, J): g.put(2)
run(1)
for g in (H, J): g.put(4, c01_MainFlow=50)
run(2); check(H.R.st == "run" and H.R.t < 3 and H.R.splits[1] is None, "a new game: a new run")
J.L.execute("TPNO = true"); J.R.f4(NOW[0], "F4"); J.R.f4(NOW[0] + 1, "F4"); run(1); check(J.R.void is None, "a teleport the game refused costs nothing"); J.L.execute("TPNO = false"); J.R.f4(NOW[0] + 1, "F4"); run(1); check(J.ev("tps") == 2 and J.R.void and H.R.void, "F4 twice: moved, not valid in both")
best = H.ev("DISK.best['2 players, Normal'].splits[8]")
for g in (H, J): g.put(17)
run(2); check(H.R.st == "done" and not H.R.new_best and H.ev("CFG.srun.best['2 players, Normal'].splits[8]") == best, "a run that is not valid is no best time")
for g in (H, J): g.put(3)
run(1)
for g in (H, J): g.put(2)
run(1)
for g in (H, J): g.put(4, c01_MainFlow=50)
run(20); J.put(3); run(1); J.put(5, c03_2_MainFlow=800); run(5); check(H.R.void and "save" in H.R.void, "a save from further on: not valid")
K = Game("host", None); K.R.on = True; K.L.execute("DISK = { run = { id = 5, t = 9, k = 2, wall = %d, host = true, splits = { 1, 2 } } }" % WALL[0]); H0, H = H, K; H.put(3); J.put(3); run(1)
for g in (H, J): g.put(2)
run(5); check(H.R.st == "off" and H.R.kept is None, "a new game does not pick up the run from before a crash"); H = H0
for g in (H, J): g.put(3)
run(1)
H.R.on = False; run(3); check(H.R.st == "off" and J.R.st == "off" and J.R.host_on is False, "switched off by the host")
for g in (H, J): g.ev("(function() CFG.srun.draw(0) return 1 end)()"); check(g.R.n.errors == 0, "script errors: %s" % g.R.last_error)
check(H.ev("CFG.srun.clock(3723.45, true)") == "1:02:03.4" and H.ev("CFG.srun.clock(59.99)") == "0:59", "how the time is written")
print("speedrun: %d ok, %d failed" % tuple(n)); raise SystemExit(1 if n[1] else 0)
