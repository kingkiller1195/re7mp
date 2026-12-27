"""13.97, the owner's answers of 25 Dec: the film vote and the question at Lucas's TV, run outside the game.   py -3.12 tools/lua_1397_owner.py"""
import lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(v, t):
    global bad
    print("ok   " if v else "WRONG", t); bad += 0 if v else 1
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
L.execute('''NOW, SENT, PEER = 0, {}, true  os.clock = function() return NOW end
CFG = { DEFAULT_NAME = "Friend", marg = { jobs = {} }, tp = { go = function() TP = (TP or 0) + 1 end }, tapejoin = { KEY_YES = 1, KEY_NO = 2, quiet = function() return true end, mid_text = function(t) TEXT = t end } }
state = { remote_name = "Bo", local_pos = { x = 0, y = 0, z = 0 } }  say = function() end
peer_present = function() return PEER end  net_send = function(k, t) SENT[#SENT + 1] = t end  net_on = function() end  hook_method = function() end  player_object = function() return "me" end
sdk = { to_managed_object = function(x) return x end, find_type_definition = function() end, typeof = function(x) return x end, get_managed_singleton = function() return { call = function() return PLAYING end } end }
KEY = {}  reframework = { is_drawing_ui = function() return false end, is_key_down = function(_, k) return KEY[k] == true end }
function video(result) local h = { r = result } function h:call(m, v) if m == "get_Result" then return self.r elseif m == "set_Result" then self.r = v end end
  function h:get_field() return { call = function() return true end } end
  local c = { IsCutinCancel = true, CutinHandle = h, IsMovieCancel = false } function c:get_field(n) return self[n] end function c:set_field(n, v) self[n] = v end return c, h end''')
L.execute(cut("CFG.vsync = { MSG = 39", "function CFG.vsync.report()"))
L.execute(cut("CFG.tvask = {", "\nCFG.tapejoin = {"))
L.execute('''V = CFG.vsync function film(on, t) NOW = t PLAYING = on V.at = -100 V.update(t) end
function disp(c) SEEK, QUIET, STOP = nil, nil, nil local m = { call = function(_, n, x) if n == "get_DurationTime" then return 45000 elseif n == "stop" then STOP = true else SEEK = x end end } local w = { call = function(_, n) QUIET = n end }
  local a = { IsPlaying = true, MovieCompo = m, WwiseCompo = w, VideoControl = c } function a:get_field(n) return self[n] end return a end
function y(t) NOW = t V.key(t) KEY[1] = true V.key(t) KEY = {} V.key(t) end''')
L.execute('film(true, 1) V.receive("v|on") D = disp() V.draw(3)'); ok("both must say yes" in E("TEXT"), "a film for both: the question is on the screen")
L.execute('y(4) V.before_film({ nil, D }) V.draw(4)'); ok(E("STOP == nil and SENT[#SENT] == 'v|skip'") and "Waiting for Bo" in E("TEXT"), "my yes alone: the film goes on, the other player is told")
L.execute('V.receive("v|skip") V.before_film({ nil, D })'); ok(E("STOP and SEEK == nil and QUIET == 'stopAll'"), "both said yes: film and sound stopped")
L.execute('NOW = 5 V.before_film({ nil, D })'); ok(E("SEEK == nil"), "a second later: nothing more")
L.execute('NOW = 6.5 V.before_film({ nil, D })'); ok(E("SEEK == 44850000"), "still running after 2 s: put at its last moment, in microseconds")
L.execute('film(false, 7) film(true, 8) D = disp() V.before_film({ nil, D })'); ok(E("STOP == nil and V.my_vote == nil"), "the next film starts without votes")
L.execute('V.receive("v|skip") V.draw(9.8)'); ok("Bo wants to skip" in E("TEXT") and E("STOP == nil"), "their yes alone: I am asked, my film goes on")
L.execute('film(false, 10) film(true, 11) C, H = video(0) V.before_update({ nil, C })'); ok(E("H.r == 1 and V.my_vote ~= nil"), "a yes in the game's own box is a vote")
L.execute('V.receive("v|skip") V.before_film({ nil, disp(C) })'); ok(E("C.IsMovieCancel and STOP == nil"), "a film with the game's own skip uses that")
L.execute('film(false, 20) V.receive("v|off|3") film(true, 21) D = disp() y(23) V.before_film({ nil, D })'); ok(E("STOP"), "nobody else has a film: my yes is enough")
L.execute('film(false, 30) KEY[1] = true film(true, 31) V.key(31) V.key(32)'); ok(E("V.my_vote == nil"), "Y held since before the film is no answer")
L.execute('KEY = {}')
L.execute('''T = CFG.tvask CFG.gsync = { FOLLOW_S = 2, put = function(_, st) PUT = st return true end } IB = { call = function(_, m) if m == "get_Enabled" then return true end PRESSED = m end }
R = { st = "Wait", go = { call = function(_, m) if m == "getComponent(System.Type)" then return IB end return { call = function(_, n) return n == "get_Position" and { x = CX or 1, y = 0, z = 0 } or nil end } end } }
function step(t) NOW = t return T.step("tv", R, S, t) end  function run() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end S = { at = 0 }''')
# (13.99999: the video waits for nobody; the rest of the new rules is in lua_1399993_lucas.py. Here: the keys, and being taken there)
L.execute('CFG.gsync.their_from, CFG.gsync.m, CFG.gsync.state = {}, { tv = R }, function() return R.st end R.fsm, S.to = {}, "StartEvent" T.mine_again = function() end')
L.execute('step(200) T.update(200) KEY[2] = true T.update(201) T.update(202)'); ok(E("T.q == nil and PUT == nil and T.n.no == 1"), "N: the question goes, nobody is moved")
L.execute('T.past = nil KEY = {} CX = 9 TP = 0 step(300) T.update(300) KEY[1] = true T.update(301) T.update(301.1)'); ok(E("TP") == 1 and E("PUT") is None, "Y from far away: brought to the chair first")
L.execute('CX = 1 T.update(303) run()'); ok(E("PUT") == "StartEvent" and E("T.q == nil"), "there: I sit down in my own game")
L.execute('T.past, T.sync, PUT = nil, nil, nil KEY = {} R.st = "StartEvent"'); ok(E("step(504)") == "sat" and E("T.q == nil"), "I sit by myself: nothing more is done to my TV")
print("ALL OK" if not bad else f"{bad} WRONG"); raise SystemExit(bad)
