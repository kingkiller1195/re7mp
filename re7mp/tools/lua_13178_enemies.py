# 13.178: one hold at a time, the last blow in a hold, a living Molded's head, the fall of one that died here first, a prop that fell through the floor.
# Outside the game, with stand-ins (type, method and field names from the dump). Run: py -3.12 tools/lua_13178_enemies.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += c is not True; print("ok   " if c is True else "FAIL ", what)
# --- holds
L = LuaRuntime(); L.execute('''NOW, JOBS, HOOK, HOLDS = 100, {}, {}, {} os = { clock = function() return NOW end } state = { role = "host", local_pos = { x = 0, y = 0, z = 0 } }
 local function obj(a) return { get_address = function() return a end } end ME, BODY = obj(1), obj(2) function player_object() return ME end
 function mold(n, a) local g = { held = false, target = nil } g.call = function(_, m) if m == "get_isGrapple" then return g.held elseif m == "endGrapple" then g.held = false end end g.get_field = function(_, f) assert(f == "TargetObj") return g.target end
  local go = { g = g, call = function(_, m) if m == "get_Valid" then return true end end, get_address = function() return a end } return { name = n, go = go } end
 sdk = { hook = function(m, pre, post) HOOK[m] = { pre, post } end, find_type_definition = function(t) return { get_method = function(_, m) return t .. "." .. m end } end, to_ptr = function(v) return v end,
  to_managed_object = function(o) return { call = function(_, m) assert(m == "get_GameObject") return o.go end } end }
 enemy = { roots = {}, grabber = function(n) return n:match("^Em4[012]00") and {} or nil end, grab_part = function(go) return go.g end }
 CFG = { busy = {}, marg = { jobs = JOBS }, molded = { copies = {} } } A = { rg = { n = { errors = 0 }, MOLD_MOST_S = 15 } }
 function hit(e) local h = HOOK["app.Em4000StrikeController.isTransitionToGrapple"] h[1]({ 0, e }) return h[2](1) end function jobs() while #JOBS > 0 do table.remove(JOBS, 1)() end end''')
