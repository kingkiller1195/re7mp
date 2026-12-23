# Checks of the 13.54 stagger part (the joiner's hits stagger Jack) against a small stand-in of the game: py -3.12 tools/lua_1354_stagger.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("HIT.fj = { q = {}"); code = src[a:src.index("\nfunction HIT.update(now)", a)]
bad = 0
def ok(c, what, extra=""):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what, extra if not c else "")
MOCK = '''NOW = 0 os.clock = function() return NOW end SENT, ORDERS, QUIET, GRAB, DAMAGING, ACT, MODE, REST, RUN, BROKEN = {}, {}, nil, nil, false, 4, 1, false, false, false
    HIT = { MSG = 1, accept = true, fl = { AGAIN_S = 0.3 }, quiet_why = function() return QUIET end } CFG = { marg = { jobs = {} }, jackdo = { STUN_RATE = 0.65 } } state = { role = ROLE } function net_send(_, t) SENT[#SENT + 1] = t end
    function obj(f, c) return { f = f or {}, c = c or {}, get_field = function(s, k) return s.f[k] end, set_field = function(s, k, v) s.f[k] = v end,
        call = function(s, k, ...) local h = s.c[k] if type(h) == "function" then return h(s, ...) end return h end } end
    function list(t) return obj({}, { get_Count = #t, get_Item = function(_, i) return t[i + 1] end }) end
    function unit(mask, steps) return obj({ health = steps[1], partsTypes = mask, isThisMoment = false, autoRecoveryTimer = 0, idx = 1, steps = steps }, { currentHealthUnit = function() return obj({ autoRecoveryTime = 0.048 }) end }) end
    -- rank 4 of Em3000ResistParameter: small (upper, lower, head), middle (upper, lower), large (all, lower, head); then the grab ones, which must stay untouched
    U = { unit(123, { 400, 500, 600 }), unit(1920, { 100, 140, 180, 220 }), unit(4, { 80, 100, 120 }), unit(121, { 800 }), unit(1922, { 500 }), unit(2047, { 1200, 1500, 2000 }), unit(1920, { 800, 1000, 1300 }), unit(4, { 500, 700, 900 }) } G = unit(4, { 100 })
    RES = obj({}, { findResistParts = function(_, p, s) return ({ [1] = 2, [2] = 0, [6] = 9 })[p] end })
    cc = obj({}, { get_currentActionNo = function() return ACT end, ["requestCommandAction(app.ActionCode)"] = function(_, c) ORDERS[#ORDERS + 1] = c.f.No .. "/" .. c.f.Type ACT, DAMAGING = 20, true end })
    ac = obj({ enemyResistController = obj({ units = list({ obj({ resistType = 0, parts = list({ U[1], U[2], U[3] }) }), obj({ resistType = 3, parts = list({}) }), obj({ resistType = 1, parts = list({ U[4], U[5] }) }),
        obj({ resistType = 2, parts = list({ U[6], U[7], U[8] }) }), obj({ resistType = 5, parts = list({ G }) }) }) }), CurrentResistParameter = RES, MyThink = obj({}), ["<myCommandActionController>k__BackingField"] = cc },
        { get_isForbidDamageReaction = false, get_IsDamage = function() return DAMAGING end, ["applyResistParts(app.Collision.HitController.DamageInfo)"] = function(_, i) if BROKEN then error("threw") end
            local r = RES.c.findResistParts(nil, i.f.Parts, 0) for _, u in ipairs(U) do if (u.f.partsTypes >> r) & 1 == 1 then u.f.health = u.f.health - i.f.Stun end end end })
    ac.f.MyThink.get_field = function() return MODE end ac.f._DamageType = 0
    local gf = ac.get_field ac.get_field = function(s, k) if k == "_IsRestOrder" then return REST elseif k == "_IsCanDamageRun" then return RUN end return gf(s, k) end
    xf = obj({}, { get_Position = { x = 0, y = 0, z = 0 }, get_AxisZ = { x = 0, y = 0, z = 1 } }) go = obj({}, { ["getComponent(System.Type)"] = function() return ac end })
    enemy = { hit = HIT, driven = { Em3000_n2 = { go = go, xf = xf } }, roots = { { name = "Em3000_n2", go = go, xf = xf } }, read_grab = function() return GRAB end } function enemy_is_dead() return false end
    PX, PZ = 0, 3 function player_object() return obj({}, { get_Transform = function() return obj({}, { get_Position = function() return { x = PX, y = 0, z = PZ } end }) end }) end
    ValueType = { new = function() return obj() end } sdk = { typeof = function() end, find_type_definition = function() end }
    function tick(s) for _ = 1, math.floor(s / 0.02 + 0.5) do NOW = NOW + 0.02 if state.role ~= "host" then HIT.jack_tell(NOW) else HIT.jack_look(NOW) end
        local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end
        for _, u in ipairs(U) do local f = u.f if f.autoRecoveryTimer > 0 then f.autoRecoveryTimer = f.autoRecoveryTimer - 0.02 -- the game's own EnemyResistController.update
            if f.autoRecoveryTimer <= 0 then f.idx = math.min(f.idx + 1, #f.steps) f.health, f.isThisMoment, f.autoRecoveryTimer = f.steps[f.idx], false, 0 end end end end end'''
