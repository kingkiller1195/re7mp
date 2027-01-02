# 13.159, the owner's list, chapter 1 (guest house): the new rules of the script, outside the game. Run: py -3.12 tools/lua_13159_ch1.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# the slow place where Jack crosses: a run is told as a walk
L = LuaRuntime(); L.execute('''NOW, SAYS = 0, true state = { local_pos = { x = 0, z = 0 } } CFG = { clip = { get = function() end }, slow = { on = true } }
 sdk = { typeof = function(t) return t end } function player_object() return { call = function() return { call = function() return SAYS end } end } end''')
L.execute(cut("CFG.run = { OWN_EVERY", "-- The other player: running or not (their bit"))
def runs(speed, slow): L.execute(f"CFG.slow.cur, CFG.slow.jog = {slow} for _ = 1, 40 do NOW = NOW + 0.1 state.local_pos.x = state.local_pos.x + {speed} * 0.1 R = CFG.run.mine(NOW, false) end"); return L.eval("R")
ok(runs(3.4, "nil, 0.9") and runs(2.3, "nil, 0.9"), "a run is a run, slow or not, outside a slow place")
ok(not runs(2.3, "{}, 0.65"), "running slowed to 0.65: a walk")
ok(runs(2.6, "{}, 0.75"), "0.75 (Zoe in Daughters) stays a run")

# the fuse cupboard: the chain goes when the cutters snap
L = LuaRuntime(); L.execute('''FRAME = 0 CFG = { jack = { BANK = 30 }, gmot = { rec = { m = { call = function() return { call = function() return FRAME end } end } } } } I = { n = {}, PEND_EVERY = 0.5, event = function(t) SAID = t end }''')
L.execute(cut("I.CUT_S, I.CUT_FRAME", "function I.apply_one(e, now)"))
new = lambda key="sm0250_ChainLocker01A_DrawerChainLock<c01@19.1,0.0,20.9", item="ChainCutter": L.execute(f"E = {{ key = '{key}', item = '{item}', t = 100 }}")
waits = lambda now: L.eval(f"I.cut_wait(E, {now})")
new(); ok(waits(100.1) and waits(103.7) and not waits(103.9), "no body shows the cut: 3.8 s after it began")
ok(L.eval("I.pend_at") < 103.7 and not waits(100.1), "looked at every 0.1 s, and once over it stays over")
new(); L.execute("CFG.gmot.cur = { bank = 30, id = 2 } CFG.jack.remote = { path = 'Animation/SetModel/sm0316/motlist/sm0316.motlist' } FRAME = 120"); a = waits(102.2); L.execute("FRAME = 182")
ok(a and not waits(103.2), "the body cuts: at the frame where the cutters snap")
new("ItemReaction<Item@11.3,-6.8,8.0"); ok(not waits(100.1), "the cell door in the basement goes at once, as before")
new(item="Fuse"); ok(not waits(100.1), "another item: at once")
a = src.index("if I.cut_wait(e, now, c) then return false end"); ok(src.index("function I.apply_one(e, now)") < a < src.index("CFG.prop.recent_set(lx, lz, now) end -- (12.18)"), "asked before the lock is marked as done")

# Mia's first leg, begun before the first look
L = LuaRuntime(); L.execute('''NOW, ST, LV, SENT, FORCED = 0, "Walk11", "newstate46851B8", {}, {} MF = { call = function() end } CFG = { gsync = { mia = { fsm = 1, hist = {} }, state = function(f) return f == 1 and LV or ST end } }
 function peer_present() return true end function net_send(_, t) SENT[#SENT + 1] = t end function say() end CFG.miawalk = {} ''')
L.execute(cut("CFG.npcwalk = { MSG = 41", "do\nlocal N = CFG.npcwalk") + "do " + cut("local N = CFG.npcwalk\n", "N.AFTER_MAX_S = 40").replace("local N", "N", 1) + " end")
L.execute('''N.NPCS = { N.NPCS[1] } N.fsm_of = function() return MF end N.index_of = function() return 0 end N.AFTER_MAX_S = 40 N.force = function(_, _, p, now, r) FORCED[#FORCED + 1] = p.to r.forced_at = now ST = p.to end
 function go(s) for _ = 1, math.floor(s * 10) do NOW = NOW + 0.11 N.update(NOW) end end''')
L.execute("CFG.gsync.mia.hist = { { from = 'PosCheck_EventEndPos', to = 'newstate46851B8', at = 0 } } go(2)")
ok(L.eval("#SENT") == 1 and L.eval("SENT[1]") == "Em2100|Loop10|Walk11|PosCheck_EventEndPos|newstate46851B8|0", "found on her first leg at the first look: told, once")
L.execute("ST = 'c01e00_20_em2000_000' go(1) ST = 'Walk21' go(1)"); ok(L.eval("#SENT") == 2 and L.eval("SENT[2]").startswith("Em2100|c01e00_20_em2000_000|Walk21"), "her later legs as before")
L.execute("N.st, SENT, ST = {}, {}, 'Walk31' go(1)"); ok(L.eval("#SENT") == 0, "a later leg found at the first look (a load) is not told")
leg = lambda: L.execute("N.pend = { Em2100 = { { from = 'Loop10', to = 'Walk11', lf = '', lt = '', at = NOW } } }")
L.execute("N.st, SENT, ST, LV = {}, {}, 'newstate1497637E', 'WaitEventEnd'"); leg(); L.execute("go(1)"); a = L.eval("#FORCED"); L.execute("LV = 'PosCheck_EventEndPos_Loop10' go(1)")
ok(a == 0 and L.eval("#FORCED") == 1 and L.eval("#SENT") == 0, "the other game takes it once her waking scene is over there, and does not tell it back")

