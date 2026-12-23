# Checks of 13.68's keypad at the trap room's door: py -3.12 tools/lua_1368_keypad.py (needs lupa). Two games side by side, each with the real script's code (cut out as in lua_1359_birthday.py) and a
# keypad, a panel machine and a door script that step the way the game's own do (read in app.InteractNumberLock and Fsm_Panel.fsm).
import os
here = os.path.dirname(os.path.abspath(__file__)); base = os.path.join(here, "lua_1359_birthday.py")
t = open(base, encoding="utf-8").read()
G = {"__file__": base, "__name__": "base"}; exec(compile(t[:t.index("# 1. the winding key")], base, "exec"), G)
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
WORLD = '''GS.seq = 0 GS.MSG = 40 GS.state = function(f) if not f then return nil end return (f.at:gsub("[^%w_]", "")) end
  sdk.find_type_definition = function(n) return n == "app.InteractNumberLock" and {} or nil end sdk.to_managed_object = function(v) return v end
  function hook_method(ty, m, pre, post) assert(ty == "app.InteractNumberLock" and m == "successCheck") PRE, POST = pre, post return true end
  L = { _IsDetailSearch = false, NowState = 0, ReturnSuccess = false, IsReturn = false, NumberLockMode = 0, _KeyWait = 0 }
  function L:get_field(k) assert(self[k] ~= nil, k) return self[k] end
  function L:set_field(k, v) assert(TURN, "written from the frame") assert(type(self[k]) == type(v), k) self[k] = v end
  PANEL = M("Start_PanelFinal", { Start_PanelFinal = false, InputNumber_Next = false, StateCheck_Success = false, ErrorText = false, InputNumber_2nd = false, InteractTest_AfterDeathEvent = false, InteractTest_AfterAllEnd = false, InteractTest_AfterEvent = false })
  local put = PANEL.call function PANEL:call(m, n) if m:find("^setCurrentState") then assert(TURN, "the machine was set from the frame") assert(not tostring(n):find("InputNumber"), "my player would be put at the panel") end return put(self, m, n) end
  DOOR = M("State00", { State00 = false }) MOVED = 0
  O("sm1731_LucasTouchpanel01A_Panel", { ["via.fsm.Fsm"] = PANEL }) O("sm2110_PinKey01A_InputNumber", { ["app.InteractNumberLock"] = L }) O("1000_BoxEmpty_DoorOpen", { ["via.fsm.Fsm"] = DOOR })
  -- the game: my player steps up, types, and one frame of the keypad and of the two machines
  function up(forced) MOVED = MOVED + 1 L.NumberLockMode = forced and 1 or 0 PANEL.at = forced and "InputNumber_2nd" or "InputNumber_Next" L.NowState, L.ReturnSuccess, L.IsReturn, L._IsDetailSearch = 1, false, false, true end
  function typed(right) if L.NowState ~= 2 then return false end PRE({ 0, L }) if L.NumberLockMode == 1 then L.ReturnSuccess = true elseif right then L.ReturnSuccess, L.NowState = true, 3 end POST() if L.NowState == 2 then L.NowState = 5 end return true end
  function frame() local n = L.NowState
    if L._IsDetailSearch then if n == 1 then L.NowState = 2 elseif n == 3 then L.NowState = 4 elseif n == 4 or n == 5 then L.NowState = 6 elseif n == 6 then L.NowState = 7
      elseif n == 7 then L._IsDetailSearch, L.IsReturn = false, true end end
    if L.IsReturn then L.IsReturn = false local forced = PANEL.at == "InputNumber_2nd"
      PANEL.at = L.ReturnSuccess and (forced and "InteractTest_AfterAllEnd" or "StateCheck_Success") or (forced and "InteractTest_AfterDeathEvent" or "Start_PanelFinal") end
    if PANEL.at == "StateCheck_Success" and DOOR.at == "State00" then DOOR.at = "State000" end
    NOW = NOW + 0.05 CFG.bday.update(NOW) turn() assert(not CFG.bday.last_error, CFG.bday.last_error) end
  function heard(m) local seq, key, n, from, to = m:match("^(%d+)|([^|]+)|(%d+)|([%w_]+)|([%w_]+)|?(%d*)$") assert(seq and key == CFG.bday.pad.KEY, m) CFG.bday.pad_heard(to) end'''
class Two:
    def __init__(s): s.g = [G["game"](), G["game"]()]; [L.execute(WORLD) for L in s.g]; s.run(2)
    def do(s, i, code): return s.g[i].execute("return " + code) if code[0] == "=" else s.g[i].execute(code)
    def run(s, n, lag=1):
        for _ in range(n):
            for L in s.g: L.execute("frame()")
            out = [list(L.eval("SENT").values()) for L in s.g]; [L.execute("SENT = {}") for L in s.g]
            for i in (0, 1):
                for m in out[i]: s.g[1 - i].globals().heard(m)
    def v(s, i, e): return s.g[i].eval(e)
    def free(s, i): return s.v(i, "L._IsDetailSearch") is False
    def both(s, e): return [s.v(0, e), s.v(1, e)]
FINAL, DONE = ["Start_PanelFinal"] * 2, ["StateCheck_Success"] * 2

