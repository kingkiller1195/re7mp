# Checks of 13.69 and 13.70, giving Ethan's friend things without F7, guns unlocked for him, hurt only by real swings: the whole real addons/friend.lua and the real discard code of re7mp.lua in a small stand-in of the game: py -3.12 tools/lua_1369_friend.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
rd = lambda *p: open(os.path.join(here, "..", *p), "rb").read().decode("utf-8").replace("\r\n", "\n")
src, friend = rd("lua", "re7mp.lua"), rd("addons", "friend.lua")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = r'''NOW, HERE, DIST, GROUND, SENT, SAID, BAG, HOW, SAVED = 100, true, 1.5, true, {}, {}, {}, nil, 0 os.clock = function() return NOW end
  json = { dump_file = function(_, t) SAVED = SAVED + 1 LAST = t end } GIVE_MSG, DROP_MSG = 5, 6
  function net_send(k, t) SENT[#SENT + 1] = k .. " " .. t end function peer_present() return HERE end function say() end function chat_add(_, t) SAID[#SAID + 1] = t end function give_note(t) NOTE = t end
  state = { remote_name = "Ethan's friend", local_pos = { x = 0, y = 1.6, z = 0 }, remote = { pos = { x = 1, y = 1.6, z = 0 } } }
  items = { cat_cache = {}, category_name = tostring, category_of = function() end } pstat = { revive_radius = 3, revive_hold = 3, hp = 1000, max = 1000 }
  enemy = { roots = {}, last_scan = 0, hit = { MAX = 600, ratios = {}, pending = {}, apply = function() if HOW then return false, HOW, -1, -1 end return true, "exact", 500, 400 end } }
  CFG = { EYE_HEIGHT = 1.6, BUILD = "t", apiH = { note = function() end, remote_distance = function() return DIST end }, who = { bot_act = "own", BOT_MSG = 11 }, busy = { busy = false }, body = { note = function() end, crouch_lift = function() return 0 end, CROUCH_EXTRA_MIN = -2, CROUCH_EXTRA_TOP = 0.6 },
    wpn = { kind_of = function(id) if id:find("Bullet") then return nil end return id:find("Handgun") and "gun" or id:find("Knife") and "knife" or id:find("Grenade") and "gun" or nil end, damage_of = function() return 100 end, arg_of = tostring, on_remote = function() end },
    mbank = { on_remote_overlay = function() end } }
  HOOKS = {} sdk = { to_managed_object = function(a) return a end, find_type_definition = function(t) assert(t == "app.Collision.HitController") return { get_method = function(_, m) assert(m == "requestCollider(System.UInt32)") return m end } end, hook = function(m, f) HOOKS[m] = f end }
  CFG.mold = { items = function(l) return l end } pstat.send_event = function(k, v) HURT[#HURT + 1] = v end HURT = {}
  function obj(addr, parent) local o = { addr = addr } o.get_address = function() return addr end o.xf = { call = function(_, k) if k == "get_GameObject" then return o elseif k == "get_Parent" then return parent and parent.xf end return o[k] end }
    o.call = function(_, k) if k == "get_Transform" then return o.xf end return o[k] end return o end
  function foe(x, facing) local o = obj(700) o.get_Position, o.get_AxisZ = { x = x, y = 0, z = 0 }, { x = facing, y = 0, z = 0 }
    ATT = true o.get_Components = { { get_type_definition = function() return { is_a = function(_, t) return t == "app.EnemyActionController" end } end, call = function() return ATT end } }
    SHOVEL = obj(701, o) HC = { get_field = function() return nil end, call = function() return SHOVEL end } return { name = "Em3000", go = o, xf = o.xf } end
  give = { dropped = 0, failed = 0, out = {}, coins_sent = 0, is_coin = function(id) return id:lower():find("coin") ~= nil end, coin_ground = function() return false end }
  function spawn_world_item(id, n) if GROUND then return true, 0, 0, 0 end return nil, "no" end
  API = { CFG = CFG, FILES = { read = function() end, path = tostring }, chat_add = chat_add, enemy = enemy, enemy_is_dead = function() return false end, find_enemy_roots = function() return {} end, finite = function() return true end,
    inactive_flags = function() return 0 end, inventory_items = function() return BAG end, items = items, net_send = net_send, peer_present = peer_present, pstat = pstat, read_health = function() return 500 end, read_motion = function() return 1 end, say = say, state = state, give = give }
'''
L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE)
L.globals().F = L.execute(friend); L.execute("F(API)")
L.execute(cut("function give.coin_out(id, n)", "\nend\n") + "\nend")
L.execute("function tick() NOW = NOW + 0.5 local now = NOW\n" + cut("    local d = give.pending_drop\n    if d and now", "\nlocal function draw_give_hint"))
e = L.eval
def discard(id, n, wait=1): L.execute(f"SENT = {{}} give.pending_drop = {{ id = '{id}', n = {n}, at = NOW }} tick()"); [L.execute("tick()") for _ in range(wait)]
inv = lambda id: e(f"CFG.friend.inv.{id}")
discard("HandgunBullet", 20); ok(inv("HandgunBullet") == 20 and e("#SENT") == 0 and e("give.dropped") == 0, "ammo discarded next to him: he has it, nothing on the ground")
discard("Herb", 2); ok(inv("Herb") == 2, "a healing item too")
discard("ChemFluid", 1); ok(inv("ChemFluid") is None and e("give.dropped") == 1, "something he has no use for lies on the ground")
L.execute("DIST = 4"); discard("Herb", 1); ok(inv("Herb") == 2 and e("give.dropped") == 2, "too far away: on the ground"); L.execute("DIST = 1.5")
L.execute("state.remote_name = 'Ann'"); discard("Herb", 1); ok(inv("Herb") == 2 and e("SENT[1]") == "6 Herb|1|0.00|0.00|0.00", "a real player: the discard is told as before"); L.execute("state.remote_name = \"Ethan's friend\"")
L.execute("GROUND = false"); discard("Coin", 1, 8); ok(inv("Coin") == 1 and e("#SENT") == 0, "a coin that cannot lie on the ground is not lost: he carries it")
L.execute("CFG.friend.give_back('Coin') tick()"); ok(inv("Coin") == 1 or e("give.pending_drop ~= nil"), "give back, no ground yet: he keeps it"); [L.execute("tick()") for _ in range(8)]; ok(inv("Coin") == 1, "...and has exactly one still")
L.execute("GROUND = true SENT = {} CFG.friend.give_back('HandgunBullet') tick()"); ok(inv("HandgunBullet") is None and e("#SENT") == 0, "give back the ammo: on the ground, off his list, not caught again")
L.execute("BAG = { { id = 'HandgunM19' }, { id = 'Knife' }, { id = 'BurnerPartsA' }, { id = 'HandgunBullet' } } CFG.friend.fight.update(NOW)")
ok(inv("HandgunM19") == 1 and inv("Knife") is None and inv("BurnerPartsA") is None and inv("HandgunBullet") is None, "my handgun is unlocked for him, not the knife, a burner part or the ammo"); ok(e("#BAG") == 4, "and mine stays")
L.execute("NOW = NOW + 9 CFG.friend.fight.update(NOW)"); ok(inv("HandgunM19") == 1, "one copy only")
L.execute("BAG[#BAG + 1] = { id = 'GrenadeLauncher' } NOW = NOW + 9 CFG.friend.fight.update(NOW)"); ok(inv("GrenadeLauncher") == 1, "the launcher too, when I pick it up")
discard("FlameBulletS", 3); L.execute("W = CFG.friend.fight.pick_weapon()"); ok(inv("FlameBulletS") == 3 and e("W.id") == "GrenadeLauncher", "launcher rounds are for the launcher, not for the handgun")
L.execute("CFG.friend.inv.FlameBulletS, CFG.friend.inv.GrenadeLauncher, BAG[#BAG] = nil, nil, nil CFG.friend.fight.weapon = nil")
discard("HandgunBullet", 10)
L.execute("EN = { name = 'Em4000', go = obj(9), xf = { call = function() return { x = 2, y = 0, z = 0 } end } } enemy.roots = { EN }")
def fight(n): [L.execute("NOW = NOW + 0.3 enemy.last_scan = NOW CFG.friend.fight.update(NOW)") for _ in range(n)]
L.execute("HOW = 'not now (a cutscene is playing)'"); fight(20); ok(inv("HandgunBullet") == 10 and e("CFG.friend.fight.stats.held") > 1, "the game takes no hits now: no round is spent")
L.execute("HOW = nil"); fight(6); ok(inv("HandgunBullet") < 10 and e("CFG.friend.fight.stats.hits") > 0, "then he shoots, with his own rounds")
# hurt only by real swings (he stands at x = 1)
def swing(frames): [L.execute("NOW = NOW + 0.05 HOOKS['requestCollider(System.UInt32)']({ 0, HC }) enemy.last_scan = NOW CFG.friend.fight.update(NOW)") for _ in range(frames)]
L.execute("CFG.friend.fight.on = false enemy.roots = { foe(2, -1) } HURT = {}"); fight(40); ok(e("#HURT") == 0, "an enemy that only stands next to him: no health lost")
swing(8); ok(e("#HURT") == 1 and e("HURT[1]") == "80", "it swings what it holds: one hit, once for the whole swing"); fight(4); swing(3); ok(e("#HURT") == 2, "the next swing hits again")
fight(4); L.execute("ATT = false"); swing(4); ok(e("#HURT") == 2, "a shape without an attack does not count"); L.execute("ATT = true"); fight(4)
L.execute("enemy.roots = { foe(2, 1) }"); fight(4); swing(4); ok(e("#HURT") == 2, "a swing the other way misses")
L.execute("enemy.roots = { foe(3.1, -1) }"); fight(4); swing(4); ok(e("#HURT") == 2, "a swing out of reach misses"); ok(e("CFG.friend.fight.strikes.last_error") is None, "no errors in the watch")
L.execute("CFG.friend.fight.on = true enemy.roots = {}"); fight(2)
L.execute("S = CFG.friend.settings_out() S.friend_copies_guns = false CFG.friend.settings_in(S)"); ok(e("CFG.friend.guns.on") is False and e("CFG.friend.report().copies_your_guns") is False, "the switch is kept in the settings and is in the report")
L.execute("state.remote_name = 'Ann' N = SAVED CFG.friend.guns.on = true CFG.friend.inv.HandgunM19 = nil NOW = NOW + 9 CFG.friend.fight.update(NOW)"); ok(inv("HandgunM19") is None, "with a real player he does nothing")
ok("F7" not in "".join(l for l in friend.split("\n") if not l.strip().startswith("--")).replace("-- ", ""), "no text on the screen mentions F7")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
