# Checks of the body bags (13.54) against a small stand-in of the game: py -3.12 tools/lua_1354_bags.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

def game(role):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''SENT, NOW, HOOK, HEAR = {}, 100, {}, nil os.clock = function() return NOW end function say() end function peer_present() return true end
    function net_send(k, t) SENT[#SENT + 1] = t end function net_on(k, f) HEAR = f end tracer = { crumb = function() end } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
    PUSHES, STRIKES, SOUNDS, VALID, LISTED = 0, 0, 0, true, "ok" state = { local_pos = { x = 0, y = 0, z = 0 } }
    ADDR = 0 function obj(f, m) ADDR = ADDR + 1 local a = ADDR return { get_address = function() return a end, get_field = function(_, k) return f[k] end, call = function(_, k, ...) return m[k:match("^[%w_]+")](...) end } end
    function bag(x) local ch = obj({}, { setBlendRateDirectly = function() end })
        ch.call = function(_, k, g, h, d) if k:find("^setChainImpulse") then PUSHES = PUSHES + 1 HOOK["setChainImpulseForce"]({ 0, ch:get_address(), g, h, d }) end end
        local atk = obj({}, { activateAttackCollider = function() end }) atk.call = function() STRIKES = STRIKES + 1 HOOK["activateAttackCollider"]({ 0, atk:get_address() }) end
        local w = obj({}, { trigger = function() SOUNDS = SOUNDS + 1 end }) local place = { x = x + 1.2, y = 0, z = 0 } -- (it swings: its object is 1.2 m off its rest)
        local xf = obj({}, { get_Position = function() return place end }) local go = obj({}, { get_Transform = function() return xf end })
        local par = obj({ MyGroupID = 2, MyForceScale = 8.0, MyAttenuationRatio = 0.5 }, {})
        local c = obj({ ChainHelper = ch, AttackController = atk, DefaultPosition = { x = x, y = 0, z = 0 }, InpulseForceParameter = par, WwiseContainerApp = w }, { get_GameObject = function() return go end, get_Valid = function() return VALID end })
        return { c = c, ch = ch, atk = atk } end
    BAGS = { bag(3), bag(6) }
    sdk = { typeof = function() end, to_int64 = function(v) return v end, to_valuetype = function(v) return v end } function scene_object() return { call = function() local t = {} for i, b in ipairs(BAGS) do t[i] = b.c end return t end } end
    CFG = { mold = { items = function(a) if LISTED == "ok" then return a end end }, jack = { alive = function() return true end }, jackdo = { hook = function(t, m, f) HOOK[m:match("^[%w_]+")] = f end },
        body = {}, gmot = {} }
    function rub(b) HOOK["setChainImpulseForce"]({ 0, b.ch:get_address(), 0, { x = 1, y = 0, z = 0 }, { x = 0, y = 0, z = 1 } }) end
    function kick(b) HOOK["setInteract"]({ 0, b.c:get_address() }) NOW = NOW + 0.3 CFG.bags.update(NOW) rub(b) NOW = NOW + 0.02 -- (a leg brushes the bag just before)
        HOOK["setChainImpulseForce"]({ 0, b.ch:get_address(), 2, { x = 3, y = 0, z = 0 }, { x = 1, y = 0, z = 0 } }) HOOK["activateAttackCollider"]({ 0, b.atk:get_address() }) CFG.bags.update(NOW) end
    function shot(b) HOOK["setImpulseForce"]() rub(b) CFG.bags.update(NOW) end''')
    L.execute(f'state.role = "{role}"'); L.execute(cut("CFG.bags = { on = true, MSG", "\n----------------")); L.execute("CFG.bags.update(NOW)"); return L
def carry(a, b):
    n = a.eval("#SENT")
    for i in range(1, n + 1): b.eval("HEAR")(a.eval(f"SENT[{i}]"))
    a.execute("SENT = {}"); return n
count = lambda L: (L.eval("PUSHES"), L.eval("STRIKES"), L.eval("SOUNDS"))
host, join = game("host"), game("join")
join.execute("kick(BAGS[1])"); m = join.eval("SENT[1]")
ok(join.eval("#SENT") == 1 and m.endswith("|k") and "|1.000,0.000,0.000|2|8.000|0.500" in m, "a kick right after a brush of the bag: told once, with the kick's own push"); ok(m.startswith("3.00,"), "by the place where the bag hangs at rest")
ok(join.eval("CFG.jack.hurry_at") is not None and join.eval("CFG.jack.last_path") == join.eval("CFG.bags.LIST"), "my move is read fast from the start of the kick, their body has the clip already")
carry(join, host); host.execute("HOOK.doUpdate()"); ok(count(host) == (1, 1, 1), "host: that bag is pushed, can hit Jack, sounds")
ok(host.eval("#SENT") == 1 and host.eval("SENT[1]") == "h", "and nothing is told back but the answer"); ok(not join.eval("CFG.bags.host_does")("sm1684_Corpsebag_Battle"), "before the answer: my bag's hit on my copy of Jack is told")
carry(host, join); ok(join.eval("CFG.bags.host_does")("sm1684_Corpsebag_Battle") and not join.eval("CFG.bags.host_does")("wp1100_Knife"), "after it: left to the host, my own weapon not")
host.execute("kick(BAGS[2])"); ok(carry(host, join) == 1, "the host kicks: told once"); join.execute("HOOK.doUpdate()"); ok(count(join) == (1, 0, 1), "joiner: pushed and heard, Jack's copy is not hit")
host.execute("NOW = NOW + 6 for _ = 1, 50 do NOW = NOW + 0.02 rub(BAGS[1]) end CFG.bags.update(NOW)"); ok(host.eval("#SENT") == 0, "bodies that rub against a bag: nothing told")
host.execute("shot(BAGS[1])"); ok(host.eval("#SENT") == 1 and not host.eval("SENT[1]").endswith("k"), "a shot is told as before"); carry(host, join); join.execute("HOOK.doUpdate()"); ok(count(join) == (2, 0, 1), "and only pushes")
host.execute("LISTED = 'bad' NOW = NOW + 5 CFG.bags.update(NOW)"); ok(host.eval("#CFG.bags.list") == 2, "a list that cannot be read once: the bags stay known"); host.execute("LISTED = 'ok'")
join.execute("CFG.busy = { busy = true } CFG.bags.update(NOW) BAGS = { bag(3), bag(6) } CFG.busy.busy = false NOW = NOW + 1.1 CFG.bags.update(NOW) kick(BAGS[1])"); ok(carry(join, host) == 1, "after a load (a retry) the new bags work")
host.execute("NOW = NOW + 0.1 HOOK.doUpdate()"); ok(host.eval("CFG.bags.n.swung") == 2 and host.eval("CFG.bags.n.hits_given") == 2, "and the host's bag answers again")
old = lambda t: sum(1 for v in t.replace("|", ",").split(",") if v.replace(".", "").replace("-", "").isdigit()); ok(old(m) == 12, "an older build still counts 12 numbers in the message")

# the stand-in: when does the kick's clip begin, and is the strike (frame 20) seen?
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''NOW = 10 os.clock = function() return NOW end CFG = { gmot = {} } P = "Animation/SetModel/sm1684/motlist/sm1684_Interact_PL.motlist"
    CFG.jack = { TTL = 4, BANK = 30, START_DELAY_S = 0.3, n = setmetatable({}, { __index = function() return 0 end }), note = function() end, alive = function() return true end, valid_path = function() return true end, real = function(_, id) return id, "pl0000_Hands_Kick" end }''')
