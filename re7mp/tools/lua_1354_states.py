# Checks of 13.54's corrected state names (tools/research/check_states.py) against machines built like the level files' own: py -3.12 tools/lua_1354_states.py (needs lupa).
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
new = L.execute
new('''NOW = 100 os.clock = function() return NOW end CFG = { molded = { machine_with = function() return ANDRE end }, guard = { why = function() return nil end }, tp = { go = function() end } } NOTES = {} tracer = { crumb = function() end } sdk = { typeof = function(t) return t end }
  state = { role = "host", local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 1, y = 0, z = 1 } } function as_text(v) return v end
  -- steps: name > what follows by itself; the first is where it starts. DONE: the states it has been in.
  function M(at, steps) local f = { at = at, steps = steps, been = {} }
    function f:call(m, n) if m:find("^hasState") then return f.steps[n] ~= nil elseif m:find("^setCurrent") then if f.steps[n] ~= nil then f.at = n f.been[#f.been + 1] = n end else return f.at end end
    function f:run() while f.steps[f.at] do f.at = f.steps[f.at] f.been[#f.been + 1] = f.at end return table.concat(f.been, ">") end return f end
  function scene_object() return { call = function(_, m, name) return name == "Em6260" and { call = function() return ANDRE end } or nil end } end
  GS = { n = {}, m = {}, their_from = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, GRACE_S = 0.6, REST_S = 10, WAIT_S = 3, PACE_SLACK_S = 0.2, END_GRACE_S = 1.5, TRIG_NEAR_M = 8, LATER_S = 120, END_KEEP_S = 900, ADE_WAIT_S = 0.9, ADE_WAIT_JOINER_S = 0.5,
    note = function(t) NOTES[#NOTES + 1] = t end, tv_tick = function() end } CFG.gsync = GS
  setmetatable(GS.n, { __index = function() return 0 end })''')
new(cut("function GS.jack_follow(", "\n-- (12.147, the owner: \"when the second")); new(cut("GS.END_ONLY = {}", "\nfunction GS.jack_follow("))
new(cut("GS.VIA = {", "\n-- (13.50, 23 Dec, the owner: \"andres body")); new(cut("GS.VIA_STATE = {", "\nGS.ALWAYS")); new(cut("GS.RUN_ON = {", "\n-- (13.54) the safe's door"))
new(cut("function GS.ran_out(", "\n-- the player's parts under the TV chair")); new(cut("function GS.run_on(name)", "\n-- (13.54) a trigger of mine")); new(cut("function GS.scene_door(name)", "\n")); new(cut("function GS.via_state(", "\nfunction GS.up_to_ok("))
new(cut("function GS.full(", "\n-- (13.51) WHICH UNNAMED")); new(cut("GS.UNNAMED_OK = {", "\nfunction GS.child(")); new(cut("function GS.state(fsm)", "\nlocal function release(r)")); new(cut("function GS.serve(key, list, now)", "\nfunction GS.apply(now)"))
new('''CORPSE = false function GS.corpse() return CORPSE end
  function told(name, from, to) local u = GS.run_on(name) return u ~= nil and GS.told_step(u, from, to) end
  function hear(name, fsm, from, to, stayed) GS.m[name] = { fsm = fsm, name = name, since = NOW - stayed } local l = { { from = from, to = to, d = stayed * 10, at = NOW } } NOW = NOW + 3 GS.serve(name, l, NOW) return fsm:run() end''')

