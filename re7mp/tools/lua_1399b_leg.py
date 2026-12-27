# 13.9999: whose leg scene it is (CFG.legv), the real block out of lua/re7mp.lua with a made-up game around it. py -3.12 tools/lua_1399b_leg.py
import os, lupa
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lua", "re7mp.lua"), encoding="utf8").read()
a = src.index("CFG.legv = { on = true"); b = src.index("net_on(LV.MSG", a); b = src.index("\nend\n", b) + 5
grab = src[src.index("function enemy.grab_run(root"):]; grab = grab[:grab.index("\nend\n") + 5]
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("""
CFG, enemy, state, sent, pstat, comps = {}, {}, { role = "host", local_pos = { x = 0, y = 0, z = 0 } }, {}, { remote = { downed = false, at = 0 } }, { { on = true } }
clock = 0  os.clock = function() return clock end
function say() end  function peer_present() return present ~= false end  function read_motion() return 0, 5, 12.5 end
function net_send(k, p) sent[#sent + 1] = p end  function net_on(k, f) hear = f end
tracer = { crumb = function() end }
flags = {}
sdk = { find_type_definition = function() return { get_field = function() return { get_data = function() return 10 end } end } end }
function scene_object() return { call = function() return nil end } end
jackpos = { x = 6, y = 0, z = 0 }
local xf = { call = function(_, m) return jackpos end }
go = { call = function(_, m) if m == "get_Transform" then return xf end return true end, get_address = function() return 1 end }
R = { name = "Em3000_n1", go = go, xf = xf }
enemy.roots, enemy.local_roots = { R }, { R }
enemy.hold, enemy.hit = { at = {} }, { MSG = 1 }
enemy.drive_off = function() return { { call = function(_, m, v) ai = v end } } end
enemy.grab_net = { start = function() end }  enemy.ordered_grabs = { began = 0 }
enemy.grabber = function() return {} end  enemy.base = function() return "em3000" end
enemy.grab_part = function() return { call = function(_, m) return grappling end } end
enemy.grab_cc = function() return { call = function() return 1 end } end
enemy.read_grab = function() return grappling and "Chapter3Battle1CutLeg_EM:CutLeg" or nil end
enemy.order_grab = function() end  enemy.hold.tell = function() end  function enemy_note() end
rp = { x = 0, y = 0, z = 0 }
CFG = { mp = { lobby4 = function() return false end }, dw = { remote_dead = function() return false end }, busy = {}, legcut = { mine = 0 },
  miawalk = { flag = function(n) return flags[n] end }, guard = { why = function() return cut end }, aim = { pick = { Em3000_n1 = { who = "them" } } }, marg = { jobs = {} },
  tgt = { positions = function() return state.local_pos, rp end, roots = function() return enemy.roots end, dist2d = function(p, x, z) return math.sqrt((p.x - x) ^ 2 + (p.z - z) ^ 2) end },
  gsync = { state = function() return fsm end, put = function(_, s) fsm = s end },
  eanim = { recs = {}, step = function(n, d, e) stepped = e end, release = function() released = true end },
  sflags = { vars = { c03_1_JackCutLegStart = {}, c03_1_JackCutLegEnd = {} }, write_true = function(e, n) flags[n] = true return true end } }
""")
L.execute(src[a:b]); L.execute(grab)
L.execute("""
LV = CFG.legv
enemy.clear_orders = function() end -- (13.99998)
local n = 0
function ok(c, what) n = n + 1 if not c then error("FAILED: " .. what) end end
local function run(s, f) for _ = 1, s * 20 do clock = clock + 0.05 if f then f() end LV.update(clock) end end
local function set_off() fsm = "Interact" sent = {} return LV.heard("k", { fsm = 1 }, { { from = "Interact", to = "StateEnd" } }, clock) end
-- the whole way
ok(set_off() == false and fsm == "StateEnd" and LV.on_name("Em3000_n1") and #sent == 0, "taken over, my own order is not given")
run(1) ok(#sent == 0, "not asked while he is far")
jackpos.x = 2 run(0.2) ok(sent[1] == "v|Em3000_n1", "asked beside them")
hear("n|Em3000_n1|a cutscene or a load") run(2) ok(#sent == 2, "asked again after a no")
hear("b|Em3000_n1") hear("c|Em3000_n1|Chapter3Battle1CutLeg_EM:CutLeg|0|10|33.5") run(0.2, function() LV.last = clock end)
ok(LV.holds("Em3000_n1") and stepped.grab == "Chapter3Battle1CutLeg_EM:CutLeg" and stepped.frame == 33.5, "shown")
hear("o|Em3000_n1|over") ok(LV.st == nil and ai == true and released, "his AI is back when it is over")
-- the ways out
local function held() jackpos.x = 2 ai, released = nil, nil set_off() run(0.2) hear("b|Em3000_n1") ok(LV.st == "held", "held") end
clock = clock + 2 held() run(3) ok(LV.st == nil and ai == true, "silence")
hear("c|Em3000_n1|-|0|1|0") ok(LV.st == "held", "taken again when they are heard again") hear("o|Em3000_n1|over")
clock = clock + 2 held() present = false run(0.2) ok(LV.st == nil and ai == true, "gone") present = nil
clock = clock + 2 held() CFG.busy.busy = true run(0.2) ok(LV.st == nil and ai == nil, "a load: his old body is not touched") CFG.busy.busy = nil
jackpos.x = 9 set_off() run(26) ok(LV.st == nil, "never reached them")
set_off() pstat.remote = { downed = true, at = clock } run(0.2) ok(LV.st == nil, "down") pstat.remote = { at = 0 }
set_off() flags.c03_1_Main_GoDownUnderFloor = true run(0.2) ok(LV.st == nil, "under the floor") flags = {}
ok(LV.heard("k", { fsm = 1 }, { { from = "Interact", to = "StateEnd" } }, clock) == nil, "a script of mine at its end: the old way")
-- the joiner
state.role = "join" sent = {} jackpos.x = 1
cut = "a cutscene" hear("v|Em3000_n1") ok(sent[1]:sub(1, 2) == "n|" and not enemy.grab_local, "not in a cutscene") cut = nil
sent = {} hear("v|Em3000_n1") local GL = enemy.grab_local ok(GL and GL.leg, "mine")
grappling = false for _ = 1, 80 do clock = clock + 0.05 enemy.grab_run(R, GL, clock) end ok(sent[1]:sub(1, 2) == "n|" and GL.untilt <= clock, "did not begin: given back")
enemy.grab_local, sent = nil, {} hear("v|Em3000_n1") GL = enemy.grab_local grappling = true
for _ = 1, 20 * 60 do clock = clock + 0.05 enemy.grab_run(R, GL, clock) LV.update(clock) end
ok(sent[1] == "b|Em3000_n1" and sent[2]:find("CutLeg_EM:CutLeg|0|5|12.5", 1, true) and GL.untilt > clock, "a minute long and still his") ok(flags.c03_1_JackCutLegStart, "the flag")
CFG.legcut.mine = 1 ok(LV.deadly(), "a death now is an execution")
grappling = false CFG.legcut.mine = 2 for _ = 1, 100 do clock = clock + 0.05 enemy.grab_run(R, GL, clock) LV.update(clock) end
ok(sent[#sent] == "o|Em3000_n1|over" and GL.over and flags.c03_1_JackCutLegEnd and not LV.deadly(), "over")
print("ok", n, "checks")
""")