L.execute("CFG.jack.mirrored = function() end"); L.execute(cut("CFG.jack.KICK_JOIN,", "\n-- Is the sharing on?")); L.execute(cut("function CFG.jack.on_msg(payload)", "\n-- The banks the other body")); L.execute(cut("function CFG.jack.want(rec, now)", "\nfunction CFG.jack.report()"))
L.execute('REC = { jack_have = { [30] = P } } function want() local w = CFG.jack.want(REC, NOW) if w then CFG.gmot.cur = w end return w and w.frame, w and w.step end')
L.execute('CFG.jack.on_msg("j|0|" .. P .. "|6")'); f, s1 = L.eval("want()"); ok(f == 6, "it begins at once, where they are in it")
L.execute('NOW = NOW + 1.2 CFG.jack.on_msg("j|0|" .. P .. "|66")'); f, s = L.eval("want()"); ok(s == s1, "told again in its last frame: not a new kick"); L.execute('NOW = NOW + 0.5 CFG.jack.on_msg("j|0|" .. P .. "|7")'); f, s2 = L.eval("want()"); ok(s2 != s1, "a second kick plays again")
L.execute('CFG.jack.on_msg("j|-") NOW = NOW + 1 CFG.jack.on_msg("j|0|" .. P .. "|35")'); f, _ = L.eval("want()"); ok(f == 12, "heard late (an older build): begins before the strike all the same")
L.execute('REC.jack_have[30] = "Animation/Van/door.motlist" CFG.jack.on_msg("j|-") NOW = NOW + 1 CFG.jack.on_msg("j|0|Animation/Van/door.motlist|3")'); ok(L.eval("(want())") is None, "another move still waits its 0.3 s"); L.execute("NOW = NOW + 0.31"); ok(L.eval("(want())") is not None, "and begins then")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
