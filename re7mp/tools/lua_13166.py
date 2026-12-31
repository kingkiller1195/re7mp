# 13.166: the watch with the tracker on the other player's Mia (the ship's tape), my own character in Mia's parts and the tapes.
# Outside the game, with stand-ins (the watch's is the one of lua_1359_looks.py). Run: py -3.12 tools/lua_13166.py
import pathlib
from lupa import LuaRuntime
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
looks = (root / "tools/lua_1359_looks.py").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
def game(a): i = looks.index("L.execute('''" + a) + len("L.execute('''"); return looks[i:looks.index("''')", i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def watch(kids):
    L = LuaRuntime(); L.execute(game("NOW, SENT")); L.execute("mgr = { player_name = 'Pl2000' } WHO = 'mia' CFG.who = { playing = function() return WHO end } CFG.real = { model = 'Pl2000' }")
    L.execute(cut("CFG.watch = {", '\n----------------------------------------------------------------------------------------------\n-- (13.4, the owner: "the spiders')); L.execute(game("W = CFG.watch"))
    L.execute('''READY, HAS, MSG = true, false, {}
 local mk = gui gui = function(rt) local g = mk(rt) local old = g.call g.call = function(s, n, path, t) local p = old(s, n, path, t) if type(p) == "table" and p.call and not p.msg then p.msg = true local c = p.call
   p.call = function(q, m, v) if m == "set_Message" then MSG[path] = v return end return c(q, m, v) end end return p end return g end
 codex._IsEnableRadar, codex._DispRadarDist, codex._RadarNoiseLv = true, 128, 0
 for f, p in pairs({ _RadarRootPanel = "r/root", _RadarStatePanel = "r/state", _RadarCautionPanel = "r/caution", _RadarTargetDetectPanel = "r/detect", _RadarDistText = "t/1", _RadarDistTextApproach = "t/2", _RadarDistTextRecede = "t/3" }) do codex[f] = cache(p) end
 function player_object() return obj({ getComponent = function(_, t) if t == "app.PlayerStatus" then return obj({ get_hasGenomeCodex = function() return HAS end }) end end }) end
 KID.name = "pl2023" CFG.load = { part = function(m, n) MADE = m return { name = n, material = {} } end } CFG.body.make_part = function(k) local r = { name = k.name, go = {}, mc = KID.mc } CFG.body.kids[#CFG.body.kids + 1] = r return r end
 function hear(n, st) W.receive("w|1|STAGE|STAGE") W.receive("wh|500") W.receive("wr|" .. n .. "|" .. (st or "FOCUS|ENABLE|DEFAULT|DEFAULT")) end''')
    L.execute("CFG.body.kids = { " + kids + " }"); return L
L = watch('{ name = "pl2020_hand" }, KID')
L.execute("go(1)"); ok(L.eval('sent("^wr|128|DEFAULT|DEFAULT|DEFAULT|DEFAULT$")') == 1 and L.eval('sent("^w|1|")') >= 1, "I am the Mia with the tracker: my number and its panels are told")
L.execute("codex._DispRadarDist = 97 go(1) codex._RadarNoiseLv = 2 go(1)"); ok(L.eval('sent("^wr|97|")') == 1 and L.eval('sent("^wr|?|")') == 1 or L.eval('sent("^wr|%?|")') == 1, "it changes: told; while the game shows noise: told as such")
L.execute("hear(311) go(2)"); ok(L.eval('MSG["t/1"] == "311" and MSG["t/2"] == "311" and DISP.P["r/state"].st == "ENABLE" and DISP.P["r/root"].st == "FOCUS"') and "ui6010" in L.eval('TEX:call("get_ResourcePath")') and L.eval("MADE == nil and SCREEN == true"), "the model pack's watch on her arm: its own display, THEIR number (mine is 97)")
ok(L.eval('MINE.P["r/state"].st') == "DEFAULT", "my own watch is not touched")
L.execute("hear(290) go(1)"); ok(L.eval('MSG["t/1"]') == "290", "it follows them"); L.execute("hear('?') go(1) a = MSG['t/1'] seen = {} for _ = 1, 8 do go(1) hear('?') seen[MSG['t/1']] = true end n = 0 for _ in pairs(seen) do n = n + 1 end"); ok(L.eval("n > 2"), "noise there: random numbers here")
L.execute("W.receive('w|0') go(1)"); ok(L.eval("#CFG.body.kids == 2 and SCREEN == false and W.disp == nil"), "the tape is over: her part stays, the screen goes dark, not my number"); L.execute("hear(50) go(2)"); ok(L.eval('SCREEN == true and MSG["t/1"] == "50"'), "again: on again")
ok(L.eval("W.n.errors") == 0, "no errors (" + str(L.eval("W.last_error")) + ")")
L = watch('{ name = "pl2020" }'); L.execute("hear(200) go(12)"); ok(L.eval('MADE == "Character/Player/pl2000/pl2023/pl2023.mesh" and #CFG.body.kids == 2 and MSG["t/1"] == "200"'), "without the pack: the game's own watch is put on, with their number")
L.execute("W.receive('w|0') go(1)"); ok(L.eval("#CFG.body.kids") == 1, "and taken off with the tape")
L = watch('{ name = "pl2020" }'); L.execute("WHO, mgr.player_name, SENT = 'mia', 'Pl2100', {} go(6)"); ok(L.eval("#SENT") == 0, "the ship's own Mia has no watch: nothing is told"); L.execute("WHO, mgr.player_name, HAS = 'ethan', 'Pl0000', true go(1)"); ok(L.eval('sent("^w|1|")') == 1 and L.eval('sent("^wr")') == 0, "Ethan: his watch as before, no tracker")
L.execute("CFG.real.model = 'Pl0000' hear(5) go(2)"); ok(L.eval("MSG['t/1'] == nil"), "their body is not that Mia: no number on it")
# --- my own character
L = LuaRuntime(); L.execute('''PLAY, DLC, HMD = "ethan", false, true vrmod = { is_hmd_active = function() return HMD end }
 CFG = { busy = {}, body = { on_title = function() return false end }, dw = { ghost = {} }, armcut = { read_mine = function() return false end }, ids = { family = function(m) return m:lower() end },
  load = { KNOWN = {}, entry = function(m) return { body = m .. ".mesh", parts = {} } end }, who = { choice = "jack", playing = function() return PLAY end, in_dlc = function() return DLC end,
  entry = function(k) return k and { key = k, label = k, models = { k } } or nil end } } S = { on = true, vr = {}, bad = {}, BAD_MAX = 2, HEADS = {}, parts = function() end } P = {}
 function w(play, choice, dlc) PLAY, CFG.who.choice, DLC = play, choice or "jack", dlc == true return S.want(10, P) end''')
L.execute(cut("function S.want(now, player)", "\nfunction S.parts(player)"))
g = lambda x: L.eval("(w(" + x + "))")
ok(g("'ethan'") == "jack.mesh" and g("'mia'") == "jack.mesh" and g("'clancy'") == "jack.mesh", "the chosen character is shown as Ethan, as Mia and in Clancy's tape, with a headset on too")
ok(g("'mia', 'mia'") is None and g("'mia', 'ethan'") is None, "Mia as Mia, or nobody chosen: the game's own")
ok(g("'clancy', 'jack', true") is None and g("'chris', 'jack', true") is None and g("'other'") is None and g("nil") is None, "the DLCs' episodes, and before anybody is known: as before")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
