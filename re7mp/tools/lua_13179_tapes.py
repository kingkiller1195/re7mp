# 13.179: Bedroom's things (CFG.bedroom.M) and what is each player's own there, the scripts of Daughters, its end, its lighter and clothes, Nightmare's scrap.
# Two made-up games side by side. The steps of every machine (below) are taken from the level's files of Banned Footage: name:flags>next step it goes to by itself.
# S the step it starts in, W it waits (a press, another machine), P it takes hold of the player of its game (a move, a scene, a screen, the inventory), T a text. Run: py -3.12 tools/lua_13179_tapes.py
import pathlib
from lupa import LuaRuntime
BED = {
    'clocklock': 'newstate1E4DBED7:>Gimmick_Open_PauseStart SelectFailedSP2:T>DefaultState SelectFailedSP1:T>DefaultState SelectFailedSP:T>DefaultState Gimmick_Open_PauseStart:>Open_End newstate7ECCE7D0:>InventorySelect InventorySelect:P>SelectCancel SelectFailed:T>DefaultState SelectCancel:>DefaultState SelectSuccess:>newstate1E4DBED7 Open_End:> DefaultState:SW>newstate7ECCE7D0',
    'clockdoor': 'MotherCheckOK:SW>Open MotherCheckNG:W>Close Open:>MotherCheckNG Close:>MotherCheckOK',
    'clockpic': 'InteractTest:SW>SwingStart ItemGetEnd:>EndState EndState:> SwingStart:>ItemGetEnd',
    'drawerR': 'MotherCheckOK:SW>Open Open:>MotherCheckNG MotherCheckNG:W>Close Close:>MotherCheckOK',
    'drawerL': 'Open1:>Text1 Closed1:SW>Open1 Closed2:W>Open2 Open2:>Opened Opened:W>Close Close:>Text Text:T>Opened Text1:T>Closed2',
    'platehand': 'StartState:SW>InteractZoom_Wait_ItemGet ItemGet_End:> InteractTest_ItemGet:W>InteractPause Item_DropDown:>InteractTest_ItemGet InteractZoom_Wait_ItemGet:>Item_DropDown InteractPause:>ItemGet_End',
    'bedhand': 'ItemOffState:S> ItemOn:>ItemOnState ItemOnState:> ItemOff:>ItemOffState',
    'bed': 'StartState_AfterItemGet:W>InteractOff StartState_BeforeItemGet:SW>StartState_AfterItemGet InputFailed:>StartState_AfterItemSet NumberInput:P>InputSuccess InputSuccess:W>InteractTest_BedClose ItemSet:>NumberInput InteractTest_BedClose:W>FsmStateCheck_BedCloseStart FsmStateCheck_BedCloseStart:W>InteractTest_BedOpen InteractOff:>InventorySelect InventorySelect:P>SelectCancel SelectFailed:T>StartState_AfterItemGet SelectCancel:T>StartState_AfterItemGet SelectFailed1:T>StartState_AfterItemGet InteractTest_BedOpen:W>InputSuccess StartState_AfterItemSet:W>InteractOff_Puzzle InteractOff_Puzzle:>NumberInput',
    'bookhand': 'InteractTest_End:SW>BloodEff EndState:> BloodEff:>EndState',
    'rack': 'SelectFailed:T>InteractTest_ItemSet Cancel:T>InteractTest_ItemSet InventorySelect:P>Cancel InteractOff:>StateCheck_AfterIgnition InteractTest_ItemSet:W>InteractOff SelectSuccess1:>InteractTest_ItemGet1 InteractTest_ItemGet1:SW>ItemOff1 InteractTest_ItemGet3:W>InteractOff_Item3 SelectSuccess3:>InteractTest_ItemGet3 ItemOff1:>InteractTest_ItemSet ItemOff3:>InteractTest_ItemSet SelectFailed1:P>SelectFailed1_Text SelectFailed1_Text:T>InteractTest_ItemSet GetItem3:P>ItemOff3 InteractOff_Item3:>GetItem3 InteractOff_Item2:>GetItem2 GetItem2:P>ItemOff2 ItemOff2:>InteractTest_ItemSet SelectSuccess2:>SelectSuccess2_2 InteractTest_ItemGet2:W>InteractOff_Item2 InventorySelect_AfterIgnition:P>Cancel StateCheck_AfterIgnition:W>InventorySelect SelectSuccess2_2:>InteractTest_ItemGet2',
    'stove': 'InteractTest_ItemSet:W>InteractOff InteractOff:>InventorySelect InventorySelect:P>Cancel Cancel:>InteractTest_ItemSet SelectFailed:T>InteractTest_ItemSet SelectSuccess:P>FsmStateSet_ItemGet2 FsmStateSet_ItemGet2:>EndState InteractIgnitionOff:S> EndState:>',
    'stoveoff': 'InteractIgnitionOff:S> SelectFailed:T>InteractTest_ItemSet Cancel:>InteractTest_ItemSet InventorySelect:P>Cancel InteractOff:>InventorySelect InteractTest_ItemSet:W>InteractOff SelectSuccess:T>InteractTest_ItemSet',
    'insects': 'StartState:SW>EffPaly1 EndState:> EffPaly1:>EffPaly2 EffPaly2:>EffPaly3 EffPaly3:>EndState',
    'bottle': 'StateCheck:SW>wait wait:>Break Break:>EndState EndState:>',
    'tapebox': 'Open:P>OpenState OpenState:> OpenStart:>Open DfaultState:S>',
    'shadow1': 'InteractTest_Puzzle:SW>InteractOff InteractOff:>InventorySelect InventorySelect:P>Cancel Cancel:>InteractTest_Puzzle SelectFailed:T>InteractTest_Puzzle Puzzle:P>PuzzleClear ItemSet:>EndState EndState:> PuzzleClear:>ItemSet SelectSuccess:>Puzzle',
    'shadow2': 'SelectFailed:T>InteractTest_Puzzle Cancel:>InteractTest_Puzzle InventorySelect:P>Cancel InteractOff:>InventorySelect InteractTest_Puzzle:SW>InteractOff EndState:> PuzzleClear:>ItemSet ItemSet:>EndState SelectSuccess:>Puzzle Puzzle:P>PuzzleClear',
    'hookA': 'InteractTest_LanternGet:W>InteractTest_LanternSet InteractTest_LanternSet:SW>Interact_Off InventorySelect:P>Cancel SelectFailed:T>InteractTest_LanternSet Cancel:>InteractTest_LanternSet LanternOn:>InteractTest_LanternGet Interact_Off:>InventorySelect SelectSuccess:>LanternOn NoInteract:> newstate80BFA716:>', # (13.180)
    'hookB': 'InteractTest_LanternGet:W>InteractTest_LanternSet InteractTest_LanternSet:SW>Interact_Off InventorySelect:P>Cancel SelectFailed:T>InteractTest_LanternSet Cancel:>InteractTest_LanternSet LanternOn:>InteractTest_LanternGet Interact_Off:>InventorySelect SelectSuccess:>LanternOn NoInteract:> newstate80BFA716:>',
    'lightbox': 'InteractTest:SW>InteractOff SelectFailed:T>InteractTest InteractOff:>InventorySelect InventorySelect:P>SelectCancel SelectCancel:>InteractTest wait:>LanternSet LanternSet:W>InteractTest SelectSuccess:>wait',
    'dial': 'InteractTest:SW>Puzzle Puzzle:P>EndEvent EndEvent:> EndState:> DialOff:>EndState wait:>DialOff',
    'frame1': 'NoPic:SW>SystemSet_InteractPauseOn SystemSet_InteractPauseOn:>InventorySelect InventorySelect:P>Cancel Cancel:>NoPic SelectFailed:T>NoPic SelectSuccessA:>InteractTestA wait:>NoPic SelectSuccessB:>InteractTestB SelectSuccessC:>InteractTestC InteractTestA:W>wait InteractTestB:W>wait InteractTestC:W>wait',
    'corkAA': 'StartState:SW>InteractOff InteractOff:>InventorySelect InventorySelect:P>SelectCancel SelectCancel:T>StartState SelectFailed:T>StartState OpenerOn:>Gimmick_Open Gimmick_Open:>FsmStateSet_LanternHook EndState:> FsmStateSet_LanternHook:>EndState SelectSuccess:>OpenerOn',
    'me': 'BedIn:P>BetInFinish BedOut:P>End LockArm:P>LockEnd UnLockArm:P>UnLockEnd BedLoop:P> LockEnd:>BedLoop UnLockEnd:>BedOut End:> Eat1:P>check Eat2:P>check Nusea:P>BedLoop NotItemUnLockArm:P>UnLockEnd NuseaDead:P>BedDead check:>NuseaDead BedDead:> UnLockArmTry:P>UnLockArmTryFinish BetInFinish:>BedLoop newstate869CDA9A:S> UnLockArmTryFinish:>BedLoop UnLockArmFirst:P>UnLockEnd',
}
ROWS = {
    '300_Mother_Appear_Last_DoorInteract': 'Interact:W>newstate8E767841 newstate8E767841:>BlackOut DoorInteract:S>Interact Loop:P> Scream:>newstate7D27B36A KnifeNG:P>Dead KnifeOK:P>Loop Dead:> newstate4BC17E86:>Scream newstate7D27B36A:>KnifeOK BlackOut:>newstate4BC17E86',
    '350_em3102_MegAcrossCorridor': 'newstate63E43B10:W>newstate865B4D5A newstate1885499:>SetDoor newstate865B4D5A:>newstateDB669BAC newstateDB669BAC:>End End:> newstateD9798645:>newstateCC7D1221 newstateCC7D1221:>newstate1885499 SetDoor:>newstate63E43B10 newstate212ED48A:SW>newstateD9798645',
    '620_Em3102_Controll_AfterBathRoom': 'newstateB218CEA7:SW>MegActivateOff MegActivateOff:>newstate69E1C1E7 newstate69E1C1E7:>MegActivateOn MegActivateOn:>newstate4040ADBF TriggerInTest:W>newstate6077583C newstate228C5C25:>MegActivateOff newstate4040ADBF:>TriggerInTest MegActivateOff#2:>End End:> newstate6077583C:>newstate228C5C25',
    'Fsm_Em3102_Controll_Corridor': 'newstate51A57F42:W>MegStart MegStart:>newstate622E610 MegChaseStart:>newstate7637AD9E newstate622E610:>MegChaseStart newstate7637AD9E:>MegVoice MegVoice:T>newstateC150D9A2 newstateCFF4F5B6:> newstate5EC7EDBE:T>newstateCFF4F5B6 newstateC150D9A2:>newstate5EC7EDBE newstate40825AF6:PS>newstate51A57F42',
    'Fsm_Em3002_Controll_Corridior': 'newstateFEBADB18:W>newstate69E8AE6F newstate633A3CD9:>ActiveON newstate69E8AE6F:>KyoutouStart ActiveON:>newstateCD1CE998 newstateCD1CE998:>newstateFEBADB18 KyoutouStart:> :> ActiveOFF:S>newstate633A3CD9',
    'Fsm_Em3002_Controll_BeforeGarage': 'JackStanby:W>ActiveON newstate6450E74B:>JackStanby newstate29DC6EF4:> ActiveON:>newstate29DC6EF4 newstateCA191670:SW>JackOff JackOff:>newstate6450E74B End:>',
}
root = pathlib.Path(__file__).parent.parent
src = (root / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += c is not True; print("ok   " if c is True else "FAIL ", what)
def steps(text): return {w.split(":")[0]: w.split(":")[1].split(">") for w in text.split() if w.split(":")[0]}
BED = {k: steps(v) for k, v in BED.items()}; ROWS = {k: steps(v) for k, v in ROWS.items()}
for k in ("frame2", "frame3"): BED[k] = BED["frame1"]
for k in ("corkAB", "corkBA", "corkBB"): BED[k] = BED["corkAA"]
block = cut("CFG.bedroom.M = {", "\nCFG.bedroom.HERS = {}")
GAME = '''NOW, SENT, CH, PEER, GUARD = 100, {}, 29, true, nil
 os = { clock = function() return NOW end } function say(t) LAST = t end function peer_present() return PEER end function net_send(k, m) SENT[#SENT + 1] = m end tracer = { crumb = function() end }
 CFG = { bedroom = { on = true, MSG = 80, CHAPTER = 29, n = { errors = 0 } }, story = { my_chapter = function() return CH end }, busy = {}, guard = { why = function() return GUARD end },
  gsync = { state = function(f) return f.st end, put = function(f, s) f.puts = (f.puts or 0) + 1 return PUT(f, s) end, shut_padlocks = function() SHUT = true end } }'''
class Game:
    def __init__(s, chapter=29):
        s.L = LuaRuntime(); s.L.execute(GAME); s.L.globals().CH = chapter
        s.trod = []; s.L.globals().PUT = s.put; s.L.execute(block); s.B = s.L.eval("CFG.bedroom"); s.m = {}
        s.L.execute("REL = 0 function mk(st) return { st = st, add_ref = function() end, release = function() REL = REL + 1 end } end")
        s.reset()
    def reset(s):
        s.m = {}; s.L.execute("LIST = {}")
        for id_, u in s.B.M.items():
            k = u.k; f = s.L.eval("mk")(next(n for n, v in BED[k].items() if "S" in v[0])); s.m[k] = f; f.key = k
            s.L.eval("function(u, f, a) LIST[#LIST + 1] = { u = u, addr = a, fsm = f, x = 1, z = 1 } end")(u, f, str(id(f)) + k)
        s.L.execute("CFG.bedroom.found(LIST)")
    def put(s, f, step):
        assert step in BED[f.key], (f.key, step)
        f.st = step; s.trod.append((f.key, step)); return True
    def run(s):  # the machines go on by themselves, one step each
        for k, f in s.m.items():
            fl, nx = BED[k][f.st]
            if not set(fl) & set("WPS") and nx: f.st = nx; s.trod.append((k, nx))
    def act(s, k, *path):  # my player does it: these steps, one after the other
        for st in path: assert st in BED[k], st; s.m[k].st = st; s.tick()
    def tick(s):
        s.L.execute("NOW = NOW + 0.1"); s.L.execute("CFG.bedroom.follow(NOW)")
    def ph(s, k): r = s.B.mach[k]; return r.ph
def both(a, b, n=30):
    for _ in range(n):
        for x in (a, b): x.run(); x.tick()
        for x, y in ((a, b), (b, a)):
            for m in list(x.L.globals().SENT.values()):
                assert len(m) < 60; y.L.eval("function(m) local t, p = m:match('^m|([%w_]+)|(%w+)$') CFG.bedroom.follow_heard(t, p) end")(m); x.log.append(m)
            x.L.execute("SENT = {}")
def pair():
    a, b = Game(), Game(); a.log, b.log = [], []; both(a, b, 2); return a, b
def forced(g, start=0): return [t for t in g.trod[start:] if set(BED[t[0]][t[1]][0]) & set("PT") and t[1] not in ("Text1",)]
# --- the table against the level's files
G = Game(); miss = []
for id_, u in G.B.M.items():
    st = BED[u.k]
    miss += [(u.k, s) for s in list(u.of.keys()) + list(u.at_it.keys()) if s not in st]
    for p, v in (u.set or {}).items():
        for s in ([v] if isinstance(v, str) else list(v.values())):
            if s not in st or u.of[s] != p: miss.append((u.k, "set", p, s))
            if "P" in st.get(s, ["P"])[0] or "T" in st[s][0]: miss.append((u.k, "takes the player", s))
            n = s
            for _ in range(9): # where it goes from there by itself: never through a step of the player, and it stays in that phase
                if set(st[n][0]) & set("WS") or not st[n][1]: break
                n = st[n][1]
                if "P" in st[n][0]: miss.append((u.k, "runs into the player", s, n))
            if u.of[n] != p: miss.append((u.k, "ends elsewhere", s, n))
print(miss) if miss else None
ok(not miss and sorted(BED) == sorted(u.k for u in G.B.M.values()), "%d machines: every step is in the level's files, none that is set reaches a step that takes hold of the player" % len(BED))
ok(len(set(u.k for u in G.B.M.values())) == len(BED), "each has a name of its own")
# --- one does it, the other's follows
DO = [("clocklock", ["newstate7ECCE7D0", "InventorySelect", "SelectSuccess"], "open"), ("clockdoor", ["Open"], "open"), ("clockdoor", ["Close"], "shut"), ("clockdoor", ["Open"], "open"), ("clockpic", ["SwingStart"], "gone"),
    ("drawerR", ["Open"], "open"), ("drawerR", ["Close"], "shut"), ("drawerL", ["Open1"], "first"), ("drawerL", ["Open2"], "open"), ("platehand", ["InteractZoom_Wait_ItemGet", "Item_DropDown"], "down"), ("platehand", ["InteractPause"], "gone"),
    ("bedhand", ["ItemOn"], "on"), ("bed", ["InventorySelect", "ItemSet", "NumberInput"], "hand"), ("bed", ["InputFailed"], "hand"), ("bed", ["InteractOff_Puzzle", "NumberInput", "InputSuccess"], "open"),
    ("bed", ["FsmStateCheck_BedCloseStart", "InteractTest_BedOpen"], "shut"), ("bed", ["InputSuccess"], "open"), ("bookhand", ["BloodEff"], "gone"), ("rack", ["ItemOff1"], "none"), ("rack", ["InventorySelect", "SelectSuccess2"], "stove"),
    ("rack", ["InteractOff_Item2", "GetItem2", "ItemOff2"], "none"), ("rack", ["SelectSuccess3"], "fuel"), ("stove", ["InteractTest_ItemSet"], "ready"), ("stove", ["InventorySelect", "SelectSuccess", "FsmStateSet_ItemGet2"], "lit"),
    ("insects", ["EffPaly1"], "gone"), ("bottle", ["Break"], "broken"), ("tapebox", ["OpenStart", "Open", "OpenState"], "open"), ("shadow1", ["InventorySelect", "SelectSuccess", "Puzzle", "PuzzleClear"], "done"),
    ("shadow2", ["Puzzle", "PuzzleClear"], "done"), ("dial", ["Puzzle", "wait"], "open"), ("frame1", ["InventorySelect", "SelectSuccessA"], "A"), ("frame1", ["wait"], "none"), ("frame1", ["SelectSuccessB"], "B"), ("frame3", ["SelectSuccessC"], "C"),
    ("corkAB", ["InventorySelect", "SelectSuccess"], "out")]
a, b = pair(); wrong = []
for i, (k, path, want) in enumerate(DO):
    x, y = (a, b) if i % 2 == 0 or k in ("bed", "rack", "frame1", "stove") else (b, a)
    s0 = len(y.trod); x.act(k, *path)
    if k == "insects": pass
    both(x, y, 40)
    if y.ph(k) != want or x.ph(k) != want or forced(y, s0): wrong.append((k, path, want, x.ph(k), y.ph(k), forced(y, s0)))
print(wrong) if wrong else None
ok(not wrong, "%d things done in turn by one or the other: the same in both, and nobody else is put into a move, a screen or a text" % len(DO))
# (13.180) the light box opens when the tape is cut, and the lantern: each has their own
x, y = pair(); x.act("tapebox", "OpenStart", "Open"); both(x, y, 1) if False else y.tick(); ok(y.ph("tapebox") == "shut" and not list(x.L.globals().SENT.values()), "the knife is put to the tape: nothing opens for the other one yet")
x, y = pair(); x.act("lightbox", "SelectSuccess"); x.act("lightbox", "LanternSet"); both(x, y, 8); ok(y.m["lightbox"].st == "LanternSet" and y.ph("lightbox") == "on", "I put my lantern into the light box: it shines for the other one")
x.act("lightbox", "InteractTest"); both(x, y, 8); ok(y.ph("lightbox") == "off", "and is gone there when I take it out")
x, y = pair(); y.act("hookA", "InteractTest_LanternSet"); both(x, y, 5); y.act("hookA", "SelectSuccess"); both(x, y, 8); x.act("hookA", "InteractTest_LanternSet"); both(x, y, 8)
x.act("hookA", "SelectSuccess"); both(x, y, 8); y.act("hookA", "InteractTest_LanternSet"); both(x, y, 8)
ok(x.ph("hookA") == "on" and y.ph("hookA") == "off", "both have hung one up: who takes one down leaves the other one's where it is")
x, y = pair(); ok(x.ph("hookA") == "off" and y.ph("hookA") == "off", "nothing moves by itself")
ok(b.B.mach.drawerL.st == "Opened" and a.m["drawerL"].st == "Opened", "the drawer's text is not read out for the other one")
n = len(a.log) + len(b.log); both(a, b, 60); ok(len(a.log) + len(b.log) == n and n <= len(DO) + 8, "no echo: %d words for %d deeds, then silence" % (n, len(DO)))
ok(a.B.n.follow_failed == 0 and b.B.n.follow_failed == 0 and a.B.n.errors == 0, "no step refused")
# --- I am at it myself, or in bed
a, b = pair(); b.act("bed", "InventorySelect", "ItemSet", "NumberInput"); both(a, b, 10); a.act("bed", "InputSuccess"); both(a, b, 30)
ok(b.m["bed"].st == "NumberInput", "I am at the numbers: my screen stays"); b.m["bed"].st = "InputFailed"; both(a, b, 30); ok(b.ph("bed") == "open", "and when I leave it the bed opens")
b.m["me"].st = "BedLoop"; b.tick(); a.act("bed", "FsmStateCheck_BedCloseStart"); both(a, b, 30); ok(b.ph("bed") == "open", "I lie in the bed: it does not move under me")
b.m["me"].st = "End"; both(a, b, 10); ok(b.ph("bed") == "shut", "it does when I am out")
a, b = pair(); b.m["dial"].st = "Puzzle"; b.tick(); a.act("dial", "wait"); both(a, b); ok(b.ph("dial") == "open" and b.L.globals().SHUT is True, "I am at the dial: it is shut and the door is free")
# --- she put the room back; a load
a, b = pair(); a.act("tapebox", "OpenState"); both(a, b); a.log.clear(); a.reset(); a.tick(); both(a, b); ok(a.log == [] and b.ph("tapebox") == "open" and a.ph("tapebox") == "shut", "a load or a room put back tells nothing")
b.act("tapebox", "DfaultState"); b.log.clear(); both(a, b); ok(b.log == [], "what only goes one way is never told back")
a.L.execute("CFG.busy.busy = true CFG.bedroom.pend = { tapebox = { p = 'open', at = NOW } } CFG.bedroom.follow(NOW)"); ok(a.L.eval("next(CFG.bedroom.mach) == nil and next(CFG.bedroom.pend) == nil and REL > 0"), "while it loads nothing is held or remembered")
o = Game(31); o.L.execute("CFG.bedroom.follow(NOW) CFG.bedroom.follow_heard('bed', 'open')"); ok(o.L.eval("next(CFG.bedroom.pend) == nil and CFG.bedroom.own_use('fsm_eatstand<sm9442_badfood02c_eat@1,1,1') == nil and CFG.bedroom.copies('masterkey') == false"), "in another chapter it does nothing")
# --- used items (the keys as they stand in the reports)
P = lambda k: G.L.eval("CFG.bedroom.own_use")(k.lower())
ok(all(P(k) for k in ("Fsm_EatStand<sm9442_BadFood02C_Eat@-13.0,5.1,5.7", "Fsm_EatSit<sm9442_BadFood02C_Eat@-13.0,5.1,5.7", "InteractBedOut<NormalInteract@-13.1,5.1,5.2", "SetPic1<sm2365_HintPicturePlate01A_SetPic@-6.0,5.7,4.3",
    "Fsm_PuzzleSet1_LanternHook<sm2343_ShadowPuzzle04A_Puzzle@1.0,1.0,1.0", "sm2526_PinKeyPlate02A_Puzzle<sm9445_BedKingsize01A_Gimmick@1,1,1", "Fsm_sm2369_InventorySelect<sm2369_TapeShadowPuzzleBox01A_KnifeOpen@1,1,1",
    "sm2234_KeyPickLock02A_KeyLockSetPuzzleRoom<sm2510_Clock01B_Open@1,1,1", "Fsm_KeyLocked<sm9399_UnderFloorDoor02B_KeyLock@1,1,1", "ItemSet_AfterIgnition<Fsm_ItemSet@1,1,1")), "eating, the straps, the puzzles' screens: not repeated in the other game")
ok(bool(P("fsm_lanternonoff_a<sm2346_lanternhook01a_detailsearchitem_a@-13.6,5.5,3.7") and P("fsm_lanternset<sm2343_shadowpuzzle04a_puzzle@1,1,1")), "13.180: the lantern on its hook and in the light box: the machines tell it, not the used item")
ok(G.L.eval("CFG.bedroom.copies('lanternhooka') and CFG.bedroom.copies('masterkey') and not CFG.bedroom.copies('gimmickpicturea')"), "the halves and the snake key: one each; a painting: one for both")
ok(G.L.eval("CFG.bedroom.machine_place('PortableStove', 1.5, 1) and not CFG.bedroom.machine_place('PortableStove', 9, 1) and not CFG.bedroom.machine_place('GimmickOpener', 1, 1)"), "a stove off the rack is the rack's business")
# --- the level scripts' rows
L = LuaRuntime(); L.execute("CFG = { rope = {}, house = { FOAM = {} }, spawns = {} } state = { role = 'join' } GS = {}"); wrong = []
for name, st in ROWS.items():
    i = src.index('{ pat = "^%s$"' % name); j = src.index("\n    { pat = ", i); k = src.find("\n    --", i); j = min(j, k) if k > 0 else j
    u = L.eval(src[i:j].rstrip().rstrip(","))
    for w in ([u, u.start] if u.start else [u]):
        for f in (w.enter, w.only, w.done): wrong += [(name, s) for s in f.keys() if s not in st]
        if w.set not in st or w.done[w.set] is not True: wrong.append((name, "set", w.set))
        for s in w.only.keys(): wrong += [(name, "only is done", s)] if w.done[s] else []
    if "Em3" in name or "em3" in name:
        if L.eval("function(u) return u.busy() == true end")(u) is not True: wrong.append((name, "runs on the joiner"))
print(wrong) if wrong else None
ok(not wrong, "Marguerite's last scene and the five scripts of Daughters: every step is in the level's files; Jack and she are sent by the host only")
L.execute("state.role = 'host'"); ok(L.eval("function(u) return u.busy() == false end")(u), "the host does it")
# --- Daughters: whose is he in a scene, the flag of its end
L = LuaRuntime(); L.execute('''NOW, SAID = 10, {} function say(t) SAID[#SAID + 1] = t end CFG = { daughters = { CHAPTER = 32 }, story = { my_chapter = function() return 32 end, running_here = {} } } J = { name = "Em3002", go = { call = function(_, m) return m == "get_UpdateSelf" end } }''')
L.execute(cut("CFG.daughters.HIS, CFG.daughters.MOST_S", "\nCFG.daughters.CAUGHT_S = 45"))
ok(L.eval("CFG.daughters.own(J, 10) == false"), "no scene: he is the host's"); L.execute("CFG.story.running_here = { c07e46_00 = true }")
ok(L.eval("CFG.daughters.own(J, 11) == true and CFG.daughters.own({ name = 'Em3200' }, 11) == false"), "the bad ending: he is the scene's"); L.execute("CFG.daughters.own(J, 15) CFG.daughters.own(J, 16)")
ok(L.eval("#SAID == 1 and SAID[1]:find('NOT DRAWN') ~= nil"), "the report says once whether he is to be seen"); ok(L.eval("CFG.daughters.own(J, 200) == false"), "a scene that never ends lets go of him")
L.execute("CFG.story.running_here = { c07e44_01 = true }"); ok(L.eval("CFG.daughters.own(J, 300) == false"), "the endless loops do not count")
L = LuaRuntime(); L.execute("FG = {} CFG = {}"); L.execute("FG.DENY_WORDS = " + src[src.index("DENY_WORDS = {") + 13:src.index('"PCChannel" }')] + '"PCChannel" }'); L.execute(cut("function FG.allowed_name(nm)", "\nlocal function prefix_of"))
ok(L.eval("not FG.allowed_name('c07_4_Main_EndingEventEnd') and FG.allowed_name('c07_4_Main_KeyGetEventEnd') and FG.allowed_name('c07_4_Main_GetClothes')"), "the end of Daughters is each game's own, its other steps are shared")
# --- the lighter; the lists
ok("clothes = true," in cut("items.SHARE_NAMES = {", "items.SHARE_NAMES_NOTE") and 'items.copied((tostring(id):lower()' in src, "clothes one for both, Bedroom's copies are asked for")
L = LuaRuntime(); L.execute("function lamp(name) " + src[src.index("    local lamp = name:gsub"):].split("\n")[0] + " return lamp end")
ok(L.eval("not lamp('wp2180_Lighter01A_Z_Item') and not lamp('wp2180_Lighter01A_Item') and lamp('wp1210_Handgun_Light')"), "a lighter is no lamp")
ok("app.WeaponLighterAppend" in src and "CFG.bedroom.look_at(S, nm, par, addr, f, go)" in src and "CFG.bedroom.found, S.bed or {}" in src and "or (CFG.daughters and CFG.daughters.own(root, now))" in src, "all of it is wired")
# --- scrap
L = LuaRuntime(); L.execute('''NOW, N, ON = 100, 500, {} os = { clock = function() return NOW end } state = { role = "join" } function say() end function net_on(_, f) HEAR = f end CFG = { marg = { jobs = {} }, scrap = { MSG = 79, DRIFT_S = 1, LESS_S = 4, LEVEL_S = 15, n = { set = 0, heard = 0 }, live = function() return true end, count = function() return N end, change = function(by) N = N + by end } }
 function go(t, host) for _ = 1, t do NOW = NOW + 1 HEAR("t|" .. host) while #CFG.marg.jobs > 0 do table.remove(CFG.marg.jobs, 1)() end end return N end''')
L.execute(cut("net_on(CFG.scrap.MSG,", "\n-- (13.99, 25 Dec, the owner: \"don't forget"))
ok(L.eval("go(3, 700)") == 700, "the host has more: taken over at once"); ok(L.eval("go(3, 600)") == 700 and L.eval("go(3, 600)") == 600, "the host has less: only when it stays so")
L.execute("N, CFG.scrap.level_gave = 1100, NOW"); ok(L.eval("go(8, 600)") == 1100 and L.eval("go(4, 1100)") == 1100, "the wave's scrap came here first: not taken away again")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