# the knocking that began before it was seen waiting; and the bubbles
def house():
    L = LuaRuntime(); L.execute('''NOW, SENT, LINES, OBJ = 0, {}, {}, {} os = { clock = function() return NOW end } sdk = { typeof = function(t) return t end } function peer_present() return true end
 function net_send(_, t) SENT[#SENT + 1] = t end function new(name, st) local o o = { name = name, st = st, on = true, ex = 0, k = 0, armed = true } OBJ[name] = o
  o.call = function(_, m, v) if m == "get_Update" or m == "get_UpdateSelf" then return o.on elseif m == "set_UpdateSelf" then o.on = v elseif m == "getComponent(System.Type)" then return o.tr elseif m == "setExecute(System.Boolean)" then o.ex = o.ex + 1 o.st = "StateEnd" end end
  o.tr = { get_field = function(_, f) if f == "_IsOnColliderSet" then return o.armed end return o.k end, set_field = function(_, _, v) o.armed = v end } return o end
 BESIDE = true CFG = { npcwalk = { MSG = 41 }, gsync = { state = function(f) return f.st end, beside = function() return BESIDE end }, molded = { machine_with = function(g) return g end } }
 function scene_object() return { call = function(_, _, n) return OBJ[n] end } end
 H = { step = 500, due = {}, n = {}, bump = function(k) H.n[k] = (H.n[k] or 0) + 1 end, note = function(t) LINES[#LINES + 1] = t end, job = function(_, f) f() end, knock_quiet = function() end, knock_at_door = function() end, KNOCK = { AFTER = { 1 } } }
 new("600_SeKnockDoor_BathRoom", "state00") new("600_SeKnockDoor_CorridorArea", "State01") new("600_SeKnockDoor_ExitArea", "State01") new("600_sm0001_StopSeKnockDoor", "x") new("200_Gobogobo2", "s")
 function go(t) while NOW < t do NOW = NOW + 0.25 H.knocking(NOW) H.foam(NOW) end end''')
    L.execute(cut('H.KN = { NAMES', "-- (13.159, the owner's list: \"Bubble in water") + cut('H.FOAM = { GO', "-- (13.159) ONLY MEASURED")); return L
sent = lambda L: [str(x) for x in L.eval("SENT").values()]
late = "for n, o in pairs(OBJ) do if n:find('Knock') then o.on = {0} end end"
L = house(); L.execute(late.format("false") + " H.KN.idle = nil go(1)"); L.execute("H.step, H.KN.live = 600, NOW go(1.5)"); a = sent(L)
L.execute(late.format("true") + " OBJ['600_SeKnockDoor_CorridorArea'].st = 'StateEnd' OBJ['600_SeKnockDoor_BathRoom'].on = false go(3)")
ok(a == [] and sent(L) == ["KnockL|step|on||"], "switched off is not begun; begun before it was seen waiting: told")
L.execute("H.kn_heard('off') go(5)"); ok(L.eval("OBJ['600_sm0001_StopSeKnockDoor'].ex") == 1, "and their end, with its scraping, is done here")
L = house(); L.execute("OBJ['600_SeKnockDoor_CorridorArea'].st = 'StateEnd' H.step = 600 go(3)"); ok(sent(L) == [], "a save in which it is over: nothing is told")
L = house(); L.execute("H.step = 200 go(1) OBJ['200_Gobogobo2'].k = 1 go(3)"); ok(sent(L) == ["KnockL|step|foam||"], "the bubbles here: told once, as they begin")
L = house(); L.execute("H.step = 200 go(1) H.kn_heard('foam') go(2)"); a = L.eval("OBJ['200_Gobogobo2'].ex"); L.execute("H.kn_heard('foam') go(4)")
ok(a == 1 and L.eval("OBJ['200_Gobogobo2'].ex") == 1 and L.eval("OBJ['200_Gobogobo2'].armed") is False and sent(L) == [], "theirs: started here once, my own trigger is used up, not told back")
L = house(); L.execute("H.step, BESIDE = 200, false go(1) H.kn_heard('foam') go(14) BESIDE = true go(16)"); ok(L.eval("OBJ['200_Gobogobo2'].ex") == 0 and L.eval("OBJ['200_Gobogobo2'].armed") is True, "far away: left for my own walk in")

# the rows of the level's scripts
L = LuaRuntime(); L.execute("GS = {} CFG = { house = { FOAM = {} } } GS.beside = function() return BESIDE end GS.wake = function() end " + cut("GS.RUN_ON = {", "    -- (13.9999, 27 Dec, the owner: \"Little hatch") + "}")
L.execute("LIGHT, FOAM = GS.RUN_ON[1], GS.RUN_ON[2]")
ok(L.eval("('600_UnderGroundLight_OFF'):match(LIGHT.pat) ~= nil and LIGHT.enter.StateEnd and LIGHT.set == 'AdvancedEnd' and LIGHT.busy == nil"), "the light at the stairs: done here wherever I am")
L.execute("BESIDE = true"); a = not L.eval("FOAM.busy()"); L.execute("CFG.house.FOAM.k = 1"); ok(a and L.eval("FOAM.busy()"), "the bubbles' row is for an older build only: not a second time")
w = cut("items.SHARE_WORDS = {", "items.SHARE_EXCEPT"); ok('"driverslicense"' in w and "driverslicense" in "MiaDriversLicense".lower(), "Mia's licence is one for both")
raise SystemExit(1 if bad else 0)
