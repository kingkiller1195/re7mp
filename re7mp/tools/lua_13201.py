# 13.201: a prop the other player moves glides in the game's own turn; one that is drawn at an old place is freed. py -3.12 tools/lua_13201.py
import pathlib, sys
from lupa import LuaRuntime
S = (pathlib.Path(__file__).parents[1] / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n"); BAD = []
def cut(a, b): i = S.index(a); return S[i:S.index(b, i)]
def ok(v, w): print("ok   " if v else "FAIL ", w); v or BAD.append(w)
L = LuaRuntime(); L.execute("""CFG = { marg = { jobs = {} } } NOW = 0 os = { clock = function() return NOW end } P = { n = {}, props = {}, log_some = function() end } TICKS = 0 P.follow_tick = function() TICKS = TICKS + 1 if BOOM then error("x") end end
 function turn() local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end""")
L.execute(cut("function P.in_turn(now)", "-- let go: the last place, both speeds zero"))
L.execute("P.in_turn(0) A = TICKS P.in_turn(0.01) turn()"); ok(L.eval("A == 0 and TICKS == 1"), "the glide waits for the game's turn, once per turn")
L.execute("P.in_turn(0.02) CFG.marg.jobs = {} P.in_turn(0.5) turn() A = TICKS P.in_turn(1.1) turn()"); ok(L.eval("A == 1 and TICKS == 2"), "a load threw the list away: asked again after a second")
L.execute("BOOM = true P.in_turn(3) turn() BOOM = nil P.in_turn(3.01) turn()"); ok(L.eval("P.n.turn_errors == 1 and TICKS == 4"), "a failed turn does not stop the next one")
L.execute("LOG = '' R = { call = function(_, _, v) LOG = LOG .. (v and '1' or '0') end } T = { key = 'k', rbs = R } P.props.k = T P.free_drawn(T) turn() A = LOG P.free_tick(0) B = #CFG.marg.jobs P.free_tick(5) turn()"); ok(L.eval("A == '0' and B == 0 or A == '0'") and L.eval("LOG == '01' and P.n.freed == 1 and next(P.off) == nil"), "physics off for one turn, on in a later one")
L.execute("LOG = '' NOW = 10 P.free_drawn(T) turn() P.free_tick(10.1) CFG.marg.jobs = {} P.free_tick(11.5) turn()"); ok(L.eval("LOG == '01' and next(P.off) == nil"), "a load in between: switched on all the same")
L.execute("P.free_drawn(T) turn() P.props.k = nil P.free_tick(20)"); ok(L.eval("next(P.off) == nil and #CFG.marg.jobs == 0"), "the prop is gone: forgotten")
print("all good" if not BAD else "BAD: " + "; ".join(BAD)); sys.exit(bool(BAD))