w = Two(); w.do(0, "up()"); w.do(1, "up()"); w.run(4); w.do(0, "typed(false)"); w.run(20)
ok(w.free(0) and w.free(1) and w.both("PANEL.at") == FINAL and w.both("DOOR.at") == ["State00"] * 2, "wrong code, both at the keypad: both are let out, both locks wait for a new try")
w.do(1, "up()"); w.run(100); ok(not w.free(1) and w.v(1, "L.NowState") == 2, "stepping up again afterwards is not thrown out"); w.do(1, "typed(true)"); w.run(60); ok(w.both("PANEL.at") == DONE, "and the right code still works for both")
w = Two(); w.do(0, "up()"); w.run(4); w.do(0, "typed(false)"); w.run(20)
ok(w.free(0) and w.v(1, "MOVED") == 0 and w.v(1, "#PANEL.been") == 0 and w.v(1, "L.NowState") == 0, "wrong code, the other one away: nothing at all is touched in their game")
w = Two(); w.do(0, "up()"); w.do(1, "up()"); w.run(4); w.do(0, "typed(true)"); w.run(60)
ok(w.free(0) and w.free(1) and w.both("PANEL.at") == DONE and w.both("DOOR.at") == ["State000"] * 2, "right code, both at the keypad: both are let out, both doors open")
ok(w.v(1, "#PANEL.been") == 0, "the second one's lock is solved by the game's own way out, not set by hand")
w = Two(); w.do(0, "up()"); w.run(4); w.do(0, "typed(true)"); w.run(60)
ok(w.both("DOOR.at") == ["State000"] * 2 and w.v(1, "MOVED") == 0 and w.v(1, "L.NowState") == 0, "right code, the other one away: the door opens there too, the player and the keypad are left alone")
w = Two(); w.do(0, "up()"); w.do(1, "up()"); w.run(4); w.do(0, "typed(true)"); w.do(1, "typed(false)"); w.run(80)
ok(w.free(0) and w.free(1) and w.both("DOOR.at") == ["State000"] * 2, "both at once, one right and one wrong: solved for both")
w = Two(); w.do(0, "up()"); w.do(1, "up()"); w.run(4); w.do(0, "typed(true)"); w.do(1, "typed(true)"); w.run(80); ok(w.free(0) and w.free(1) and w.both("DOOR.at") == ["State000"] * 2 and w.both("#PANEL.been") == [0, 0], "both right at once: each game's own way, nothing is set")
w = Two(); w.do(0, "up()"); w.do(1, "up()"); w.run(4); w.do(0, "typed(false)"); w.do(1, "typed(false)"); w.run(40); ok(w.free(0) and w.free(1) and w.both("PANEL.at") == FINAL, "both wrong at once: both out")
w = Two(); w.do(0, "up()"); w.run(4); w.do(0, "typed(true)"); w.do(1, "up()"); w.run(80); ok(w.free(1) and w.both("DOOR.at") == ["State000"] * 2, "the other one just steps up when the right code goes in: let out as soon as the camera is there")
w = Two(); w.do(0, "up(true)"); w.do(1, "up(true)"); w.run(4); w.do(0, "typed(true)"); w.run(20); ok(w.free(1) and w.both("PANEL.at") == ["InteractTest_AfterAllEnd"] * 2, "the earlier tries, where the game refuses every code: both out, both machines a step further")
w = Two(); w.do(1, 'PANEL.at = "InteractTest_AfterEvent"'); w.do(0, "up()"); w.run(4); w.do(0, "typed(true)"); w.run(60); ok(w.v(1, "PANEL.at") == "InteractTest_AfterEvent", "a panel in the middle of the trap is not touched yet")
w.do(1, 'PANEL.at = "InteractTest_AfterDeathEvent"'); w.run(100); ok(w.v(1, "DOOR.at") == "State000", "and solved when that is over")
w = Two(); w.do(1, "DOOR.at = 'State00' NAMED['sm1731_LucasTouchpanel01A_Panel'] = nil"); w.do(0, "up()"); w.run(4); w.do(0, "typed(true)"); w.run(700); w.do(1, "O('sm1731_LucasTouchpanel01A_Panel', { ['via.fsm.Fsm'] = PANEL })"); w.run(60); ok(w.v(1, "DOOR.at") == "State000", "their room was not loaded yet: solved when it is")
w = Two(); w.do(1, 'FLAG["c03_objective_CorrectPasscordSet"] = true'); w.run(300); ok(w.v(1, "DOOR.at") == "State000" and w.v(1, "MOVED") == 0, "only the story flag came (an older build there): solved a few seconds later")
w = Two(); w.do(1, 'CFG.bday.pad_heard("code_right") CFG.busy.busy = true'); w.run(3); w.do(1, "CFG.busy.busy = false"); w.run(60); ok(w.v(1, "DOOR.at") == "State00", "a load forgets it")
w = Two(); w.do(1, "CFG.busy.busy = true"); w.run(3); w.do(1, 'CFG.bday.pad_heard("code_right")'); w.run(3); w.do(1, "CFG.busy.busy = false"); w.run(60); ok(w.v(1, "DOOR.at") == "State000", "heard during my load: done after it")
src = G["src"]
ok('"pinkey"' in src and src.index("key == CFG.bday.pad.KEY") < src.index("if not GS.wanted(nm, par) then return end"), "the press itself is still not copied, and the message is read before the props are left out")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
