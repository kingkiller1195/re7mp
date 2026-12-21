# (13.23) balancing: the host's level scales two numbers in both games and always puts them back. The real script text: py -3.12 tools/lua_1323.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nCFG.bal = {"); body = src[i:src.index("\n-- Called for every setGamemode", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(role):
    L = LuaRuntime(); L.execute(f'''SENT, ASKED, HERE, BOSS = {{}}, 0, true, false state = {{ role = "{role}" }}
function set(a, d, at) local f = {{ AttackRate = a, DamageRate = d }} return {{ f = f, get_address = function() return at end, get_field = function(_, k) return f[k] end, set_field = function(_, k, v) f[k] = v end }} end
P = set(1.0, 0.8, 1) Q = set(0.5, 2.0, 2) CUR = P sdk = {{ get_managed_singleton = function() ASKED = ASKED + 1 return {{ call = function() return CUR end }} end }}
json = {{ load_file = function() return FILE end }} FILES = {{}} peer_present = function() return HERE end net_send = function(k, t) SENT[#SENT + 1] = t end net_on = function(k, f) HEAR = f end chat_add = function() end say = chat_add
CFG = {{ busy = {{}}, ids = {{ family = function(n) return n end }}, pool = {{ BOSS = {{ em3000 = true }} }}, tgt = {{ positions = function() return {{ x = 0, z = 0 }} end, dist2d = function(a, x, z) return x end,
 roots = function() return {{ {{ name = "em3000", go = {{ call = function() return BOSS end }}, xf = {{ call = function() return {{ x = 5, z = 0 }} end }} }} }} end }} }}
os = {{ clock = function() return NOW end }}''')
    L.execute(body); L.execute("function run(a, b) for t = a, b, 0.5 do NOW = t CFG.bal.update(t) end end"); return L
def at(L, a, d, s="P"): return abs(L.eval(f"{s}.f.AttackRate") - a) < 1e-6 and abs(L.eval(f"{s}.f.DamageRate") - d) < 1e-6
H, J = game("host"), game("client")
H.execute("run(1, 5)"); ok(H.eval("ASKED") == 0 and at(H, 1, .8), "no file: the game is not touched, not even asked")
H.execute("FILE = { on = false, enemies = 2, bosses = 2, seq = 1 } run(6, 10)"); ok(H.eval("ASKED") == 0, "switched off: the same")
H.execute("FILE = { on = true, enemies = 1, bosses = 2, seq = 2 } run(11, 16)"); ok(at(H, .75, 1.0), "Hard: the players hit x0.75 and take x1.25, once and not again and again"); ok(H.eval("SENT[#SENT]") == "1", "the joiner is told")
J.execute('NOW = 1 HEAR("1") run(1, 5)'); ok(at(J, .75, 1.0), "the joiner's game does the same"); J.execute('HEAR("7") HEAR("x") run(6, 8)'); ok(at(J, .75, 1.0), "nonsense is not taken")
J.execute("run(9, 40)"); ok(at(J, 1, .8), "the host silent: put back")
H.execute("BOSS = true run(17, 18)"); ok(at(H, .55, 1.2), "a boss near: the boss choice, from the game's own numbers"); H.execute("BOSS = false run(19, 20)"); ok(at(H, .75, 1.0), "and back")
H.execute("CUR = Q run(21, 22)"); ok(at(H, 1, .8) and at(H, .375, 2.5, "Q"), "another set in use (the game's rank changed): the old one gets its own numbers back")
H.execute("Q.f.AttackRate, Q.f.DamageRate = 0.6, 1.0 run(23, 24)"); ok(at(H, .45, 1.25, "Q"), "a set loaded anew at the same place is read afresh")
H.execute("HERE = false run(25, 26)"); ok(at(H, .6, 1.0, "Q"), "the other player gone: put back"); H.execute("HERE = true run(27, 28) CFG.bal.set(0)"); ok(at(H, .6, 1.0, "Q"), "the scripts reset: put back")
ok(H.eval("CFG.bal.n.errors") == 0 and J.eval("CFG.bal.n.errors") == 0, "no errors"); sys.exit(bad)
