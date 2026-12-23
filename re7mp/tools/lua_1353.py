# Checks of build 13.53 against a small stand-in of the game: py -3.12 tools/lua_1353.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. a remote bomb put down in one game, seen in the other
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT = {} NOW = 0 state = {} os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t end function say() end function peer_present() return true end
    tracer = { crumb = function() end } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end } Quaternion = { new = function(w, x, y, z) return { w = w, x = x, y = y, z = z } end }
    PUTS = 0
    function object() local o = { valid = true, drawn = false, refs = 0, xf = { p = {}, call = function(s, m, v) if m == "set_Position" then s.p = v PUTS = PUTS + 1 elseif m == "set_Rotation" then s.q = v elseif m == "get_Position" then return s.p else return s.q end end } }
        function o:call(m, v) if m == "get_Transform" then return self.xf elseif m == "get_Valid" then return self.valid elseif m == "destroy" then self.valid = false elseif m == "set_DrawSelf" then self.drawn = v
            elseif m == "createComponent" then return { call = function() end } end end
        function o:add_ref() self.refs = self.refs + 1 end function o:release() self.refs = self.refs - 1 end LAST = o return o end
    sdk = { typeof = function() end, to_managed_object = function(o) return o end, hook = function(m, f) HOOK = f end, find_type_definition = function() return { get_method = function() return { call = function() return object() end } end } end }
    CFG = { snd = { TRIG = {}, paths = {}, fx = {}, blasts = {}, fx_folder = function() return {} end, part_for = function() return {} end, settle = function() end }, bombs = { MSG = 47 }, marg = { jobs = {} },
        load = { holder = function() return {} end }, body = { create = function() return object() end, give_resource = function() end, part_ready = function() return true end } }
    function bomb(x) local b = object() b.Rno, b.active, b.xf.p, b.xf.q = 0, true, { x = x, y = 1, z = 0 }, { x = 0, y = 0, z = 0, w = 1 }
        local c = { go = b, Rno = 0, active = true } function c:get_field(f) return self.Rno end function c:call(m) if m == "get_isActive" then return self.active end return self.go end
        function c:add_ref() end function c:release() end HOOK({ 0, c }) return c end
    function tick(n) for _ = 1, n do NOW = NOW + 0.05 CFG.rbomb.update(NOW) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end end end''')
    L.execute(cut('CFG.rbomb = { on = true, KEY', "\nnet_on(CFG.bombs.MSG")); return L
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("CFG.rbomb.heard")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}"); return n
one, two = game(), game()
shown = lambda: two.eval("(function() local n = 0 for _ in pairs(CFG.rbomb.shown) do n = n + 1 end return n end)()")
one.execute("B = bomb(5) tick(4)"); ok(carry(one, two) == 1, "one bomb, one message"); two.execute("tick(5)")
ok(shown() == 1 and two.eval("LAST.drawn") and abs(two.eval("LAST.xf.p.x") - 5) < 0.01, "its model stands at the same place")
two.execute("PUTS = 0 tick(10)"); ok(two.eval("PUTS") == 10, "(13.79) lying still it is still placed every frame"); ok(abs(two.eval("LAST.xf.p.y") - 1) < 0.001, "and does not wander")
one.execute("B.go.xf.p = { x = 6, y = 1, z = 0 } tick(4)"); carry(one, two); two.execute("tick(40)"); ok(abs(two.eval("LAST.xf.p.x") - 6) < 0.02, "stuck to an enemy that walks: it goes along")
one.execute("B.Rno = 1 tick(1)"); ok(carry(one, two) == 1, "the blast is told once"); ok(two.eval("CFG.snd.blasts[#CFG.snd.blasts].d.snd") == "bomb_blast", "blast shown"); two.execute("tick(4)")
ok(shown() == 0 and not two.eval("LAST.valid"), "and the model is gone"); one.execute("tick(20)"); ok(one.eval("#SENT") == 0 and one.eval("#CFG.rbomb.mine") == 0, "nothing after it")
one.execute("B = bomb(9) tick(4)"); carry(one, two); two.execute("tick(5)"); one.execute("B.Rno = 2 B.active = false tick(1)"); carry(one, two); n = two.eval("#CFG.snd.blasts"); two.execute("tick(4)")
ok(shown() == 0 and two.eval("#CFG.snd.blasts") == n, "picked up again: gone, no blast")
one.execute("B = bomb(9) tick(4)"); carry(one, two); two.execute("tick(5)"); ok(shown() == 1, "a third one"); two.execute("tick(400)"); ok(shown() == 0, "nothing heard for 20 s: it goes away")
one.execute("tick(100)"); ok(1 <= one.eval("#SENT") <= 3, "lying still it is told only every 4 s"); ok(not two.eval("CFG.rbomb.heard")("b|1.0|2.0|3.0"), "a tripwire bomb's message is left to its own code")
two.execute("CFG.busy = { busy = true } tick(1)"); ok(shown() == 0, "a load clears them")

# 2. a coin on the ground
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''give = { ground = true, focus = {}, DROP_CATEGORIES = { [2] = true }, KEEP_WORDS = { "key" } } items = { cat_cache = { Coin = 10, Lighter = 10 }, CATEGORY = {} } READY, HAS, ASKED = true, true, 0
    sdk = { to_int64 = function(v) return v end, to_ptr = function(v) return v end, typeof = function() end }
    PF = { call = function(_, m) if m == "get_Ready" then return READY elseif m == "get_Standby" then return ASKED > 0 else ASKED = ASKED + 1 end end }
    function item_manager() return { call = function() return { get_field = function() return HAS and { get_field = function() return PF end } or nil end } end } end''')
L.execute(cut("function give.is_coin(id)", "\n-- (13.40, 22 Dec 02:36 report, the owner"))
ok(L.eval("(give.droppable('Coin'))") is True and L.eval("(give.droppable('Lighter'))") is False, "a coin can lie on the ground, another key item cannot")
L.execute("READY = false"); ok(L.eval("(give.droppable('Coin'))") is False and L.eval("give.coin_ground('Coin')") is None and L.eval("ASKED") == 1, "its file not loaded: asked for, and not made (that would be the bare object of 10.12)")
L.execute("HAS = false"); ok(L.eval("give.coin_ground('Coin')") is False, "no pickup file: never made")
L.execute("give.focus = { id = 'Coin' }"); ok(L.eval("give.after_can_discard(0)") == 1, "the menu offers Discard for a coin"); L.execute("give.focus = { id = 'Lighter' }"); ok(L.eval("give.after_can_discard(0)") == 0, "and says no for the lighter as before")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
