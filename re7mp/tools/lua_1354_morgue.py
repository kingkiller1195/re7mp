# Checks of build 13.54, the morgue's cooler and grate, against a small stand-in of the game: py -3.12 tools/lua_1354_morgue.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''SENT = {} NOW = 100 FLAG = {} HERE = true os.clock = function() return NOW end function net_send(k, t) SENT[#SENT + 1] = t end function net_on() end function say() end
    function peer_present() return HERE end tracer = { crumb = function() end } sdk = { typeof = function(n) return n end } state = {} function scene_object() return SCENE end
    CFG = { mold = { items = function(a) return a end }, busy = { busy = false }, sflags = { not_now = function() return nil end }, flow = {}, miawalk = { flag = function(n) return FLAG[n] end } }'''

# 1. the key's tray: it rests in NotOpenInteract; "Open" leads to OpenInteract by itself, the press opens it
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(BASE); L.execute("function as_text(v) return tostring(v) end")
L.execute(cut("CFG.tray = {", "\nCFG.gtl = {"))
L.execute(cut("do\nlocal T, GT, U = CFG.tray, CFG.gtl, CFG.unstick\n", "\n----------------------------------------------------------------------------------------------\n-- the saved story timelines (the bathtub)") + "end")
L.execute('''ST, PRESSED, PUT, KEY = "NotOpenInteract", 0, 0, "sm1750_MoldedTray01A_ItemTray@1.0,2.0,3.0"
    local tray = { fsm = { call = function(_, m, a) if m:find("^getCurrent") then return ST end PUT = PUT + 1 ST = a == "Open" and "OpenInteract" or a end },
        isf = { call = function() PRESSED = PRESSED + 1 if ST == "OpenInteract" then ST = "OpenEnd" end end } }
    CFG.tray.find = function() return { [KEY] = tray } end
    function tick(n) for _ = 1, n do NOW = NOW + 0.5 CFG.tray.update(NOW) end end''')
st = lambda: L.eval("ST")
L.execute("tick(4) CFG.tray.on_message('t|OpenEnd||' .. KEY, NOW) tick(60)"); ok(st() == "NotOpenInteract" and L.eval("PRESSED") == 0, "the puzzle not solved here and the story not past it: the tray is left alone")
L.execute("FLAG.c03_2_Main_OpenTrayInWorkshopKey = true tick(8)"); ok(st() == "NotOpenInteract", "the game's own check gets some seconds first")
L.execute("tick(20)"); ok(st() == "OpenEnd" and L.eval("PUT") == 1 and L.eval("PRESSED") == 1, "then it is half opened once and pressed once")
L.execute("tick(30)"); ok(L.eval("PRESSED") == 1 and L.eval("#SENT") == 0 and L.eval("next(CFG.tray.want)") is None, "nothing more, and nothing told back")
L.execute("ST = 'OpenInteract' CFG.tray.last = {} tick(4) CFG.tray.on_message('t|OpenEnd||' .. KEY, NOW) tick(4)"); ok(st() == "OpenEnd" and L.eval("PUT") == 1, "half open already: only the press (13.53)")
L.execute("ST = 'OpenInteract' tick(30) SENT = {} ST = 'OpenEnd' tick(20)"); ok(L.eval("#SENT") == 1, "opened by my own press: told once")

# 2. the grate
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute(BASE); L.execute('''CFG.gsync = { n = { later_expired = 0 }, LATER_S = 120, END_KEEP_S = 600, SCENE_WAIT_S = 60, FOLLOW_S = 5, m = {} } GS = CFG.gsync GS.notes = {} function GS.note(t) GS.notes[#GS.notes + 1] = t end
    function GS.state(f) return f.st end function GS.put(f, s) f.st = s f.puts = (f.puts or 0) + 1 return true end function GS.end_only() end function GS.jack_follow() end function GS.scene_door() end
    TRIGGER = { on = true, call = function(s, m, v) if m == "set_UpdateSelf" then s.on = v end end } LOADED = true SCENE = { call = function(_, m, n) return LOADED and n == "400_Active_MoldeadSpawn_Souko" and TRIGGER or nil end }''')
row = cut('    { pat = "^sm9435_DuctCover01A_FallwithEM$"', "\n}\n")
L.execute("GS.RUN_ON = {" + row + "}")
L.execute(cut("function GS.ran_out(u, st)", "\n-- the player's parts under the TV chair")); L.execute(cut("function GS.run_on(name)", "\n-- (12.154, the owner: \"marguerite first encounter")); L.execute(cut("function GS.serve(key, list, now)", "\n    local cur = GS.state(r.fsm)") + "return GS.serve_run(key, r, list, now, GS.run_on(nm)) end")
L.execute('''K = "x/sm9435_DuctCover01A_FallwithEM" function hear() Q = { { from = "StartState", to = "GimmickStart", at = NOW } } end function serve() if #Q > 0 then GS.serve(K, Q, NOW) end GS.spend_tick(NOW) end''')
L.execute("hear() for _ = 1, 600 do NOW = NOW + 1 serve() end"); ok(L.eval("#Q") == 1, "the hallway not loaded for ten minutes: the step is kept")
L.execute("F = { st = 'StartState' } GS.m[K] = { fsm = F, name = 'sm9435_DuctCover01A_FallwithEM' } serve()"); ok(L.eval("F.st") == "GimmickStart" and L.eval("F.puts") == 1, "loaded: it falls")
L.execute("NOW = NOW + 2 serve()"); ok(L.eval("TRIGGER.on") is False and L.eval("next(GS.to_spend)") is None, "my own trigger is spent: a key of my own does not make it fall again")
L.execute("F.st = 'EndState' hear() serve()"); ok(L.eval("F.puts") == 1, "their second message changes nothing")
L.execute("F2 = { st = 'EndState' } GS.m[K] = { fsm = F2, name = 'sm9435_DuctCover01A_FallwithEM' } TRIGGER.on = true hear() serve() NOW = NOW + 2 serve()"); ok(L.eval("F2.puts") is None and L.eval("TRIGGER.on") is True, "mine fell by itself: left alone")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)