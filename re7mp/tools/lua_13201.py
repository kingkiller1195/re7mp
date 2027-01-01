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
# --- a shadow puzzle's door swings for the other player
L = LuaRuntime(); L.execute("""P = { n = {}, event = function(t) EV = t end } ST, SET, HAS = "StateCheck_Open_PauseStart", {}, { Open = true, Open_PauseEnd = true }
 function at(x) return { call = function() return { call = function() return { x = x, y = 0, z = 0 } end } end } end FX = 5 function player_object() return at(0) end
 FS = { call = function(_, m, n) if m == "get_GameObject" then return at(FX) end return HAS[n] == true end } function read_state() return ST end function set_state(_, n) SET[#SET + 1] = n return true end""")
L.execute(cut("P.REVEAL_M, P.REVEAL_NEWS_S", "function P.apply_heard(now)"))
L.execute("R = P.reveal(FS, 0) ST = 'Open_state00' P.reveal_tick(3)"); ok(L.eval("R == true and #SET == 1 and SET[1] == 'Open' and #P.reveals == 1"), "near: the door swings, and is left alone meanwhile")
L.execute("ST = 'StateCheck_Open' P.reveal_tick(6)"); ok(L.eval("SET[2] == 'Open_PauseEnd' and #P.reveals == 0"), "then the step that frees the way")
L.execute("SET = {} P.reveal(FS, 10) ST = 'StateCheck_Open_PauseEnd' P.reveal_tick(11)"); ok(L.eval("#SET == 1 and #P.reveals == 0"), "my own level was quicker: nothing more")
L.execute("SET, ST = {}, 'Open_state00' P.reveal(FS, 20) P.reveal_tick(33)"); ok(L.eval("SET[2] == 'Open_PauseEnd' and #P.reveals == 0"), "it never ends: open after 12 s")
L.execute("SET, FX = {}, 60 A = P.reveal(FS, 40) FX, HAS = 5, { Open_PauseEnd = true } B = P.reveal(FS, 40)"); ok(L.eval("A == false and B == false and #SET == 0"), "far away, or no such step: as before")
# --- yes and no by the game's own confirm and cancel
L = LuaRuntime(); L.execute("""DOWN, BIND, AIM, KB, UI = {}, { [23] = 1, [24] = 2 }, false, true, false
 local function st(n, v) return { is_static = function() return true end, get_data = function() return v end, get_name = function() return n end } end
 sdk = { typeof = function(t) return t end, get_managed_singleton = function() return { call = function(_, m, c) if m == "isCommandDown" then return DOWN[c] == true end return BIND[c] end } end,
  find_type_definition = function(t) return t == "app.Command.HIDCommandType" and { get_field = function(_, n) return st(n, n == "Confirm" and 23 or 24) end } or { get_fields = function() return { st("F", 1), st("RButton", 2), st("Alpha5", 3) } end } end,
  get_primary_camera = function() return { call = function() return { call = function() return { call = function() return AIM end } end } end } end }
 reframework = { is_drawing_ui = function() return UI end } CFG = { ask = {}, leave = { keys_ok = function() return true end }, padkeys = { keyboard = function() return KB end } }""")
L.execute(cut("function CFG.ask.keys()", "function CFG.ask.take("))
L.execute("W = CFG.ask.words() DOWN[23] = true Y, N = CFG.ask.keys()"); ok(L.eval("W == 'hold F = yes   hold right click = no' and Y == true and N == false"), "F is yes, right click is no, and the words say so")
L.execute("DOWN = { [24] = true } Y, N = CFG.ask.keys() AIM = true Y2, N2 = CFG.ask.keys()"); ok(L.eval("Y == false and N == true and N2 == false"), "aiming with the right button is no answer")
L.execute("BIND = { [23] = 3, [24] = 3 } W = CFG.ask.words() Y, N = CFG.ask.keys()"); ok(L.eval("W == 'hold 5 = yes   hold 5 = no' and N == true"), "another key set in the controls: that one, also while aiming")
L.execute("UI = true Y, N = CFG.ask.keys() UI, KB = false, false W = CFG.ask.words(true)"); ok(L.eval("Y == false and N == false and W == 'hold A = yes'"), "the mod's own window is open: no answer; a controller: A")
print("all good" if not BAD else "BAD: " + "; ".join(BAD)); sys.exit(bool(BAD))
