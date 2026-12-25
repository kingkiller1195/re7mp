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
L.execute('V = CFG.vsync function film(on, t) NOW = t PLAYING = on V.at = -100 V.update(t) end')
L.execute('film(true, 1) V.receive("v|on") C, H = video(0) NOW = 2 V.before_update({ nil, C })')
ok(E("C.IsMovieCancel == false and H.r == 1 and SENT[#SENT] == 'v|skip'"), "my yes alone: the film goes on, the other player is told")
L.execute('V.draw(2)'); ok("Waiting for Bo" in E("TEXT"), "I read that I wait for them")
L.execute('V.receive("v|skip") V.before_update({ nil, C })'); ok(E("C.IsMovieCancel"), "both said yes: skipped by the game's own switch")
L.execute('film(false, 5) film(true, 6) C, H = video(1) V.before_update({ nil, C })'); ok(E("not C.IsMovieCancel and V.my_vote == nil"), "a no is no vote, and the next film starts without votes")
L.execute('V.receive("v|skip") V.draw(6)'); ok("wants to skip" in E("TEXT") and E("not C.IsMovieCancel"), "their yes alone: I am asked, my film goes on")
L.execute('film(false, 8) V.receive("v|off|3") film(true, 9) C, H = video(0) V.before_update({ nil, C })'); ok(E("H.r == 0 and not C.IsMovieCancel"), "nobody else has a film: the game's own skip is left alone")
L.execute('film(false, 20) film(true, 21) V.receive("v|on") C, H = video(0) V.before_update({ nil, C }) V.receive("v|off|2") V.before_update({ nil, C })'); ok(E("C.IsMovieCancel"), "I voted, their film ended: mine is skipped")
L.execute('''T = CFG.tvask IB = { call = function(_, m) if m == "get_Enabled" then return true end PRESSED = m end }
R = { st = "Wait", go = { call = function(_, m) if m == "getComponent(System.Type)" then return IB end return { call = function(_, n) return n == "get_Position" and { x = CX or 1, y = 0, z = 0 } or nil end } end } }
function step(t) NOW = t return T.step("tv", R, S, t) end  function run() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end S = { at = 0 }''')
ok(E("step(100)") == "wait" and E("step(114)") == "wait" and E("step(116)") is None, "no answer in 15 s: it runs here on the other player's body")
L.execute('step(200) T.update(200) KEY[2] = true T.update(201)'); ok(E("step(201)") is None and E("PRESSED") is None, "N: the same at once, nobody is moved")
L.execute('KEY = {} CX = 9 step(300) T.update(300) KEY[1] = true T.update(301) TP = 0'); ok(E("step(301)") == "wait" and E("TP") == 1, "Y from far away: brought to the chair first")
L.execute('CX = 1 step(303) run()'); ok("setInteract" in str(E("PRESSED")), "there: the chair is pressed for me")
L.execute('R.st = "StartEvent"'); ok(E("step(304)") == "sat" and E("T.q == nil"), "I sit: nothing more is done to my TV")
L.execute('KEY = {} R.st = "Wait" step(400) T.update(400) KEY[1] = true T.update(401) step(401)'); ok(E("step(414)") is None, "a chair that does not take the press: it runs here anyway")
print("ALL OK" if not bad else f"{bad} WRONG"); raise SystemExit(bad)
