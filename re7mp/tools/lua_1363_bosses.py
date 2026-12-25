# Numbers of its own for each boss (13.63): py -3.12 tools/lua_1363_bosses.py (needs lupa). The balancing code is cut out of the real script, the game is a small stand-in.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
code = src[src.index("\nCFG.bal = {"):src.index("\n-- Called for every setGamemode(value) the game makes.")]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(role):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.globals().ROLE = role
    L.execute('''NOW, SENT, FOES = 0, {}, {} os.clock = function() return NOW end state = { role = ROLE } pstat = {}
    P = { AttackRate = 0.7, DamageRate = 1.5, StunRate = 1.0, AnimationSpeedRateForMove = 1.0, AnimationSpeedRateForAttack = 1.0, AnimationSpeedRateForDamage = 1.0 }
    PAR = { get_address = function() return 1 end, get_field = function(_, f) return P[f] end, set_field = function(_, f, v) assert(math.type(v) == "float", f) P[f] = v end }
    sdk = { get_managed_singleton = function(n) if n == "app.BattleRankManager" then return { call = function() return PAR end } end end, find_type_definition = function() end }
    json = { load_file = function() return FILE end } FILES = { BALANCE_FILE = "x" } function net_send(k, t) if k ~= 84 then SENT[#SENT + 1] = t end end function net_on(k, f) if k ~= 84 then HEAR = f end end
    function peer_present() return true end function chat_add() end function say() end
    CFG = { eanim = { recs = {} }, ids = { family = function(n) return n end }, pool = { BOSS = { em2000 = true, em3000 = true, em8000 = true } }, tgt = { positions = function() return { x = 0, z = 0 } end, dist2d = function(_, x) return x end,
        roots = function() local t = {} for n, x in pairs(FOES) do t[#t + 1] = { name = n, go = { call = function() return true end }, xf = { call = function() return { x = x, z = 0 } end } } end return t end } }''')
    L.execute(code + "\nfunction CFG.bal.pick_install() end function run(s) for _ = 1, s * 2 do NOW = NOW + 0.5 CFG.bal.update(NOW) end end"); return L
FILE = '{ on = true, seq = 1, name = "Two", team = false, hits = 75, takes = 125, stun = 75, speed = 100, more = 0, pause = 100, b_hits = 80, b_takes = 115, b_stun = 90, b_speed = 100, ammo = 100, tough_chainsaw = 160, hard_chainsaw = 120, tough_mia = 50 }'
H, J = game("host"), game("joiner"); H.execute("FILE = " + FILE)
v = lambda L: tuple(round(L.eval("P." + f), 3) for f in ("AttackRate", "DamageRate", "StunRate"))
def go(foes, secs=12):
    H.execute("SENT = {} FOES = " + foes + f" run({secs})")
    for i in range(1, H.eval("#SENT") + 1): J.eval("HEAR")(H.eval(f"SENT[{i}]"))
    J.execute("run(1)")
go("{ em4000 = 3 }"); molded = v(H); ok(molded == (.525, 1.875, .75) and v(J) == molded, f"Molded: the enemies' numbers, both games {molded}")
go("{ em3000 = 3 }"); ok(v(H) == (.56, 1.725, .9) and v(J) == v(H), f"Jack in the house: the numbers for boss fights {v(H)}")
go("{ em8000 = 3 }"); ok(v(H) == (.35, 2.07, .71) and v(J) == v(H), f"Jack with the chainsaw: tougher, hits harder, both games {v(H)}")
go("{ em8000 = 20, em3000 = 3 }"); ok(v(H)[0] == .56, "two at once: the nearer one's")
go("{ em2000 = 3 }"); ok(v(H)[0] == 1.05, "a boss made easier, held at the highest limit")
H.execute("SENT = {}"); go("{ em4000 = 3 }", 14); ok(v(H) == molded and v(J) == molded, "the boss is gone: the enemies' numbers again")
H.execute("FILE = " + FILE.replace("seq = 1", "seq = 2").replace("tough_chainsaw = 160", "tough_chainsaw = 250")); go("{ em8000 = 3 }"); ok(v(H)[0] == .224 and v(J) == v(H), f"2.5 times as tough: below the ordinary floor, the same in both {v(H)}")
H.execute("FILE = " + FILE.replace("on = true", "on = false").replace("seq = 1", "seq = 3")); go("{ em8000 = 3 }"); ok(v(H) == (.7, 1.5, 1.0) and v(J) == v(H), "switched off: the game's own numbers, exactly")
old = FILE[:FILE.index(", tough_")] + " }"; H.execute("FILE = " + old.replace("seq = 1", "seq = 4")); go("{ em8000 = 3 }"); ok(v(H)[0] == .56, "an older launcher's file: as before")
ok(H.eval("CFG.bal.n.errors") == 0 and J.eval("CFG.bal.n.errors") == 0, "no errors " + str(H.eval("CFG.bal.last_error")))
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
