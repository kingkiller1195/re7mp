"""13.9999: greenhouse Marguerite, run outside the game: her death action ordered when it does not begin, her ambush for the nearer player.   py -3.12 tools/lua_1399b_marg.py"""
import lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(v, t):
    global bad
    print("ok   " if v else "WRONG", t); bad += 0 if v else 1
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
L.execute('''NOTES = {} enemy_note = function(t) NOTES[#NOTES + 1] = t end
ValueType = { new = function() local c = {} function c:set_field(k, v) self[k] = v end return c end }  sdk = { find_type_definition = function() end }
CFG = { marg = { jobs = {} }, mold = { items = function(x) return x end }, ids = { family = function(n) return n:sub(1, 6):lower() end } }
ACT, ENDED = 5, 0
CC = { get_field = function(_, k) return { call = function() return 30 end } end, call = function(_, m, code) if m == "get_currentActionNo" then if ACT == nil then error("none") end return ACT
  elseif m == "get_currentAction" then return { set_field = function() ENDED = ENDED + 1 end } else ORDER = code.No .. "/" .. code.Type if ENDED > 0 then ACT = code.No end end end }
enemy = { grab_cc = function() return CC end, die_here = { lines = {}, n = {} } }
ROOT = { name = "Em3600", go = { call = function(_, m) if m == "get_Components" then return {} end return true end } }
function run() for _, f in ipairs(CFG.marg.jobs) do f() end CFG.marg.jobs = {} end''')
L.execute(cut("enemy.die_here.DEAD_NO", "-- true = nothing else may touch this body now"))
L.execute('D = enemy.die_here R = { died = 100 } function go(a, b) for i = a, b do D.after(ROOT, R, 100 + i / 10) run() end end go(0, 9)'); ok(E("ORDER == nil and #NOTES == 0"), "the first second is the game's own")
L.execute('go(10, 14)'); ok(E("ORDER == '17/0' and ENDED == 0"), "then the death action is ordered")
L.execute('go(15, 30)'); ok(E("ENDED == 1 and ACT == 17 and D.n.began == 1"), "what will not end is ended, then it runs, and nothing more is ordered")
L.execute('ACT, ORDER, R = 17, nil, { died = 100 } go(0, 90)'); ok(E("ORDER == nil and D.n.began == 2"), "begun by itself: never ordered")
L.execute('ACT, ORDER, R = nil, nil, { died = 100 } CC.call = function() error("x") end go(0, 90)'); ok(E("D.n.never == 1 and #NOTES >= 4"), "never begun: given up with a line")
L.execute('ORDER, R = nil, { died = 100 } ROOT.name = "Em3100" go(0, 90)'); ok(E("ORDER == nil and D.n.never == 1"), "the old house's is left alone")
L.execute('''local function obj(a) return { get_address = function() return a end } end  ME, STAND, HOLE = obj(1), obj(2), obj(3)  player_object = function() return ME end
A = { forced = {}, mp = { goal = {}, obj = {} }, target_go = function() return STAND end, note = function() end, go = STAND }  state = { role = "host" }
MODE = 2 TH = { get_field = function() return MODE end, get_address = function() return 9 end }  CFG.tgt = { think_of = function() return TH end }
AT = { t = ME, call = function(self, m, v) if m == "get_TargetObj" then return self.t end self.t = v end }  EV = { get_field = function(_, k) return k == "MyThink" and TH or AT end }''')
L.execute(cut("A.amb = { MODE", "function A.amb.install()"))
L.execute('G = { name = "Em3600" }')
ok(E("A.amb.want(G, 'them', 3, 11) == 'me' and A.amb.want(G, 'me', 11, 3) == 'them' and A.amb.want(G, 'them', 3, 3.5) == 'them'"), "in her hole: the nearer one, no flicker")
ok(E("A.amb.want({ name = 'Em3100' }, 'them', 3, 11) == nil"), "only the greenhouse's")
L.execute('A.forced[9] = true A.amb.look(EV)'); ok(E("AT.t == STAND"), "she waits for the joiner: the range is measured to the joiner")
L.execute('A.forced[9] = nil A.amb.look(EV)'); ok(E("AT.t == ME"), "and back to the host")
L.execute('AT.t = HOLE A.amb.look(EV)'); ok(E("AT.t == HOLE"), "a place of hers is left alone")
L.execute('AT.t, MODE = STAND, 0 A.amb.look(EV)'); ok(E("AT.t == STAND and A.amb.want(G, 'them', 3, 11) == nil"), "out of the hole: nothing of this")
L.execute('''pstat = {} GOT = 0 state.local_pos = { x = 100, y = 0, z = 0 }
VAL, BATTLE = 0, false  WANT = { get_field = function() return VAL end, set_field = function(_, _, v) VAL = v end }
PAR = { MoveDesireAdd = 50, MoveDesireSub = 10, MoveDesireAddRadius = 5, MoveDesireRadius = 5 } PAR.get_field = function(_, k) return PAR[k] end
XF = { call = function() return { x = 0, y = 0, z = 0 } end }
TH2 = { get_address = function() return 5 end, get_field = function() return WANT end, call = function(_, m) if m == "get_CurrentDirective" then return { get_field = function() return PAR end } elseif m == "get_isBattle" then return BATTLE
  elseif m == "set_isBattle" then BATTLE = true else return { call = function() return XF end } end end }
GOAL = { call = function() return TH2 end }''')
L.execute(cut("A.desire = { LOOK_S", "function A.desire.install()"))
L.execute('A.desire.others = { { pos = { x = 3, y = 0, z = 0 } } } function turns(a, b, kind) for i = a, b do A.desire.others_at = i / 60 VAL = math.max(0, VAL - 10 / 60) A.desire.after(GOAL, kind, i / 60) end end')
L.execute('turns(1, 60, "Em5400")'); ok(45 < E("VAL") < 51, "beside the joiner alone it rises as beside the host")
L.execute('turns(61, 125, "Em5520")'); ok(E("VAL == 100 and BATTLE and A.desire.n.full == 1"), "full: it goes, a swarm fights")
L.execute('VAL = 0 turns(126, 127, "Em5400")'); ok(E("VAL") < 3, "begun anew by the game: from nothing again")
L.execute('state.local_pos.x = 1 VAL = 30 turns(150, 170, "Em5400")'); ok(E("VAL") < 30, "the host in reach: the game's own turn only")
L.execute('state.local_pos.x = 100 A.desire.others[1].pos.x = 40 VAL = 30 turns(200, 260, "Em5400")'); ok(E("VAL") < 30, "nobody in reach: it calms down")
L.execute('HIT = { MSG = 1, R = { n = { sent = 0 } } } SENT, SUM = {}, 0 net_send = function(_, t) SENT[#SENT + 1] = t SUM = SUM + tonumber(t:match("^r|[%w_]+|(%d+)|")) end')
L.execute(cut("HIT.R.BATCH_S, HIT.R.bag", "function HIT.rec_read(name, dc, d, now)"))
L.execute('HIT.R.give("Em3600", 45, 1, 2, 3, 4, 0, 10, false)'); ok(E("#SENT == 1 and SENT[1] == 'r|Em3600|45|1.00|2.00|3.00|4|0'"), "a shot goes at once")
L.execute('SENT, SUM = {}, 0 for i = 1, 60 do local t = 20 + i / 20 HIT.R.give("Em3600", i % 2 == 0 and 14.5 or 3, 1, 2, 3, -1, -1, t, false) HIT.R.flush(t) end HIT.R.flush(24)')
ok(E("#SENT") <= 22 and abs(E("SUM") - 525) <= 12, "a flame for 3 s: %d messages, nothing lost (%d of 525)" % (E("#SENT"), E("SUM")))
L.execute('SENT = {} HIT.R.give("Em5400_a", 5, 1, 2, 3, -1, -1, 30, false) HIT.R.give("Em5400_a", 5, 1, 2, 3, -1, -1, 30.05, true)'); ok(E("#SENT == 2"), "the killing one does not wait")
L.execute('HIT.R.flush(50)'); ok(E("next(HIT.R.bag) == nil"), "nothing is kept for good")
print("all fine" if not bad else f"{bad} wrong"); raise SystemExit(1 if bad else 0)
