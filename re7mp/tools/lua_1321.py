# (13.21) the joiner follows the host's on-death settings. The real script text, two games: py -3.12 tools/lua_1321.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
i = src.index("\nCFG.dsame = {"); body = src[i:src.index("\nnet_on(CFG.dsame.MSG", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game(role, mode, pct):
    L = LuaRuntime(); L.execute(f'''SENT = {{}} CHAT = 0 net_send = function(k, t) SENT[#SENT + 1] = t end say = function() end chat_add = function() CHAT = CHAT + 1 end HERE = true peer_present = function() return HERE end
state = {{ role = "{role}" }} death = {{ mode = {mode}, exec_wipe = true }} DEATH_MODES = {{ "a", "b", "c", "d" }} pstat = {{ bleed = {{ on = true, SECS = 40 }}, revive_pct = {pct}, revive_hold = 3.0, revive_radius = 3.1 }} CFG = {{ dw = {{ auto_revives = false }} }}''')
    L.execute(body); L.execute("D = CFG.dsame function run(a, b) for t = a, b do D.update(t) end end"); return L
H, J = game("host", 2, 100), game("client", 4, 30); m = lambda g: g.eval("death.mode")
def pass_on():
    J.globals().P = list(H.eval("SENT").values())[-1]; J.execute("D.hear(P, T or 0)")
H.execute("run(1, 5)"); ok(H.eval("#SENT") == 1, "the host tells its settings once, not every tick"); pass_on(); J.execute("run(1, 5)")
ok(m(J) == 2 and J.eval("pstat.revive_pct") == 100 and J.eval("pstat.revive_radius") == 3.1, "the joiner plays by them")
ok(J.eval("CHAT") == 1 and J.eval("#SENT") == 0, "and is told once in the chat; a joiner sends nothing")
ok(J.eval('D.own_of("mode", death.mode)') == 4 and J.eval('D.own_of("revive_pct", pstat.revive_pct)') == 30, "the joiner's own choices are what is saved")
J.execute("death.mode = 3"); ok(J.eval('D.own_of("mode", death.mode)') == 3, "a change made while following is kept as the joiner's own"); J.execute("run(6, 7)")
ok(m(J) == 2 and J.eval('D.own_of("mode", death.mode)') == 3, "but the host's stays in use")
H.execute("death.mode = 4 run(6, 7)"); pass_on(); J.execute("pstat.downed = true run(8, 9)"); ok(m(J) == 2, "nothing is swapped while the joiner is down")
J.execute("pstat.downed = false run(10, 11)"); ok(m(J) == 4, "the host's change comes over after it")
J.execute("HERE = false run(12, 20)"); ok(m(J) == 4, "a short silence changes nothing"); J.execute("run(21, 40)")
ok(m(J) == 3 and J.eval("pstat.revive_pct") == 30, "the host gone: the joiner's own settings are back")
for t in ("1.0|0.0", "9.0", "2.5|1.0", "x", "4.0|7.0", ""): J.globals().B = t; J.execute("D.host = nil D.hear(B, 41)"); ok(J.eval("D.host") is None, f"refused: {t!r}")
G = game("client", 1, 30); G.execute("run(1, 2)"); ok(m(G) == 4, "Independent (1) becomes Downed and revive")
sys.exit(bad)
