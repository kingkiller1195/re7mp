"""13.9999, Mia: the grip's turn, the door she stands at, the clock, the two holds told, the axe kill. Outside the game.   py -3.12 tools/lua_1399b_mia.py"""
import lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(v, t):
    global bad
    print("ok   " if v else "WRONG", t); bad += 0 if v else 1
L = lupa.LuaRuntime(unpack_returned_tuples=True); E = L.eval
L.execute('''NOW, SENT, NOTES = 100, {}, {}  os.clock = function() return NOW end
Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
sdk = { typeof = function(t) return t end }  state = { role = "client", local_pos = { x = 0, y = 0, z = 0 } }  say = function() end  peer_present = function() return true end
net_send = function(k, t) SENT[#SENT + 1] = t end  tracer = {}
CFG = { marg = { jobs = {} }, eanim = { FPS = 60 }, aim = {}, mp = { hears_partner = function() return true end }, solo = { c01_step = function() return 800 end },
  guard = { why = function() end }, tp = { place = function() PLACED = true end }, gsync = { child = function(go, n) return go.kids[n] end },
  prop = { tracked = {}, read = function(r) return r.c.IsBroken end } }
CFG.house = { lines = {}, n = {}, due = {}, rooted = {} } H = CFG.house
H.bump = function(k) H.n[k] = (H.n[k] or 0) + 1 end H.note = function(t) NOTES[#NOTES + 1] = t end H.job = function(w, f) CFG.marg.jobs[#CFG.marg.jobs + 1] = f end
function run() local j = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(j) do f() end end
enemy = { clear_orders = function() end,  hit = { MSG = 1 }, driven = {}, grab_part = function(go) return go.grapple end, read_grab = function(e) return e.go.tag end, order_grab = function() end }
function obj(t) t.call = function(self, m, ...) local f = self[m] if type(f) == "function" then return f(self, ...) end return f end t.get_field = function(self, n) return self[n] end return t end''')
L.execute("W = {} " + cut("function W.grip_quat", "function W.grip_scan"))
q = E("{W.grip_quat(0, -38.5, -90)}"); q = [round(q[i], 4) for i in range(1, 5)]
ok(q == [0.6676, 0.2331, -0.2331, -0.6676], f"the saw's turn is the one the game gave it in Ethan's hand {q}")
L.execute(cut("H.ATTIC = {", "H.DOOR =") + cut("function H.attic_part", "function H.swap_door") + cut("H.WALL = {", "function H.break_attic"))
L.execute('''H.swap_door = function(c) SWAPPED = c return true end
function door(name, x) local go = obj({ kids = {} }) local half = obj({ getComponent = 0 }) half["getComponent(System.Type)"] = "fsm of " .. name go.kids["em2000_WallBreak_Back_EM"] = obj({ get_GameObject = half })
  local c = obj({ IsBroken = false, IsWaitTimer = false, get_GameObject = go, DelayFrames = obj({ get_Count = 2, get_Item = 298.0 }) }) c["setBreak(via.GameObject, System.Single)"] = function(self, g, f) LIT = { c = self, f = f } self.IsWaitTimer = true end
  return { kind = "m", name = name, x = x, y = 8, z = 0, c = c } end
CFG.prop.tracked = { a = door("sm9051_BreakableWall00A", 0), b = door("sm9055_breakbleWooddoor01A", 9) }
MIA = obj({ get_Transform = obj({ get_Position = { x = 8, y = 8, z = 0.5 } }) })''')
L.execute('h, wait = H.wall_half("@em2000_WallBreak_Back_EM", MIA, 12, NOW)'); ok(E("h == nil and wait == true"), "first: not yet, the door is being swapped")
L.execute('run() NOW = 100.05 h, wait = H.wall_half("@em2000_WallBreak_Back_EM", MIA, 15, NOW)'); ok(E("SWAPPED == CFG.prop.tracked.b.c and h == nil and wait == true"), "the door she stands at is swapped, not the first wall of that name")
L.execute('NOW = 100.2 h, wait = H.wall_half("@em2000_WallBreak_Back_EM", MIA, 24, NOW) run()'); ok(E('h ~= nil and h.f == "fsm of sm9055_breakbleWooddoor01A"'), "her half is that door's")
ok(abs(E("LIT.f") - 24) < 0.5, f"its clock starts where her clip is ({E('LIT.f'):.0f} frames), so it breaks with the host's"); ok(E("H.fuse(CFG.prop.tracked.b.c)") == 298, "a message that it broke: the clock at its end")
L.execute('player_object = function() return PL end PL = obj({}) EQ = obj({ get_equipWeaponIdRight = 1 }) PL["getComponent(System.Type)"] = function() return EQ end give = { player_pose = function() return 0, 0, 0 end } scene_object = function() return SC end')
L.execute('''HP = obj({ get_health = function(s) return s.v end, set_health = function(s, v) s.v = v end, v = 310 }) SC = obj({}) EM = obj({ tag = nil }) SC["findGameObject(System.String)"] = function() return EM end
EM["getComponent(System.Type)"] = function() return obj({ getHealthInfo = HP }) end EM.grapple = obj({ endGrapple = function() ENDED = true end, get_isGrapple = true }) EM.grapple["setFinishFlag(app.EquipManager)"] = function(s, e) FLAG = e == EQ and HP.v == 1 end''')
STUB = " H.mind_tick = function() end H.mind_start = function() end H.throw_done = H.throw_done or function() end H.throw_over = H.throw_over or function() end "
L.execute(cut("H.BRING = {", "-- (13.9999, 27 Dec, the owner: \"Axe that goes") + "H.NECK = { seen = -1000 } " + cut("function H.throw_tell", "function H.apart") + cut("function H.hold(name", "    local B, word = H.BRING, nil") + " end") ; L.execute(STUB)
L.execute('state.role = "host" H.hold("Em2000", "Chapter1Battle1_Mount_EM:Mount_Start", 0, 0) H.hold("Em2000", "Chapter1Battle1_Mount_EM:MountLoop", 0, 0)')
ok(E("#SENT == 1 and SENT[1] == 't|0.00|0.00|0.00|M'"), "the second part is told once"); L.execute('NOW = 150 H.hold("Em2000", "Chapter1Battle2_KnifeRush_EM:RushStart", 0, 0) n1 = #SENT H.hold("Em2000", "Chapter1Battle2_KnifeRush_EM:RushFinishAxe", 0, 0)')
ok(E("n1 == 1 and SENT[2] == 't|0.00|0.00|0.00|A'"), "her knife rush is not told, its end by the axe is")
L.execute('state.role = "client" enemy.grab_local = {} H.throw_heard("t", "0.00|0.00|0.00|M") H.throw_tick(NOW)'); ok(E("H.THROW.pend ~= nil"), "she still has me from the throw: tried again")
L.execute('enemy.grab_local = nil NOW = 150.5 H.throw_tick(NOW)'); ok(E("enemy.grab_local.no == 5 and enemy.grab_local.grab == 'Mount_EM' and H.THROW.pend == nil"), "then ordered: her action 5")
L.execute('enemy.grab_local = nil NOW = 160 H.throw_heard("t", "0.00|0.00|0.00|A") H.throw_tick(NOW) GL = enemy.grab_local'); ok(E("GL.no == 12 and GL.leaves"), "the axe kill: her action 12")
L.execute('GL.mine = "x" EM.tag = "Chapter1Battle2_KnifeRush_EM:RushLoop" NOW = 161 H.throw_tick(NOW) run()'); ok(E("FLAG == true"), "she holds me: health 1, then the game's own finish flag with my axe")
L.execute('EM.tag = "Chapter1Battle2_KnifeRush_EM:RushFinishAxe" NOW = 162 H.throw_tick(NOW) NOW = 170 H.throw_tick(NOW)'); ok(E("H.THROW.kill.done and ENDED == nil"), "in it: left alone to its end")
L.execute('enemy.grab_local = nil H.throw_tick(171) NOW = 180 H.throw_heard("t", "0.00|0.00|0.00|A") H.throw_tick(NOW) enemy.grab_local.mine = "x" EM.tag = "Chapter1Battle2_KnifeRush_EM:RushLoop" NOW = 181 H.throw_tick(NOW) NOW = 188 H.throw_tick(NOW) run()')
ok(E("ENDED == true and H.THROW.kill == nil"), "never reached: she lets go after 6 s")
L.execute('enemy.grab_local = nil EQ.get_equipWeaponIdRight = 3 H.BRING.due = nil NOW = 200 H.throw_heard("t", "0.00|0.00|0.00|A") H.throw_tick(NOW)'); ok(E("enemy.grab_local == nil and H.BRING.due ~= nil and H.THROW.pend == nil"), "no axe in my hand: brought there instead")
print("ALL OK" if not bad else f"{bad} WRONG"); raise SystemExit(bad)