L.execute(cut("A.rg.ONE_S = 0.2", "\nfunction A.rg.fill_install()")); L.execute("A.rg.strike_install()")
ok(L.eval("A.rg.n.strike_hooks == 3 and HOOK['app.Em4100StrikeController.isTransitionToGrapple'] ~= nil and HOOK['app.Em4200StrikeController.isTransitionToGrapple'] ~= nil"), "the three Molded are asked")
L.execute("a, b = mold('Em4000_a', 11), mold('Em4000_b', 12) enemy.roots = { a, b }"); ok(L.eval("hit(b) == 1"), "nobody is held: a blow becomes a hold as in the game")
L.execute("A.grab_watch = { Em4000_a = { real = true, since = NOW - 2, root = a } }"); ok(L.eval("hit(b) == 0 and A.rg.n.one_at_a_time == 1"), "the joiner is held: the next one's blow on the host stays a blow")
L.execute("A.grab_watch.Em4000_a.let_go = true"); ok(L.eval("hit(b) == 1"), "let go of: as before")
L.execute("A.grab_watch = { Em4000_a = { real = true, since = NOW - 20, root = a } }"); ok(L.eval("hit(b) == 1"), "a hold that hangs does not guard the host for ever")
L.execute("A.grab_watch = { Em3000 = { real = true, since = NOW } }"); ok(L.eval("hit(b) == 1"), "Jack's holds are his own")
L.execute("a.go.g.held, a.go.g.target = true, BODY"); ok(L.eval("A.rg.i_am_held(NOW) == false"), "it holds the stand-in: I am free")
L.execute("NOW = NOW + 1 a.go.g.target = ME"); ok(L.eval("A.rg.i_am_held(NOW) == true"), "it holds me"); L.execute("NOW = NOW + 1 CFG.busy.busy = true"); ok(L.eval("A.rg.i_am_held(NOW) == false"), "a load: nothing is asked"); L.execute("CFG.busy.busy = nil")
ok("if B.reach and not pk.reach_done and R.i_am_held(now) then" in cut("function A.rg.marg_reach", "\nfunction A.rg.went_on"), "no hold on the joiner is ordered then")
L.execute("NOW = NOW + 1 A.rg.last_blow(a) jobs()"); ok(L.eval("a.go.g.held == false and A.rg.blow.Em4000_a == NOW and A.rg.n.shot_free == 1"), "shot dead by the friend while it holds me: it lets go")
L.execute("a.go.g.held = true A.rg.last_blow({ name = 'Em3000', go = a.go }) A.rg.last_blow(a) jobs()"); ok(L.eval("a.go.g.held == true and A.rg.n.errors == 0"), "Jack never; the same one once a second at most")
L.execute("state.role = 'join' CFG.molded.copies = { Em4000_a = { addr = 11 } }"); ok(L.eval("hit(a) == 0 and hit(b) == 1 and A.rg.n.copy_no_hold == 1"), "joiner: a copy does not begin a hold by itself, one my game runs may")
L.execute("enemy.grab_local = { name = 'Em4000_a' }"); ok(L.eval("hit(a) == 1"), "the one the host told of may")
ok("pcall(CFG.aim.rg.last_blow, e)" in cut("function HIT.apply", "\nfunction ") and "pcall(enemy.hold.tell, c.root, GL, now)" in cut("function CFG.molded.grab_step", "\n-- (13.99996"), "the blow and the place are wired")
# --- told, but it stands far off here
L = LuaRuntime(); L.execute('''SENT = {} os = { clock = function() return 5 end } function net_send(_, m) SENT[#SENT + 1] = m end function enemy_note() end state = { role = "join", local_pos = { x = 0, y = 0, z = 0 } } PX = 2
 local c = { xf = { call = function() return { x = PX, y = 0, z = 0 } end } } CFG = { molded = { copies = { Em4000_a = c } }, mp = { hears_partner = function() return true end }, eanim = { LOCAL_GRAB_S = 8 } } enemy = { hit = { MSG = 9 }, ordered_grabs = { told = 0, refused = 0 }, grab_net = { start = function() end } }''')
L.execute(cut("function enemy.grab_told(", "\nfunction enemy.order_grab"))
L.execute("enemy.grab_told('Em4000_a|0.00|0.00|MoldMount_EM')"); ok(L.eval("enemy.grab_local ~= nil and #SENT == 0"), "beside me: held")
L.execute("enemy.grab_local, PX = nil, 9 enemy.grab_told('Em4000_a|0.00|0.00|MoldMount_EM')"); ok(L.eval("enemy.grab_local == nil and SENT[1] == 'o|Em4000_a'"), "9 m away here: refused, and the host is told")
# --- the last point
L = LuaRuntime(); L.execute('''NOW, SELF, LEAVES = 0, 0, true function say() end state = { role = "host" } function peer_present() return true end function read_health(e) return e.hp end function enemy_is_dead(e) return e.hp <= 0 end JOBS = {}
 A1 = { name = "Em4000_a", hp = 1, dmg_comp = { call = function() return 900 end } } A1.go = { call = function() return true end } sdk = { find_type_definition = function() return { get_field = function() return { get_data = function() return 1 end } end } end }
 enemy = { roots = { A1 }, hit = { apply = function(e) if not LEAVES then e.hp = 0 end return true, "x" end } }
 CFG = { busy = {}, marg = { jobs = JOBS }, aim = { rg = { blow = {} } }, mold = { molded = function() return true end }, molded = { find_comp = function() return { call = function(_, m) assert(m == "selfDie") SELF = SELF + 1 A1.hp = 0 end } end } }
 function go(t) for _ = 1, t * 2 do NOW = NOW + 0.5 CFG.last_point.tick(NOW) while #JOBS > 0 do table.remove(JOBS, 1)() end end end''')
