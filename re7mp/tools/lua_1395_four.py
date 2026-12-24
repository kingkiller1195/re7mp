# Checks of 13.95 (Banned Footage and enemy holds with three or four players, burning Jack's last walk): py -3.12 tools/lua_1395_four.py (needs lupa). Stand-ins only: nothing of this was run in a game.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute("""NOW = 0 os.clock = function() return NOW end SENT = {} HEAR = nil net_send = function(k, t) SENT[#SENT + 1] = t end net_on = function(_, f) HEAR = f end say = function() end set_message = function() end
state = { remote_name = "Ann", role = "host", local_pos = { x = 0, y = 0, z = 0 } } peer_present = function() return true end CH = 31
CFG = { DEFAULT_NAME = "they", busy = { busy = false }, menu = { open = false }, story = { my_chapter = function() return CH end }, team = { me = "Me", list = { {}, {} } }, mp = { peers = { [3] = { name = "Bo|b", target = { x = 5, y = 1.6, z = 0 } } } }, marg = { jobs = {} }, mold = { items = function(x) return x end } }""")
L.execute(cut("function CFG.mp.lobby4()", "function CFG.mp.others_up()"))
r = cut("CFG.mp.ROUTES = {", "\nlocal function flush_messages")
def route(n): i = r.index("    " + n + " = {"); return [int(x) for x in r[r.index("{", i) + 1:r.index("}", i)].replace(" ", "").split(",")]
ok(all(k in route("live") for k in (76, 77, 79, 80)) and 78 in route("all") and 18 in route("all"), "Banned Footage and the host's story steps are on the list for players 3 and 4")
ok(E('CFG.mp.word("Bo|b") == "Bo b" and CFG.mp.sign() == "|Me"'), "names in messages: no bar in them")
# loading
L.execute(cut("CFG.together = { on = true", "\nfunction CFG.busy.report()") + "T = CFG.together function wait(t) NOW = t T.wait_at, T.wait_ch, T.wait_both = T.wait_at or t, 31, nil return T.why(t) end")
ok(E('(function() NOW = 1 HEAR("0|31|Ann") HEAR("1|31|Bo") return wait(2) == "Bo is still loading" end)()'), "loading: Ann is in, Bo is not: I wait for Bo")
ok(E('(function() NOW = 3 HEAR("0|31|Ann") return wait(4) ~= nil end)()'), "... also after Ann says so again")
ok(E('(function() NOW = 5 HEAR("0|31|Bo") return wait(6) == nil end)()'), "all are in: I go on")
ok(E('(function() CFG.busy.busy = true SENT = {} T.tick(10) CFG.busy.busy = false return SENT[1] == "1|31|Me" end)()'), "mine carries my name")
# Bedroom
L.execute("CFG.story.SCENE_RULES = {} sdk = { find_type_definition = function() return nil end, to_int64 = function(v) return v end }" + cut("CFG.bedroom = { on = true", "\n-- (13.94, 24 Dec, the owner: \"I also want the scrap"))
L.execute("B = CFG.bedroom function n(t) local k = {} for i in pairs(B.faults(t)) do k[#k + 1] = i end table.sort(k) return table.concat(k, ',') end")
ok(E('(function() NOW = 100 HEAR("n|2;3|Ann") HEAR("n|5|Bo") return n(101) == "2,3,5" end)()'), "Bedroom: what Ann and Bo left out of place counts together")
ok(E('(function() HEAR("n||Ann") return n(102) == "5" and n(107) == "" end)()'), "Ann puts hers back; words that are old do not count")
ok(E('(function() NOW = 110 HEAR("n|4") return n(111) == "4" end)()'), "with two players, no name, as before")
ok(E('(function() SENT = {} B.found_at = 120 B.tell_failed(120) B.found_at = 121 B.tell_failed(121) return #SENT == 1 and SENT[1] == "f|1" end)()'), "a failed look is told, once a visit")
ok(E('(function() NOW = 200 HEAR("f|1") SENT = {} B.found_at = 201 B.tell_failed(201) return B.failed_at == 200 and #SENT == 0 end)()'), "one that failed because theirs did is not told back")
# whose Marguerite she is on the joiner's side
L.execute("""CH = 29 CFG.story.running_here = {} UP = false R = { name = "Em3101", go = { call = function() return UP end } } HIS = { alive = true } function own(t, e) return B.own(R, t, e) end
W = CFG.bedroom.may_wake""")
ok(E('own(1000, nil) and own(1001, { alive = true, inactive = true })'), "she is away: my game has her")
ok(E('(function() UP = true return own(1010, HIS) and own(1020, HIS) end)()'), "she is up in both, no scene yet: still mine (no hand-over before her scene)")
ok(E('(function() UP = false return own(1030, HIS) and own(1032, HIS) and not W("Em3101", "a cutscene is playing", 1032) end)()'), "his is up, mine is off: she gets 3 s")
ok(E('(function() local a = own(1033.1, HIS) UP = true return a == false and own(1034, HIS) == false and W("Em3101", "a cutscene is playing", 1034) and not W("Em3101", "loading", 1034) end)()'), "then mine follows his, and is woken, until ...")
ok(E('(function() return own(1040, { alive = true, inactive = true }) and own(1041, HIS) and not W("Em3101", "x", 1041) end)()'), "... his has gone")
# holds
L.execute("""enemy = { hit = { MSG = 9 }, GRAB_KINDS = { CommonKnee = 2 }, grabber = function() return {} end } BODY = {} OBJ3 = {}
A = { mp = { obj = { [3] = { go = OBJ3 } } }, target_go = function() return BODY end } CFG.aim = A CFG.tgt = { positions = function() return nil, { x = 1, y = 1.6, z = 1 } end }""")
L.execute(cut("A.rg = { on = true", "\nfunction A.rg.reach("))
ok(E('A.rg.takes("Em3000", { slot = 3 }, "CommonKnee_EM:Knee") and A.rg.takes("Em3000", {}, "CommonKnee_EM:Knee") and not A.rg.takes("Em3000", { slot = 4 }, "CommonKnee_EM:Knee")'), "a hold on player 3 is real; on a player who is not here it is not")
ok(E('A.rg.body({ slot = 3 }) == OBJ3 and A.rg.body({}) == BODY'), "... at their own object, the first joiner's at the body")
ok(E('(function() SENT = {} A.rg.tell("Em3000", "CommonKnee_EM:Knee", { slot = 3 }) A.rg.tell("Em3000", "CommonKnee_EM:Knee", {}) return SENT[1] == "G|Bo b|Em3000|5.00|0.00|CommonKnee_EM:Knee" and SENT[2] == "g|Em3000|1.00|1.00|CommonKnee_EM:Knee" end)()'), "... told by name; the first joiner's as before")
ok(E('(function() A.rg.SLOTS = false local r = not A.rg.takes("Em3000", { slot = 3 }, "CommonKnee_EM:Knee") and A.rg.takes("Em3000", {}, "CommonKnee_EM:Knee") A.rg.SLOTS = true return r end)()'), "the switch: off = as before 13.95")
# burning Jack
L.execute("""HELD, ST, ORD, pstat, CFG.dw = false, "Exec", 0, {}, {} enemy.GRAPPLE_NO = 19 ValueType = { new = function() return { set_field = function(s, k, v) s[k] = v end } end } player_object = function() return "me" end
sdk.typeof = function(t) return t end sdk.find_type_definition = function() return { get_field = function() return { get_data = function() return 12 end } end } end
CC = { call = function(_, m, c, who) if m == "get_currentAction" then return nil end ORD = ORD + 1 LAST = c.No .. "/" .. c.Type .. "/" .. who end }
JACK = { call = function(_, m, t) if m == "get_Name" then return "Em3000" end if t == "app.Em3000Grapple" then return { call = function() return HELD end } end return { get_field = function() return CC end } end }
S = { claim = { by = "me" }, car = { comp = { get_field = function() return JACK end } }, fsm_state = function() return ST end, note = function() end }""")
L.execute(cut("S.burn = { ASK_S", "\nfunction S.frame(now, dt)") + "function run(a, b) for t = a, b, 0.25 do S.burn.tick(t) for _, j in ipairs(CFG.marg.jobs) do j() end CFG.marg.jobs = {} end end")
ok(E('(function() run(290, 300) ST = "Final" run(300, 307.5) return ORD == 0 end)()'), "burning Jack: 7.5 s to walk up by himself")
ok(E('(function() run(307.75, 309) return ORD == 1 and LAST == "19/12/me" end)()'), "8 s and he holds nobody: his last hold is ordered on me, once")
ok(E('(function() HELD = true run(309, 320) HELD = false run(320, 340) return ORD == 1 end)()'), "he has me: nothing more, also when it is over")
ok(E('(function() ST = "Exec" run(400, 401) ST = "Final" pstat.downed = true run(401, 412) ST = "AfterExplosion" S.claim = nil pstat.downed = false run(412, 413) return ORD == 2 end)()'), "I was down: after the explosion")
ok(E('(function() run(413, 480) return ORD == 4 end)()'), "three times at most")
ok(E('(function() ST = "Exec" run(500, 501) ST, S.claim = "Final", { by = "peer" } run(501, 520) return ORD == 4 end)()'), "not in the game that only watches")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
