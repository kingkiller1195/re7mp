# The slow walk that stays on after its scene (13.54), against a small stand-in of the game: py -3.12 tools/lua_1354_slow.py (needs lupa). The module is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("CFG.slow = { on = true"); code = src[a:src.index("\nend\nend\n", a) + 9]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def game():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW, PEER, SCENE, DOWN, HOOK, OBJ, SAID, ADDR, STICKY = 0, true, nil, 0, {}, {}, {}, 1, nil
    os.clock = function() return NOW end
    function say(t) SAID[#SAID + 1] = t end
    function peer_present() return PEER end
    RATE = { ExternalWalkSpeedRate = 1, ExternalJogSpeedRate = 1 }
    function set(v, j) RATE.ExternalWalkSpeedRate, RATE.ExternalJogSpeedRate = v, j or v end
    local MV = { get_field = function(_, f) return RATE[f] end, get_address = function() return ADDR end }
    local PO = { call = function(_, m, v) assert(m == "setMoveSpeedRate") if math.type(v) ~= "float" then v = 0 end PUTS = (PUTS or 0) + 1 set(STICKY or v) end }
    function player_object() return { call = function(_, m, t) return t == "app.PlayerMovement" and MV or t == "app.PlayerOrder" and PO or nil end } end
    function object(name, parent) -- a level object; its area part and its colliders when it has them
        local o = { name = name, on = true, parent = parent }
        o.call = function(_, m, t)
            if m == "get_Name" then return o.name elseif m == "get_UpdateSelf" then return o.on
            elseif m == "get_Transform" then return { call = function(_, k) if k == "get_Parent" and o.parent then return { call = function() return o.parent end } end end }
            elseif t == "app.TriggerActionAreaHit" and o.inside ~= nil then return { get_field = function() return o.inside end }
            elseif t == "via.physics.Colliders" and o.zone then return { call = function(_, k, v) o.zone = v end } end
        end
        if not parent then OBJ[name] = o end
        return o
    end
    function scene_object() return { call = function(_, _, n) return OBJ[n] end } end
    sdk = { typeof = function(t) return t end, to_managed_object = function(x) return x end, to_int64 = function(x) return x end }
    CFG = { busy = {}, flow = { flows = {} }, guard = { story_why = function() return SCENE end }, dw = { state_code = function() return DOWN end },
        jackdo = { hook = function(t, m, f) HOOK[m] = f end } }
    function script(o, v, j) -- a level script sets the rate
        HOOK.start({ 0, { get_field = function(_, f) return f == "IsSetMoveSpeedRate" end }, { call = function() return o end } }) set(v, j)
    end
    function zone(o, v, rest, inside)
        o.comp = o.comp or { call = function() return o end, get_field = function() return rest end }
        HOOK[inside and "onOverlapping" or "onSeparate"]({ 0, o.comp }) set(v)
    end
    function story(name, n) CFG.flow.flows[name] = { name = name, num = n } end
    function tick(s, each) for _ = 1, s * 10 do NOW = NOW + 0.1 if each then each() end CFG.slow.update(NOW) end end''')
    L.execute(code); L.execute("tick(1)"); return L
def rate(L): return round(L.eval("RATE.ExternalWalkSpeedRate"), 3)
def n(L, k): return L.eval("CFG.slow.n." + k)
def clean(L): return n(L, "errors") == 0 or print("     ", L.eval("CFG.slow.last_error"))

L = game(); L.execute('V = object("100_FlashBack01_StartEffect") script(V, 0.8) tick(60)'); ok(rate(L) == 0.8, "a vision that still runs keeps its slow walk")
L.execute("V.on = false tick(3)"); ok(rate(L) == 0.8, "its script goes off: the level gets its time first"); L.execute("tick(4)"); ok(rate(L) == 1 and n(L, "put_back") == 1 and clean(L), "then the speed is put back")
L = game(); L.execute('V = object("100_FlashBack01_StartEffect") script(V, 0.8) tick(5) V.on = false tick(2) script(V, 1) tick(20)'); ok(n(L, "put_back") == 0 and n(L, "by_level") == 1 and clean(L), "the level restores it itself: nothing is done")
L = game(); L.execute('V = object("100_FlashBack01_StartEffect") script(V, 0.8) V.on = false SCENE = "a cutscene is playing" tick(60)'); ok(rate(L) == 0.8, "not during a scene"); L.execute("SCENE = nil DOWN = 1 tick(20)"); ok(rate(L) == 0.8, "nor while I am down"); L.execute("DOWN = 0 tick(7)"); ok(rate(L) == 1, "but after it")
L = game(); L.execute('PEER, CFG.slow.peer = false, nil V = object("100_FlashBack01_StartEffect") script(V, 0.8) V.on = false tick(60)'); ok(rate(L) == 0.8, "nobody else in the game: untouched")

areas = '''A = {} for i, nm in ipairs({ "600_PlSpeed_Down", "600_PlSpeed_Down2", "600_PlSpeed_Down3" }) do A[i] = object(nm) A[i].inside = true end
IN3, OUT3 = object("FsmAreaIn_PlSpeed_Down3", A[3]), object("FsmAreaOut_PlSpeed_Down3", A[3]) '''
L = game(); L.execute(areas + "script(IN3, 0.2) tick(60)"); ok(rate(L) == 0.2, "standing in the areas before the stairs: slow"); L.execute("for i = 1, 3 do A[i].on = false end tick(7)"); ok(rate(L) == 0.9 and clean(L), "the step switches them off with me inside: the house's own 0.9")
L = game(); L.execute(areas + "script(IN3, 0.2) tick(3) A[3].inside = false script(OUT3, 0.35) tick(30)"); ok(rate(L) == 0.35, "out of the innermost, still in the next: 0.35 is meant"); L.execute("A[1].inside = false A[2].inside = false tick(7)"); ok(rate(L) == 0.9, "out of all three (moved away): 0.9")
L = game(); L.execute(areas + "A[1].inside = nil script(IN3, 0.2) tick(60)"); ok(rate(L) == 0.2, "an area that cannot be read: left alone")

z = 'V, E = object("200_FlashBack02_StartEffect"), object("200_FlashBack02_AfterEvent") Z = object("PlayerSpeedControl", V) Z.zone = true '
L = game(); L.execute(z + "zone(Z, 0.5, 0.5, true) tick(20) zone(Z, 0.5, 0.5, false) V.on = false tick(20)"); ok(rate(L) == 0.5, "the second vision: its end script still waits, 0.5 is meant"); L.execute("E.on = false tick(7)"); ok(rate(L) == 1 and L.eval("Z.zone") is True and clean(L), "both off: back to 1, the zone I have left is not touched")
L = game(); L.execute(z + "V.on, E.on = false, false tick(8, function() if Z.zone then zone(Z, 0.5, 0.5, true) end end)"); ok(rate(L) == 1 and L.eval("Z.zone") is False and n(L, "zone_off") == 1, "still in the zone of a vision that is over: the zone is switched off")
L = game(); L.execute('Z = object("PlayerSpeedControl", object("900_EngineRoomEvelineActiveMessage")) tick(20, function() zone(Z, 0.4, 1, true) end)'); ok(rate(L) == 0.4, "walking up to Eveline: slow while in her zone"); L.execute("tick(9)"); ok(rate(L) == 1, "the zone went away with me in it: 1")

L = game(); L.execute('V = object("20_FB_StartEffect_2ndBattleA") script(V, 0.6) V.on = false tick(30)'); ok(rate(L) == 0.6, "no story step known: left alone"); L.execute('story("c04_3_Main", 20) tick(30)'); ok(rate(L) == 0.6, "the mine at step 20: meant"); L.execute('story("c04_3_Main", 30) tick(7)'); ok(rate(L) == 1, "at 30 it is over")
L.execute('script(object("30_FB_StartEffect_3ndBattle"), 0.8) tick(30)'); ok(rate(L) == 0.8, "the third vision at 30: meant"); L.execute('story("c04_3_Main", 50) tick(7)'); ok(rate(L) == 1 and clean(L), "at 50 it is over")
L = game(); L.execute('story("c04_1_MainFlow", 100) script(object("50_FlashBack01End_andMessage"), 0.7) tick(130)'); ok(rate(L) == 0.7 and n(L, "long") == 1, "the long slow walk on the ship is meant (and noted)"); L.execute('story("c04_1_MainFlow", 200) tick(7)'); ok(rate(L) == 1, "after it, 1")

L = game(); L.execute('script(object("Something_else"), 0.3) tick(90)'); ok(rate(L) == 0.3 and n(L, "unknown") == 1, "a script that is not in the table: only reported")
L = game(); L.execute('STICKY = 0.6 V = object("210_PlayerSpeed_1") V.on = false script(V, 0.6) tick(90)'); ok(L.eval("PUTS") == 3 and n(L, "gave_up") == 1, "it does not take: three tries, then left alone")
L = game(); L.execute('script(object("210_PlayerSpeed_1"), 0.6) tick(3) ADDR = 2 set(1) tick(3) set(0.6) tick(40)'); ok(rate(L) == 0.6 and L.eval("CFG.slow.cur.by") == "?", "a new player object: the old script does not count any more")
L = game(); L.execute('script(object("400_x"), 0.95) tick(20)'); ok(n(L, "slowed") == 0, "0.9 and more is no slow walk")
ok(src.count("pcall(CFG.slow.update, now)") == 1 and src.count("slow_walk = CFG.slow and CFG.slow.report()") == 1 and L.eval("CFG.slow.report().on") is True, "it is run once a frame and is in the report")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
