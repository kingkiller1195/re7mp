# 13.118: a story step taken over by number loses its flag, and the save falls back. Report 20261229-004244 played again with the real code: py -3.12 tools/lua_13118_steps.py [another re7mp.lua]
import pathlib, sys
from lupa import LuaRuntime
src = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i) + len(b)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
STEPS = [(600, "InsectFallBattleFinish"), (700, "PhonePickUp_InteractLanternDoor"), (800, "ApproachingInsectHole"), (900, "GoUpToWell"), (950, "FallHoleBeforeLongHandMargueriteBattle"),
    (1000, "LongHandMargueriteBattleFinish"), (1100, "GetLantern"), (1200, "SolveLanternGimmick"), (1300, "GetEvlineArm")]
def game(role):
    L = LuaRuntime(); L.execute('''T, ROLE, PEER = 100, "%s", true
os.clock = function() return T end net_on = function() end SENT = {} net_send = function(_, p) SENT[#SENT + 1] = p end SAID = {} say = function(t) SAID[#SAID + 1] = t end
state = { role = ROLE } peer_present = function() return PEER end tracer = { crumb = function() end } pstat = {} as_text = tostring json = {} sdk = {}
CFG = { busy = { busy = false }, guard = {}, opening = { title_now = function() return false end }, story = { my_chapter = function() return 5 end }, menu = {}, retry = { QUIET_S = 90 } }''' % role)
    L.execute(cut("CFG.sflags = {", "\nend -- do\n")); L.execute(cut("CFG.flow = {", "\nend -- do\n")); L.execute(cut("CFG.match = {", "\nend -- do\n"))
    L.execute('''FG, F, M = CFG.sflags, CFG.flow, CFG.match KEY = 1 FG.done, FG.baseline, F.on, F.mine_ch, M.on = true, true, true, 5, true
VAL = {} function flag(nm, v) local n = "c03_3_Main_" .. nm VAL[n] = v FG.order[#FG.order + 1] = n
    FG.vars[n] = { set = "c03_3_Main_Flag", val = v, recheck = 0, v = { call = function(_, m, x) if m:find("^set") then VAL[n] = x else return VAL[n] end end } } end
R = { key = KEY, name = "c03_3_MainFlow", num = 0, end_no = 1500, ctrl = { call = function(_, _, n) GAME = n end } } F.flows[KEY] = R
F.order = function() return { KEY } end F.read = function() if GAME then R.num, GAME = GAME, nil end end F.send_change = function() end
function go(s) for _ = 1, s * 4 do T = T + 0.25 M.update(T) FG.apply(T) FG.apply_off(T) FG.read_some(T) end end''')
    return L
# (GAME: the script knows the new number only when it reads again, as in the game)
def reload(L): # RE7's rule: the first step whose flag is off
    n = next((no for no, nm in STEPS if not L.eval("VAL")["c03_3_Main_" + nm]), 1400)
    L.execute(f"R.prev, R.num = R.num, {n}"); return n
def flags(L, off):
    for _, nm in STEPS: L.globals().flag(nm, nm not in off)
OFF = {"PhonePickUp_InteractLanternDoor", "ApproachingInsectHole", "GoUpToWell", "SolveLanternGimmick", "GetEvlineArm"}

h = game("host"); flags(h, OFF)
ok(reload(h) == 700, "the host's save as in the report (lantern found, five flags missing) loads at 700")
h.execute("F.peer[KEY] = { num = 1500, ch = 5, at = T }"); h.eval("go")(40)
ok(h.eval("R.num") == 1500, "pulled to the joiner's 1500")
ok(reload(h) == 1400, "saved and loaded again: the lantern and the arm stay done")

h = game("host"); flags(h, OFF); reload(h); h.execute("F.peer[KEY] = { num = 900, ch = 5, at = T }"); h.eval("go")(40)
ok(h.eval('VAL["c03_3_Main_GoUpToWell"]') is False and h.eval('VAL["c03_3_Main_SolveLanternGimmick"]') is False, "pulled to 900 only: the flags of 900 and later stay off, they are still to be played")
ok(reload(h) == 900, "... and the save stands at 900")

h = game("host"); flags(h, OFF); reload(h); h.execute("CFG.menu.open = false F.peer[KEY] = { num = 1500, ch = 5, at = T }"); h.eval("go")(3)
h.execute("FG.forget_after_load(T) CFG.retry.shared_at = T for n in pairs(VAL) do if n:find('PhonePick') then VAL[n] = false end end R.prev, R.num = 1500, 700 F.changed(R, T)"); h.eval("go")(20)
ok(h.eval("R.num") == 700, "a shared Retry puts the host back to 700: left alone at first"); h.eval("go")(30)
ok(h.eval("R.num") == 1500, "... and pulled again after 30 s, the joiner is still at 1500")
h = game("host"); flags(h, set()); h.execute("R.num = 1000 R.prev = 1200 CFG.retry.shared_at = T F.changed(R, T) F.peer[KEY] = { num = 1200, ch = 5, at = T }"); h.eval("go")(80)
ok(h.eval("R.num") == 1000, "a fall of what the host played itself is still not pulled after a shared Retry (12.166)")

j = game("join"); flags(j, set()); j.execute("R.num = 1500 FG.snap = { id = '1', why = 'load', on = {} } for _, n in ipairs(FG.order) do FG.snap.on[n] = not (n:find('Phone') or n:find('Solve') or n:find('Evline')) or nil end FG.snap_end('1', T)"); j.eval("go")(20)
ok(reload(j) == 1400, "the joiner at 1500 keeps the flags the host's list does not have")
j = game("join"); flags(j, set()); j.execute("R.num = 700 FG.snap = { id = '1', why = 'load', on = {} } for _, n in ipairs(FG.order) do FG.snap.on[n] = not n:find('Evline') or nil end FG.snap_end('1', T)"); j.eval("go")(20)
ok(j.eval('VAL["c03_3_Main_GetEvlineArm"]') is False, "a flag ahead of the joiner's own step is switched off as before (12.79)")
print("failed:", bad); sys.exit(bad > 0)
