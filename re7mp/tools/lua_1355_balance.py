# (13.55, 13.60) balancing: the host's numbers count in every game, are put on once, and go back exactly. The real script text: py -3.12 tools/lua_1355_balance.py   (replaces lua_1323.py)
import pathlib, struct, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nCFG.bal = {"); body = src[i:src.index("\n-- Called for every setGamemode", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
f32 = lambda x: struct.unpack("f", struct.pack("f", x))[0]
def game(role):
    L = LuaRuntime(); L.globals().f32 = f32
    L.execute(f'''SENT, ASKED, HERE, FAM, NOW, HOOK, DROPS = {{}}, 0, true, nil, 0, nil, {{}} state = {{ role = "{role}" }}''')
    L.execute('''
AT = 0
function obj(f, ints) AT = AT + 16 local at = AT for k, v in pairs(f) do if type(v) == "number" and not ints then f[k] = f32(v) end end
 return { f = f, get_address = function() return at end, get_field = function(_, k) return f[k] end, set_field = function(_, k, v) -- strict: an integer handed to a Single arrives as about 0 in the game, and an Int32 takes no decimals
  if type(f[k]) ~= "number" or math.type(v) ~= math.type(f[k]) then error("wrong kind of number for " .. k .. ": " .. tostring(v)) end f[k] = math.type(v) == "float" and f32(v) or v end } end
function set(a, d, s, sp) return obj({ AttackRate = a, DamageRate = d, StunRate = s or 1.0, AnimationSpeedRateForMove = sp or 1.0, AnimationSpeedRateForAttack = sp or 1.0, AnimationSpeedRateForDamage = sp or 1.0 }) end
P, Q = set(1.0, 0.8), set(0.5, 2.0, 1.0, 1.2) CUR = P
function list(t) return { call = function(_, m, k) if m == "get_Count" then return #t end return t[k + 1] end } end
U = {} for g = 0, 4 do U[g + 1] = obj({ Group = g, Count = 1, Interval = 1.0 }, true) end
PERMIT = { get_field = function(_, k) if k == "Units" then return list(U) end end }
BB = { get_field = function(_, k) if k == "attackPermitHolder" then return { call = function() return PERMIT end } end end }
sdk = { get_managed_singleton = function(n) ASKED = ASKED + 1 if n == "app.AI.AIWorldBlackBoard" then return BB end return { call = function() return CUR end } end, to_managed_object = function(o) return o end,
 find_type_definition = function() return { get_method = function(_, m) return m end } end, PreHookResult = {}, hook = function(m, a, b) if m == "calcDamage" then CORE = { a, b } else HOOK = { a, b } end end }
json = { load_file = function() return FILE end } FILES = {} peer_present = function() return HERE end net_send = function(k, t) if k == 84 then SUP = t return end SENT[#SENT + 1] = t end net_on = function(k, f) if k == 84 then HEAR84 = f else HEAR = f end end
CHAT = {} chat_add = function(a, b) CHAT[#CHAT + 1] = b end say = function() end
enemy = { remote = {} } items = { id_of = function(o) return o.id end, category_of = function(o) return o.cat end, is_fuel = function(id) return id == "BurnerBullet" end } give = { ground_drops = DROPS }
CFG = { busy = {}, ids = { family = function(n) return n end }, pool = { BOSS = { em3000 = true } }, mp = { peers = {} }, eanim = { FPS = 30, recs = {} }, molded = { copies = {} },
 door = { get = function(o, m) return o.speed end, try = function(o, m, v) assert(math.type(v) == "float") o.speed = v end }, tgt = { positions = function() return { x = 0, z = 0 } end, dist2d = function(a, x, z) return x end,
 roots = function() return FAM and { { name = FAM, go = { call = function() return true end }, xf = { call = function() return { x = 5, z = 0 } end } } } or {} end } }
os = { clock = function() return NOW end }''')
    L.execute(body); L.execute("function run(a, b, s) for t = a, b, s or 0.5 do NOW = t CFG.bal.update(t) end end"); return L
def at(L, which="P", **kw):
    names = dict(a="AttackRate", d="DamageRate", s="StunRate", v="AnimationSpeedRateForMove")
    return all(abs(L.eval(f"{which}.f.{names[k]}") - x) < 1e-6 for k, x in kw.items())
def exact(L, s="P"): return L.eval(f"{s}.f.AttackRate == f32({1.0 if s == 'P' else 0.5}) and {s}.f.DamageRate == f32({0.8 if s == 'P' else 2.0}) and {s}.f.StunRate == 1.0 and {s}.f.AnimationSpeedRateForMove == f32({1.0 if s == 'P' else 1.2})")
def permits(L): return [(int(L.eval(f"U[{k}].f.Count")), L.eval(f"U[{k}].f.Interval")) for k in range(1, 6)]
FILE = '{ on = true, name = "Two players (recommended)", hits = 75, takes = 125, stun = 75, speed = 100, more = 1, pause = 50, b_hits = 70, b_takes = 125, b_stun = 85, b_speed = 100, ammo = 125, team = true, seq = %d%s }'

H, J = game("host"), game("client")
H.execute("run(1, 5)"); ok(H.eval("ASKED") == 0 and exact(H), "no file: the game is not touched, not even asked")
H.execute("FILE = { on = false, hits = 50, seq = 1 } run(6, 10)"); ok(H.eval("ASKED") == 0 and exact(H), "switched off: the same")
H.execute("FILE = " + FILE % (2, "") + " run(11, 16)")
ok(at(H, a=.75, d=1.0, s=.75, v=1.0), "the recommended preset: hits x0.75, taken x1.25, stagger x0.75, once and not again and again")
ok(permits(H) == [(2, .5)] * 4 + [(1, 1.0)], "one more enemy may attack at once, half the pause (the game's own next step); the fifth group is left alone")
ok(H.eval("SENT[1]") == "v2|on|75|125|75|100|1|50|125|100|Two players (recommended)" and H.eval("SENT[2]") == "1", "everybody is told, and an older build gets the nearest whole number after it")
ok(H.eval("#CHAT") == 1, "said once in the chat")
J.execute(f'NOW = 1 HEAR("{H.eval("SENT[1]")}") HEAR("1") run(1, 5)')
ok(at(J, a=.75, d=1.0, s=.75) and J.eval("CFG.bal.now.ammo") == 125, "the joiner's game does the same (the whole number after it is ignored)")
ok(permits(J) == [(1, 1.0)] * 5, "how many attack at once is the host's alone")
J.execute('HEAR("7") HEAR("x") HEAR("v2|on|1|2") HEAR("v2|maybe") run(6, 8)'); ok(at(J, a=.75, d=1.0), "nonsense is not taken")
J.execute('HEAR("v2|on|1|9000|100|300|99|0|100|500|x") run(8.5, 9)'); ok(at(J, a=.35, d=2.0, v=1.2), "numbers out of range are held to the limits")
J.execute(f'NOW = 9 HEAR("{H.eval("SENT[1]")}") run(9.5, 40)'); ok(exact(J) and J.eval("next(CFG.bal.recs)") is None, "the host silent for 25 s: every number is the game's own again, to the last bit")
H.execute('FAM = "em3000" run(17, 18)'); ok(at(H, a=.70, s=.85), "a boss near: the boss numbers, from the game's own")
H.execute('FAM = "em8940" run(19, 20)'); ok(exact(H) and permits(H) == [(1, 1.0)] * 5, "the last fight: the game's own numbers"); H.execute("FAM = nil run(21, 22)"); ok(at(H, a=.75), "and back")
H.execute("CUR = Q run(23, 24)"); ok(exact(H) and at(H, "Q", a=.375, d=2.5, v=1.2), "another set in use (the game's rank changed): the old one gets its own numbers back")
H.execute("Q.f.AttackRate, Q.f.DamageRate = f32(0.6), 1.0 run(25, 26)"); ok(at(H, "Q", a=.45, d=1.25), "a set loaded anew at the same place is read afresh"); H.execute("Q.f.AttackRate = f32(0.5) Q.f.DamageRate = 2.0 run(26.5, 27)")
H.execute("CFG.busy.busy = true run(27.5, 28)"); ok(exact(H, "Q") and permits(H) == [(1, 1.0)] * 5, "a load: put back"); H.execute("CFG.busy.busy = nil run(28.5, 29)"); ok(at(H, "Q", a=.375), "after the load: on again")
H.execute("HERE = false run(30, 31)"); ok(exact(H, "Q"), "the other player gone: put back"); H.execute("HERE = true run(32, 33) CFG.bal.set(0)"); ok(exact(H, "Q") and permits(H) == [(1, 1.0)] * 5, "the scripts reset: put back")
H.execute("FILE = " + (FILE % (3, "")).replace("on = true", "on = false") + " run(34, 38)"); ok(exact(H, "Q") and H.eval("SENT[#SENT - 1]") == "v2|off" and H.eval("SENT[#SENT]") == "0", "switched off while playing: put back, and told")

print("-- limits, old choices, more players")
H = game("host"); H.execute("CUR = Q FILE = " + (FILE % (1, "")).replace("hits = 75", "hits = 1").replace("takes = 125", "takes = 999").replace("speed = 100", "speed = 500") + " run(1, 5)")
ok(at(H, "Q", a=.35, d=2.5, v=1.25), "a broken file on Madhouse numbers: held to the file's limits and to what may be written")
ok(abs(H.eval("CFG.bal.hit_k") - .35) < 1e-6, "the scale kept for the last blow is the whole number really written, the game's step in it")
H = game("host"); H.execute("FILE = { on = true, enemies = 1, bosses = 2, seq = 1 } run(1, 5)"); ok(at(H, a=.75, d=1.0, s=1, v=1) and H.eval("SENT[2]") == "1", "a file of the old launcher: Hard is x0.75 and x1.25 as before, nothing else")
H.execute('FAM = "em3000" run(6, 7)'); ok(at(H, a=.55, d=1.2) and H.eval("SENT[#SENT]") == "2", "...and Very hard for bosses")
J = game("client"); J.execute('NOW = 1 HEAR("2") run(1, 2)'); ok(at(J, a=.55, d=1.2, s=1), "an older host's whole number: its step"); J.execute('HEAR("0") run(3, 4)'); ok(exact(J), "...and its 0: put back")
H = game("host"); H.execute("CFG.mp.peers[3] = {} CFG.mp.peers[4] = {} FILE = " + FILE % (1, "") + " run(1, 5)")
ok(at(H, a=.56, s=.56) and permits(H)[0][0] == 4 and H.eval("CFG.bal.now.ammo") == 167, "four players: the step again (x0.75), an attacker each, more ammunition")
J.execute(f'NOW = 5 HEAR("{H.eval("SENT[1]")}") run(5, 6)'); ok(at(J, a=.56, s=.56), "...the same number in the joiner's game")

print("-- (13.60) what goes on around it")
H = game("host"); H.execute("FILE = " + FILE % (1, "") + " run(1, 5) SENT = {} FAM = 'em3000' run(5.5, 6) FAM = nil run(6.5, 7) FAM = 'em3000' run(7.5, 8) FAM = nil run(8.5, 12)")
ok(at(H, a=.70) and H.eval("#SENT") == 2, "a boss that comes and goes at 30 m: told once, not at every step"); H.execute("run(12.5, 17)"); ok(at(H, a=.75), "...and 8 s after it was last near: the enemies' numbers again")
H.execute("CHATS, SENT = #CHAT, {} HERE = false run(17.5, 19)"); ok(exact(H) and H.eval("#CHAT == CHATS and CFG.bal.report().preset") == "off", "the other game loads: put back, not a word in the chat")
H.execute("HERE = true run(19.5, 19.5)"); ok(at(H, a=.75) and H.eval("#SENT") == 2 and H.eval("#CHAT == CHATS"), "...back: told at once")
H.execute("BAD = 0 OLDROOTS = CFG.tgt.roots CFG.tgt.roots = function() return { { name = 'em3000', go = { call = function() return true end }, xf = { call = function() error('gone') end } } } end run(20, 30)")
ok(H.eval("CFG.bal.n.errors") == 0 and at(H, a=.75), "a boss that is gone since the last scan stops nothing")
H.execute("CFG.tgt.roots = function() if NOW % 2 < 0.4 then error('x') end return {} end run(31, 80)"); ok(H.eval("CFG.bal.n.errors") >= 10 and not H.eval("CFG.bal.dead"), "an error now and then does not switch it off for good")
H.execute("CFG.tgt.roots = function() error('x') end run(81, 90)"); ok(H.eval("CFG.bal.dead") and exact(H), "ten in a row do, and everything is put back")

print("-- (13.60) paused while one player is left")
def fresh(role):
    L = game(role); L.execute("THEY = false CFG.dw = { dead = false, remote_dead = function() return THEY end } CFG.team = { list = {} }"); return L
def pair(a, b, say="", now=None): # both games run side by side, what the host says is heard
    H.execute(say)
    t = a
    while t <= b:
        k = H.eval("#SENT"); H.execute(f"NOW = {t} CFG.bal.update({t})")
        for i in range(k + 1, H.eval("#SENT") + 1): J.execute(f'NOW = {t} HEAR("{H.eval(f"SENT[{i}]")}")')
        J.execute(f"NOW = {t} CFG.bal.update({t})"); t += .5
H, J = fresh("host"), fresh("client"); base = "FILE = " + (FILE % (1, "")).replace("speed = 100", "speed = 110"); pair(1, 5, base)
ok(at(H, a=.75, v=1.1) and at(J, a=.75, v=1.1) and J.eval("CFG.bal.now.clip") == 110, "both alive (or one only down: not dead): the chosen numbers")
C = H.eval("#CHAT"), J.eval("#CHAT")
pair(5.5, 14, "THEY = true"); pair(14.5, 16, "THEY = false"); pair(16.5, 26, "THEY = true"); ok(at(H, a=.75) and (H.eval("#CHAT"), J.eval("#CHAT")) == C, "dead for less than 10 s, twice: nothing changes")
pair(26.5, 28); ok(exact(H) and exact(J) and permits(H) == [(1, 1.0)] * 5, "10 s on end: the game's own numbers in both games, to the last bit")
ok(H.eval("CFG.bal.now.ammo") == 125 and J.eval("CFG.bal.now.ammo") == 125, "...but the ammunition stays")
ok(H.eval("CFG.bal.hit_k") == 1 and J.eval("CFG.bal.now.clip") == 100, "...the last blow and the copies' clips go by the game's own too")
ok(H.eval("SENT[#SENT]") == "0" and H.eval("SENT[#SENT - 1]").endswith("|p"), "an older build is told its 0")
ok((H.eval("#CHAT"), J.eval("#CHAT")) == (C[0] + 1, C[1] + 1) and H.eval("CFG.bal.report().paused") and J.eval("CFG.bal.report().paused"), "one line in each chat, and the report says so")
pair(28.5, 30, "CFG.busy.busy = true"); pair(30.5, 31, "CFG.busy.busy = nil"); pair(31.5, 34, "HERE = false"); pair(34.5, 36, "HERE = true"); pair(36.5, 37, "THEY = false"); pair(37.5, 60, "THEY = true")
ok(exact(H) and exact(J) and (H.eval("#CHAT"), J.eval("#CHAT")) == (C[0] + 1, C[1] + 1) and H.eval("CFG.bal.n.pauses") == 1, "a load, a stall, a mark that goes for a moment: still paused, nothing said again")
pair(60.5, 64, "THEY = false"); ok(at(H, a=.75, v=1.1) and at(J, a=.75, v=1.1) and permits(H)[0] == (2, .5) and J.eval("CFG.bal.now.clip") == 110 and abs(H.eval("CFG.bal.hit_k") - .75) < 1e-6, "back alive: the chosen numbers again, everywhere")
ok((H.eval("#CHAT"), J.eval("#CHAT")) == (C[0] + 2, C[1] + 2) and H.eval("CFG.bal.report().paused") is False, "...and one line")
pair(64.5, 76, "CFG.dw.dead = true"); ok(exact(H) and exact(J), "the host dead: the same"); pair(76.5, 80, "FILE = { on = false, seq = 2 }"); ok(exact(H) and exact(J) and J.eval("CFG.bal.report().preset") == "off", "switched off while paused")
H = fresh("host"); H.execute(base + " CFG.mp.peers[3] = {} CFG.mp.peers[4] = {} CFG.team.list[3] = { dead = true } THEY = true run(1, 20)"); ok(at(H, a=.56), "four players, two dead: two are left, not paused")
H.execute("CFG.team.list[4] = { dead = true } run(20.5, 32)"); ok(exact(H) and H.eval("CFG.bal.now.ammo") == 167, "three dead: paused")

print("-- a hit is scaled once")
H, J = game("host"), game("client"); H.execute("FILE = " + FILE % (1, "") + " run(1, 5)"); J.execute(f'NOW = 5 HEAR("{H.eval("SENT[1]")}") run(5, 6)')
told = 100 * J.eval("P.f.AttackRate"); ok(abs(told - 75) < 1e-6, "the joiner's hit of 100 is 75 in its own game; that number is written into the host's health")
handed = H.eval(f"CFG.bal.unscale({told})"); ok(75 - 1e-6 <= handed * H.eval("P.f.AttackRate") < 76, "the last blow goes through the host's damage call: its scale is taken out first, 75 again")
H.execute("P.f.AttackRate = f32(0.7) run(5.5, 6)"); handed = H.eval("CFG.bal.unscale(28)"); ok(at(H, a=.525) and 28 - 1e-6 <= handed * H.eval("P.f.AttackRate") < 29, "...also on the game's step 6 (x0.7), where 40 took off 28 in the reports")
H.execute("CFG.bal.set(0)"); ok(H.eval("CFG.bal.unscale(40)") == 40 and H.eval("CFG.bal.stun()") == 1, "off: handed over as it is")
a = src.index("function HIT.apply("); ap = src[a:src.index("\nfunction HIT.receive_hit", a)]
ok(src.count("CFG.bal.unscale(dmg)") == 2 and ap.index("if exact then") < ap.index("CFG.bal.unscale(dmg)") < ap.index("local dc = e.dmg_comp"), "HIT.apply: only the joiner's exact last blow (the other place is the function itself)")

print("-- the copies' clip speed")
J.execute('''LAY = { speed = 1.0 } BUG = { speed = 1.0 } CFG.eanim.recs.Em3000_1 = { layer = LAY } CFG.eanim.recs.Em2000_1 = { layer = BUG } NOW = 10 HEAR("v2|on|100|100|100|120|0|100|100|120|Custom")
for k = 0, 40 do local t = 10 + k * 0.1 NOW = t
 enemy.remote.Em3000_1 = enemy.remote.Em3000_1 or { bank = 1, motion = 5 } enemy.remote.Em2000_1 = enemy.remote.Em2000_1 or { bank = 2, motion = 7 }
 enemy.remote.Em3000_1.frame, enemy.remote.Em3000_1.buf = k * 3.6, { { t = t } } enemy.remote.Em2000_1.frame, enemy.remote.Em2000_1.buf = k * 3, { { t = t } } CFG.bal.update(t) end''')
ok(abs(J.eval("LAY.speed") - 1.2) < 1e-9 and J.eval("BUG.speed") == 1.0, "an enemy that runs 1.2 times as fast on the host does so here; one that does not (Mia) stays at 1.0")
J.execute('enemy.remote.Em3000_1.grab = "CommonThrowL_EM:Start" NOW = 14.2 CFG.bal.update(14.2)'); ok(J.eval("LAY.speed") == 1.0, "a grab: 1.0"); J.execute('enemy.remote.Em3000_1.grab = nil NOW = 14.4 CFG.bal.update(14.4) LAY.speed = 0.3 NOW = 14.6 CFG.bal.update(14.6)')
ok(J.eval("LAY.speed") == 0.3, "a speed somebody else set is left alone"); J.execute('LAY.speed = 1.2 HEAR("v2|on|100|100|100|110|0|100|100|110|Custom") run(15.1, 15.3, 0.1)'); ok(abs(J.eval("LAY.speed") - 1.1) < 1e-9, "another speed (a boss near): the one measured before is not kept")
J.execute('HEAR("v2|off") run(15.6, 16.6, 0.1)'); ok(J.eval("LAY.speed") == 1.0 and J.eval("next(CFG.bal.sped)") is None, "switched off: 1.0 again")

print("-- ammunition picked up")
H = game("host"); H.execute('''function box(id, cat, n, most, x) AT = AT + 16 local b = { id = id, cat = cat, n = n, at = AT, here = true, x = x or 0 }
 b.item = { id = id, cat = cat, get_address = function() return b.at end, call = function(_, m, a) if m == "getStackNum" then return b.n elseif m == "getMaxStackNum" then return most or 30 elseif m == "setStackNum" then b.n = a
  elseif m == "isDropOrSceneSet" then return b.here elseif m == "get_GameObject" then return { call = function(_, g) if g == "get_Name" then return id .. "Box" end return { call = function() return { x = b.x, y = 0, z = 0 } end } end } end end }
 b.call = function() return b.item end return b end
function take(b, fits) HOOK[1]({ nil, b }) b.got = b.n if fits ~= false then b.here = false end HOOK[2](1) return b.got end''')
H.execute("run(1, 3)"); ok(H.eval("HOOK") is None, "off: the pickup is not even hooked")
H.execute("FILE = " + (FILE % (1, "")).replace("ammo = 125", "ammo = 75") + " run(4, 8)")
ok([H.eval(f'take(box("ShotgunBullet", 2, 2))') for _ in range(4)] == [1, 2, 1, 2], "75 % of 2, four times: 6 of 8 in all, the rest is kept for the next box")
ok(H.eval('take(box("HandgunBullet", 2, 10))') == 7 and H.eval('take(box("MagnumBullet", 2, 1))') == 1, "10 is 7, and never less than 1")
ok(H.eval('take(box("BurnerBullet", 2, 150, 500))') == 150 and H.eval('take(box("Fuse", 4, 1))') == 1 and H.eval('take(box("Herb", 3, 1, 5))') == 1, "fuel and key items are never touched, one herb never becomes none")
H.execute('DROPS[1] = { name = "HandgunBulletBox", placed = { 50, 0, 0 } }'); ok(H.eval('take(box("HandgunBullet", 2, 10, 30, 50.5))') == 10, "what a player dropped is not scaled again")
H.execute('B = box("HandgunBullet", 2, 20) take(B, false)'); ok(H.eval("B.got") == 15 and H.eval("B.n") == 20, "it did not fit: its own number again, so nothing of it can be saved"); ok(H.eval("take(B)") == 20, "...and it is taken as it is the next time")
H.execute("FILE = " + (FILE % (2, "")).replace("ammo = 125", "ammo = 200") + " run(9, 12)"); ok(H.eval('take(box("HandgunBullet", 2, 20))') == 30, "more: never over what fits in one place")
H.execute("FILE = " + (FILE % (5, "")).replace("ammo = 125", "ammo = 160") + " run(12.1, 16)"); H.execute("CFG.bal.carry = {}")
ok([H.eval('take(box("Herb", 3, 1, 5))') for _ in range(5)] == [1, 2, 1, 2, 2] and [H.eval('take(box("Gunpowder", 7, 1, 10))') for _ in range(5)] == [1, 2, 1, 2, 2], "(13.65) healing and crafting items at 160 %: eight for five")
ok([H.eval('take(box("Scrap", 7, 1, 1))') for _ in range(3)] == [1, 1, 1], "what does not stack stays one")
H.execute("FILE = { on = false, seq = 6 } run(16.5, 20)"); ok(H.eval('take(box("HandgunBullet", 2, 10))') == 10, "off again: as it lies there")
# (13.998) each kind of supply apart, the rules, and the older file
H.execute("SUP = nil FILE = " + (FILE % (30, "")).replace("ammo = 125", "ammo = 200, heal = 100, craft = 150, t_hand = 50, t_shot = 150, t_magnum = 100, t_mg = 100, t_gren = 100") + " run(21, 24)")
ok(H.eval("SUP") == "100|150|50|150|100|100|100", "supplies: told to everybody, each kind apart")
ok(H.eval('take(box("HandgunBullet", 2, 10))') == 10 and H.eval('take(box("ShotgunBullet", 2, 4))') == 12 and H.eval('take(box("MagnumBullet", 2, 3))') == 6, "200 %, of that half for the handgun, one and a half for the shotgun")
ok(H.eval('take(box("RemedyM", 3, 2, 5))') == 2 and H.eval('take(box("ChemicalS", 7, 2, 10))') == 3, "healing 100 %, crafting 150 %")
J2 = game("client"); J2.execute(f'NOW = 1 HEAR("v2|on|75|125|75|100|1|50|200|100|x") HEAR84("{H.eval("SUP")}") run(1, 3) x = {{ id = "RemedyM", cat = 3 }}')
ok(J2.eval('CFG.bal.rate(CFG.bal.now, 3, "RemedyM")') == 100 and J2.eval('CFG.bal.rate(CFG.bal.now, 2, "ShotgunBullet")') == 300, "the joiner's game has the same numbers")
J2.execute('HEAR84("1|2") HEAR84("9999|1|1|1|1|1|1")'); ok(J2.eval("CFG.bal.sup.heal") == 100, "nonsense is not taken")
J3 = game("client"); J3.execute('NOW = 1 HEAR("v2|on|75|125|75|100|1|50|160|100|x") run(1, 3)'); ok(J3.eval('CFG.bal.rate(CFG.bal.now, 3, "Herb")') == 160, "an older host: healing goes with the ammunition")
H.execute("FILE = " + (FILE % (31, "")) + " run(25, 28)"); ok(H.eval("CFG.bal.choice.heal") == 125 and H.eval("SUP") == "125|125|100|100|100|100|100", "an older launcher's file: one number for all three")
H.execute("pstat = { bleed = { SECS = 50 }, revive_hold = 3, revive_pct = 30 } FILE = " + (FILE % (32, ", both = true, ff = 40, bleed_s = 90, rev_s = 3, rev_hp = 60")) + " run(29, 32)")
ok(H.eval("pstat.bleed.SECS") == 90 and H.eval("pstat.revive_pct") == 60 and H.eval("pstat.revive_hold") == 3 and H.eval("CFG.bal.both") is True and H.eval("CFG.bal.ff") == 40 and H.eval("CFG.bal.rule_own.bleed_s") == 50, "the rules: set, my own kept aside")
# (13.998) chainsaw Jack's open core gives back the hit's own number: scaled on the way in, its own again afterwards, in both games
for L, n in ((H, "host"), (J2, "joiner")):
    L.execute('INFO = obj({ Damage = 100.0 }) CFG.bal.core_k = 0.5 CFG.bal.core_install() CORE[1]({ 0, 0, INFO }) SAW = INFO.f.Damage RET = CORE[2](7)')
    ok(L.eval("SAW") == 50 and L.eval("INFO.f.Damage") == 100 and L.eval("RET") == 7, f"a hit on the open core counts half at 50 %, and keeps its own number ({n})")
    L.execute('CFG.bal.core_k = 1 CORE[1]({ 0, 0, INFO }) SAW = INFO.f.Damage CORE[2](7)'); ok(L.eval("SAW") == 100, "balancing off: untouched")
H.execute("FILE = { on = false, seq = 33 } run(33, 36)"); ok(H.eval("pstat.bleed.SECS") == 50 and H.eval("pstat.revive_pct") == 30 and H.eval("CFG.bal.both") is False and H.eval("CFG.bal.ff") == 0, "switched off: my own again")
for L, n in ((H, "host"), (J, "joiner")): ok(L.eval("CFG.bal.n.errors") == 0 and L.eval("CFG.bal.n.pick_errors") is None and L.eval("CFG.bal.n.clip_errors") is None and L.eval("CFG.bal.report().in_use") is not None, f"no errors ({n}), and the report can be made")
sys.exit(1 if bad else 0)