tv = '{ TV_Off = false, TV_Pic = false, ["new state 6D3CD45A"] = "TV_Movie", TV_Movie = "end", ["end"] = false }'
ok(L.eval(f'hear("sm1468_TV02A_Event", M("TV_Off", {tv}), "TV_Pic", "newstate6D3CD45A", 20)') == "TV_Movie>end", "the backyard TV: I was not near it yet, the video plays here too")
ok(L.eval(f'hear("sm1468_TV02A_Event", M("TV_Off_End", {{ TV_Off_End = false, TV_Movie = false }}), "TV_Pic", "newstate6D3CD45A", 20)') == "", "I have seen it already: not again")
auto = '{ wait = false, ["new state A59FE70"] = false, TalkEnd = "wait2", wait2 = "message", message = "End", End = false }'
ok(not L.eval('told("600_AutoSend", "newstateA59FE70", "wait")') and L.eval('told("600_AutoSend", "wait", "TalkEnd")') and L.eval('told("600_AutoSend", "wait", "wait2")'), "Alan's message: told at the end of the talk, also when the look misses that one frame")
ok(L.eval(f'hear("600_AutoSend", M("new state A59FE70", {auto}), "wait", "TalkEnd", 5)') == "TalkEnd>wait2>message>End", "mine goes on from there, it does not begin again")
ok(L.eval(f'hear("600_AutoSend", M("wait", {auto}), "wait", "TalkEnd", 5)') == "", "mine has only just begun: it waits")
fb = "100_FlashBack01_StartEffect"
ok(all(L.eval(f'told("{fb}", "newstateCC530D30", "{s}")') for s in ("newstateA91670A4", "newstateAB56C842", "newstateFC9A521F", "StateEnd")) and not L.eval(f'told("{fb}", "newstateFC9A521F", "StateEnd")'), "the slow flashback: its end is told whichever step the look sees first, once")
ok(L.eval('hear("Fsm_WindowBreak_A", M("EventStart", { TimeLineKick = false, EventStart = false, EndEvent = false }), "EventStart", "EndEvent", 2)') == "EndEvent", "a window that is slower here ends, it is not put back to its start")
dave = '{ ActivateOff = false, Event = false, ActivateOn = "setChapter3Battle1Final", setChapter3Battle1Final = "StateEnd", StateEnd = false }'
for to in ("setChapter3Battle1Final", "StateEnd"):
    ok(L.eval(f'hear("900_DaveDead_ADE_Event_Obj", M("Event", {dave}), "Event", "{to}", 21)') == "ActivateOn>setChapter3Battle1Final>StateEnd", f"after the cop scene (told {to}) Jack is switched on here too")
new('ANDRE = M("Finish", { EventStart = "Start", Start = false, Finish = false }) CORPSE = false corpse = function() return M("CheckState", { CheckState = false, AdvancedEnd = false, StateEnd = false }) end')
ok(L.eval('hear("200_Corpse_Appear", corpse(), "CheckState", "StateEnd", 49)') == "StateEnd" and L.eval("ANDRE:run()") == "EventStart>Start", "Andre, no stand-in: his own machine is started, and the script is over")
new('ANDRE = M("Start", { EventStart = "Start", Start = false }) CORPSE = true')
ok(L.eval('hear("200_Corpse_Appear", corpse(), "CheckState", "StateEnd", 49)') == "StateEnd" and L.eval("ANDRE:run()") == "", "he rose with the stand-in already: not started twice")
new('CORPSE = "leave"')
ok(L.eval('hear("200_Corpse_Appear", corpse(), "CheckState", "StateEnd", 49)') == "" and L.eval("ANDRE:run()") == "", "(13.90) his room is switched off here: my own trigger is left whole")
new('CORPSE = false state.render_pos = { x = 30, y = 0, z = 0 }')
ok(L.eval('hear("200_Corpse_Appear", corpse(), "CheckState", "StateEnd", 49)') == "" and L.eval("ANDRE:run()") == "", "I am far away: left to my own trigger")
new('P = { n = {}, event = function() end }' + cut("function P.table_change()", "\nlocal function cc"))
for at, want in (("TriggerTest", "AdvancedEnd"), ("AdvancedEnd", ""), ("new state 58CFCE3D", ""), ("TableHavok_Control_01", "")):
    new(f'T = M("{at}", {{ TriggerTest = false, AdvancedEnd = false, ["new state 58CFCE3D"] = false, TableHavok_Control_01 = false }}) scene_object = function() return {{ call = function() return {{ call = function() return T end }} end }} end')
    ok(L.eval("P.table_change()") is True and L.eval("T:run()") == want, f"the dinner table's script in {at}: " + ("swapped" if want else "left alone"))
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