def game(role):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(f"ROLE = '{role}'"); L.execute(MOCK); L.execute(code); return L
j, h = game("client"), game("host")
def shoot(part, stun, n=1, wait=0.2):
    for _ in range(n): j.execute(f"HIT.jack_mine('Em3000_n2', obj({{ Parts = {part}, Side = 0, Stun = {stun} }}), 'wp1130')")
    j.execute(f"tick({wait})"); m = [x for x in j.eval("SENT").values()]; j.execute("SENT = {}")
    for x in m: h.eval("HIT.jack_heard")(x[2:])
    h.execute(f"tick({wait})"); return m
orders = lambda: list(h.eval("ORDERS").values()); hp = lambda i: h.eval(f"U[{i}].f.health")
def rest(): h.execute("ORDERS, DAMAGING, ACT = {}, false, 4 tick(1)")
def note(): return h.eval("HIT.fj.last_error") or j.eval("HIT.fj.last_error") or j.eval("HIT.fj.ask_off")

m = shoot(1, 30, 2); ok(len(m) == 1 and m[0].startswith("j|Em3000_n2|1|0|0.0|"), "two pellets of one shot, one message", m)
ok(hp(3) == 20 and hp(8) == 440 and hp(6) == 1140 and hp(1) == 400 and not orders(), "60 off the host's head totals, legs and chest untouched, no stagger yet", (hp(3), hp(8), hp(6), hp(1)))
ok(j.eval("U[3].f.health") == 80 and j.eval("U[1].f.health") == 400, "the joiner's copy has its own totals back"); ok(h.eval("G.f.health") == 100 and j.eval("G.f.health") == 100, "the grab totals are never touched")
shoot(1, 30); ok(len(orders()) == 1 and orders()[0] in ("20/1", "20/2", "20/3"), "the next empties the head total: one stagger, hit from the front", (orders(), note())); ok(hp(3) == 100, "his own game fills it to the next, higher step", hp(3))
h.execute("tick(0.4)"); ok(h.eval("HIT.fj.n.taken") == 1, "and the report says he took it")
shoot(1, 120); ok(len(orders()) == 1 and h.eval("HIT.fj.n.staggering_already") == 1, "still staggering: no second one")
rest(); j.execute("PX, PZ = -3, 0"); shoot(1, 130); ok(orders() == ["20/5"], "from his right side (minus x when he faces plus z)", (orders(), note()))
rest(); j.execute("PX, PZ = 3, 0"); shoot(2, 420); ok(orders() == ["20/10"], "chest from his left", orders())
rest(); h.execute("RUN = true"); j.execute("PX, PZ = 0, -3"); shoot(2, 520); ok(orders() == ["20/18"], "chest from behind while he may be hit running", orders())
rest(); shoot(6, 105); ok(orders() == ["20/21"], "a leg", orders()); h.execute("RUN = false")
rest(); keep = [hp(i) for i in range(1, 9)]
for setup, undo, what in (("GRAB = 'x'", "GRAB = nil", "he holds a player"), ("QUIET = 'a cutscene is playing'", "QUIET = nil", "a scene"), ("MODE = 7", "MODE = 1", "chainsaw Jack's mode"), ("ac.c.get_isForbidDamageReaction = true", "ac.c.get_isForbidDamageReaction = false", "he takes no reaction now")):
    h.execute(setup); shoot(1, 900); ok(not orders() and [hp(i) for i in range(1, 9)] == keep, what + ": nothing at all"); h.execute(undo)
for act in (2, 3, 17, 21, 24): h.execute(f"ACT = {act}"); shoot(1, 900); ok(not orders(), f"not out of action {act}"); rest()
h.execute("MODE = 2 ac.c.get_DriveStatus = 3"); shoot(1, 900); ok(not orders(), "driving the garage car: no stagger"); h.execute("ac.c.get_DriveStatus = 1"); rest(); shoot(1, 900); ok(len(orders()) == 1, "on foot in the garage: he staggers", note()); h.execute("MODE = 1"); rest()
h.execute("REST = true"); shoot(1, 900); ok(not orders(), "sent to rest (his health is gone): no stagger"); h.execute("REST = false tick(1)")
j.execute("BROKEN = true"); b = hp(3); m = shoot(1, 20); ok(m[0].endswith("|") and abs(hp(3) - (b - 13)) < 0.01, "the copy cannot say: worked out from the stun", (m, b, hp(3)))
ok(j.eval("U[3].f.health") == 80, "and its totals are back all the same"); m = shoot(1, 20); ok(len(m) == 1 and not j.eval("HIT.fj.last_error") and not h.eval("HIT.fj.last_error"), "no errors inside", note())
j.execute("HIT.jack_mine('Em3000_n2', obj({ Parts = 2, Side = 0, Stun = 900 }), 'CarInGarage') tick(0.2)"); ok(j.eval("#SENT") == 0, "the garage car is the host's")
h.execute("HIT.jack_heard('Em4000_1|1|0|1.0|0|0|') HIT.jack_heard('rubbish')"); ok(h.eval("#CFG.marg.jobs") == 0, "anything else is ignored")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