L.execute(cut("CFG.last_point = { on = true", "\n-- (13.122, 29 Dec, docs/ENDLESS.md"))
L.execute("go(3)"); s = L.eval("SELF"); L.execute("go(4)"); ok(s == 0 and L.eval("SELF == 1 and A1.hp == 0"), "the game leaves it 1 health twice: its own selfDie")
L.execute("A1.hp, LEAVES = 1, false CFG.aim.rg.blow.Em4000_a = NOW go(1)"); ok(L.eval("A1.hp == 0"), "shot dead in a hold: ended at once, not after 1.5 s")
# --- the head
L = LuaRuntime(); L.execute('''SENT, DEAD, DONE, mask = {}, false, {}, 0 function net_send(_, m) SENT[#SENT + 1] = m end function note() end function event() end function parts_text(m) return tostring(m) end function dead_body() return DEAD end CFG = {}
 L = { MSG = 22, recs = {}, pending = {}, SYNC_PARTS = { 0, 1, 2, 3, 4 }, SYNC_MASK = 31, DEAD_LOOK_S = 5, DEAD_TELL_S = 1.2, ANNOUNCE_S = 10, PENDING_S = 30, n = { bodies_seen = 0, read_ok = 0, read_none = 0, sent = 0, resent = 0, not_quiet = 0, pending_gave_up = 0 },
  read_body = function(r) r.mesh = true return mask, {}, "mesh parts" end, verify = function() end, apply_step = function(r, c, p) DONE[p] = true mask = mask | 1 << p end, mesh_apply_step = function(r, c, p) DONE[p] = true end }
 C = { name = "Em4100_e70df8dd17a3", rec = { go = { get_address = function() return 1 end } } }''')
L.execute(cut("function L.head_lives(", "\n-- BOTH players, every frame while enemy sync"))
L.execute("L.look(C, 1) mask = 1 L.look(C, 1.5) L.look(C, 13)"); ok(L.eval("#SENT") == 0, "a living crawler without its parts (taken away as fallen): no head is told, not later either")
L.execute("mask = 3 L.look(C, 14)"); ok(L.eval("SENT[1]") == "l|Em4100_e70df8dd17a3|2", "a living one's arm is told")
L.execute("DEAD = true L.look(C, 15)"); ok(L.eval("SENT[2]") == "l|Em4100_e70df8dd17a3|3", "dead: the head as well")
L.execute("SENT, DEAD, mask, L.recs, L.pending = {}, false, 0, {}, { Em4100_e70df8dd17a3 = { mask = 5, at = 20 } } L.look(C, 20) L.look(C, 21)"); ok(L.eval("DONE[2] == true and DONE[0] == nil and L.pending.Em4100_e70df8dd17a3 ~= nil"), "told by an older build: the arm goes, the head waits")
L.execute("DEAD = true L.look(C, 22)"); ok(L.eval("DONE[0] == true"), "and goes when this one is dead too")
# --- the fall
L = LuaRuntime(); L.execute('''T, played, LAY = 100, {}, { b = 30, m = 1010, f = 5 } GO = { call = function() return { call = function() return { call = function(_, m) return m == "get_MotionBankID" and LAY.b or LAY.m end } end } end } sdk = { typeof = function(t) return t end }
 CFG = { door = { get = function(o, m) if m == "getLayer" then return LAY elseif m == "get_MotionBankID" then return LAY.b elseif m == "get_MotionID" then return LAY.m else return LAY.f end end, try = function() end }, mold = { molded = function() return true end },
  eanim = { EMPTY = 65535, FPS = 60, motion_of = function() return {} end, has_clip = function() return true end, play = function(l, b, m) l.b, l.m = b, m played[#played + 1] = b .. "/" .. m return true end }, molded = { n = {}, copies = {}, corpses = {}, is_there = function() return true end } }
 function run(b, m) LAY.b, LAY.m, played = b, m, {} CFG.molded.corpses = { Em4000_a = { c = { go = GO, xf = {}, dead_here = true }, at = T } } for _ = 1, 8 do enemy = { remote = { Em4000_a = { alive = false, bank = 10, motion = 3503, frame = 9, frame_at = T } } } CFG.molded.same_fall(T) T = T + 0.2 end return #played end''')
L.execute(cut("CFG.molded.FALL = {", "\nfunction CFG.molded.dying_tick(now)"))
ok(L.eval("run(30, 1010) == 1 and played[1] == '10/3503' and CFG.molded.n.stood_dead == 1"), "killed here first and standing in its last clip: falls as the host's does")
ok(L.eval("run(40, 8220) == 0 and run(10, 3500) == 0"), "one that fell by itself is left lying"); ok(L.eval("run(40, 1008) == 1"), "a stagger is no fall")
# --- the can
L = LuaRuntime(); L.execute('''SENT, NOW = {}, 0 state = {} function net_send(_, m) SENT[#SENT + 1] = m end function player_object() return "me" end PP = { me = { x = 0, y = 0, z = 0 }, can = { x = 1, y = 0, z = 0 } } function pos_of(o) return PP[o] end CFG = { flow = { mine_ch = 12 } }
 function dist3(a, b, c, x, y, z) return math.sqrt((a - x) ^ 2 + (b - y) ^ 2 + (c - z) ^ 2) end function rate_ok() return true end function cc(o, m) return m == "get_Transform" and o or { w = 1, x = 0, y = 0, z = 0 } end
 P = { MSG = 29, NEAR_M = 12, OURS_S = 2, NEAR_ME_M = 2.5, JUMP_M = 3, REST_M = 0.02, MOVE_M = 0.15, SEND_M = 0.05, SEND_GAP_S = 0.12, REST_S = 0.4, REST_DOT = 0.9995, MINE_S = 3, LOST_M = 6, LOST_FAR_M = 12, MAX_TODO = 40, todo = {}, todo_order = {}, by_addr = {},
  n = { gone = 0, scripted_skipped = 0, ours_skipped = 0, rate_deferred = 0, sent = 0, rest_sent = 0, moved_mine = 0, heard = 0, bad_message = 0, other_chapter = 0 }, hangs = function() return false end, props = { ["sm0267_Can02F_RigidBody@1.0,0.0,0.0"] = { go = "can", addr = 5, last = { x = 1, y = 0, z = 0 }, sent_t = -9 } } }
 function step(x, y) NOW = NOW + 0.15 PP.can = { x = x, y = y, z = 0 } P.poll(NOW, true) end''')
L.execute(cut("function P.poll(now, here)", "\nnet_on(P.MSG"))
L.execute("P.from_afar = function() return false end") # (13.199)
L.execute("step(1.3, 0) step(1.5, 0) N0 = #SENT for i = 1, 60 do step(1.5, -i * 0.5) end"); n = L.eval("#SENT")
ok(L.eval("N0 >= 1") and n < 20 and L.eval("SENT[#SENT]").startswith("sm0267_Can02F_RigidBody@1.0,0.0,0.0|1.500|0.000|") and L.eval("P.n.fell_out == 1"), "a can that falls through the floor: told once more at its last place beside me, then no more")
L.execute("P.on_message('sm0267_Can02F_RigidBody@87.2,25.4,32.6|87.224|-369.522|32.597|1.0000|-0.0003|-0.0000|0.0001|12', 1)"); ok(L.eval("#P.todo_order == 0 and P.n.fell_out_there == 1"), "an older build tells it at y -369: not followed")
L.execute("P.on_message('sm0267_Can02F_RigidBody@87.2,25.4,32.6|87.224|22.100|32.597|1.0000|-0.0003|-0.0000|0.0001|12', 1)"); ok(L.eval("#P.todo_order == 1"), "down a flight of stairs: followed")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
