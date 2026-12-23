# Checks of build 13.51 against a small stand-in of the game: py -3.12 tools/lua_1351.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
L = lupa.LuaRuntime(unpack_returned_tuples=True)
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
def new(text): L.execute(text)

new('''CFG = { flow = { mine_ch = "4" }, guard = { why = function() return nil end } } state = { local_pos = { x = 0, y = 0, z = 0 } }
NOTES = {} function note(t) NOTES[#NOTES + 1] = t end tracer = { crumb = function() end } SENT = {} function net_send(k, t) SENT[#SENT + 1] = t end
function peer_present() return true end function clean(s) return tostring(s) end function dist2d(p, x, z) return ((p.x - x) ^ 2 + (p.z - z) ^ 2) ^ 0.5 end''')

# 1. a locker opened by hand
new('''P = { n = { changed = 0, told = 0, held_not_told = 0, echo_skipped = 0, rate_deferred = 0, too_long = 0 }, MSG = 1, hold_rounds = {}, sent_times = {}, tracked = {}, NEAR_M = 25, BOX_NEAR_M = 30, MINE_M = 3, SEND_PER_S = 5, MAX_PAYLOAD = 180,
  read = function(r) return r.now end, hold = function() return WHY end, hold_light = function() return LIGHT end, remember_sent = function() end, event = note, is_wall = function() return false end }''') # (is_wall: 13.54)
new(cut("function P.poll(now)", "\n-- the other player's change"))
new('box = { kind = "d", id = "g1", name = "InteractDrawer", x = 1, z = 0, state = false, now = true } P.tracked.a = box WHY = "my own cutscene just ended" P.poll(1)')
ok(L.eval("#SENT") == 1 and L.eval("SENT[1]") == "d|g1|1|4", "a locker I open right after pouring is told at once")
new('SENT = {} box.now = false LIGHT = "a menu is open" WHY = "a game menu is open" P.poll(2) state.local_pos.x = 60 P.poll(3)')
ok(L.eval("#SENT") == 0, "with a menu open it waits")
new('WHY, LIGHT = nil, nil P.poll(4)')
ok(L.eval("#SENT") == 1 and L.eval("P.n.held_not_told") == 0, "and is told afterwards, though I have walked away")
new('SENT = {} far = { kind = "d", id = "g2", name = "x", x = 70, z = 0, state = false, now = true } P.tracked = { b = far } WHY = "a cutscene just ended" P.poll(5)')
ok(L.eval("#SENT") == 0 and L.eval("P.n.held_not_told") == 1, "a drawer far from me that changes after a scene is still the game's own change")

# 2. steps of the level scripts
new('''A = { on = true, buttons = true, ready = function() return READY end, retarget = function(p) POINTED = p.name return 1 end } CFG.anchor = A
  function T(name, ...) local t, kids = { name = name }, { ... }
    function t:call(m) if m == "get_Child" then return kids[1] elseif m == "get_Next" then return t.nxt elseif m == "get_GameObject" then return t elseif m == "get_Name" then return name elseif m == "get_Transform" then return t end end
    for i = 1, #kids - 1 do kids[i].nxt = kids[i + 1] end return t end
  function M(steps, at) local f = { steps = {}, at = at } for _, s in ipairs(steps) do f.steps[s] = true end
    function f:call(m, n) if m:find("^hasState") then return f.steps[n] == true elseif m:find("^setCurrent") then if f.steps[n] then f.at = n end else return f.at end end return f end
  GS = { n = {}, FOLLOW_S = 5, SCENE_WAIT_S = 60, SCENE_NEAR_M = 3, note = note } function as_text(v) return v end''')
new(cut("function GS.full(", "\nlocal function release(r)"))
new(cut("GS.RUN_ON = {", "\n-- (13.11) my own lock screen"))
new(cut("function GS.ran_out(", "\n-- the player's parts under the TV chair"))
new(cut("function GS.run_on(name)", "\n-- (12.154, the owner: \"marguerite first"))
new('''function told(name, from, to) local u = GS.run_on(name) return u ~= nil and GS.told_step(u, from, to) end
  function serve(name, r, to, at, now) local list = { { to = to, at = at } } GS.serve_run(name, r, list, now, GS.run_on(name)) return #list end''')
lift = "sm1864_ShipElevator01A_UpDown"
new('lift = { fsm = M({ "InteractTest", "EventStart", "AccidentEnd" }, "CameraShakeEnd"), go = T("lift", T("a"), T("b", T("EventAction_DoorOpen", T("EventAction_DoorOpen_PL")))) } READY = true')
ok(L.eval(f'told("{lift}", "InteractTest", "EventStart")') and not L.eval(f'told("{lift}", "EventStart", "AccidentEnd")'), "the lift: the pull is told, nothing else of it")
ok(L.eval(f'serve("{lift}", lift, "EventStart", 0, 1)') == 1 and L.eval("lift.fsm.at") == "CameraShakeEnd", "mine is still shaking: it waits")
new('lift.fsm.at = "InteractTest" READY = false')
ok(L.eval(f'serve("{lift}", lift, "EventStart", 0, 2)') == 1 and L.eval("lift.fsm.at") == "InteractTest", "no stand-in yet: my own player is not pulled into it")
new('READY = true')
ok(L.eval(f'serve("{lift}", lift, "EventStart", 0, 3)') == 0 and L.eval("lift.fsm.at") == "EventStart" and L.eval("POINTED") == "EventAction_DoorOpen_PL", "the doors are pulled open here too, by the stand-in")
new('call = { fsm = M({ "CK_TalkDisp", "StartTalk", "CK_TalkEnd", "End" }, "CK_TalkDisp") }')
ok(L.eval('told("200_CodexCallProc", "CK_TalkDisp", "StartTalk")') and L.eval('serve("200_CodexCallProc", call, "StartTalk", 0, 1)') == 0 and L.eval("call.fsm.at") == "StartTalk", "Alan's call, answered by the other player, plays here too")
new('call.fsm.at = "End"'); L.eval('serve("200_CodexCallProc", call, "StartTalk", 5, 6)')
ok(L.eval("call.fsm.at") == "End", "a call that is over here is not played again")
new('fb = { fsm = M({ "FlashBack", "new state CC530D30", "new state A91670A4", "StateEnd" }, "new state CC530D30") }')
fb = "100_FlashBack01_StartEffect"
ok(L.eval(f'told("{fb}", "newstateCC530D30", "newstateA91670A4")') and not L.eval(f'told("{fb}", "GUI_State", "FlashBack")'), "the slow flashback: only its end is told")
ok(L.eval(f'serve("{fb}", fb, "newstateA91670A4", 0, 1)') == 1 and L.eval(f'serve("{fb}", fb, "newstateA91670A4", 0, 3)') == 0 and L.eval("fb.fsm.at") == "new state A91670A4", "2 s after theirs mine lets go too")

# 3. the bottle
new('W = { CUTTER_MESH = "cm", CUTTER_MDF = "cd", got = { key = "axe" } } CFG.jack = { alive = function() return true end, remote = { path = "Animation/SetModel/sm9274/motlist/sm9274.motlist" } }')
new(cut("function W.their_weapon()", "\nfunction W.tick("))
ok("sm2186" in L.eval("W.their_weapon().key"), "while they pour: the corrosive bottle in their hand")
new('CFG.jack.alive = function() return false end')
ok(L.eval("W.their_weapon().key") == "axe", "after it: what they really hold")
# 4. which unnamed steps are set
new('GS.n = GS.n or {} ' + cut("GS.UNNAMED_OK = ", "\nfunction GS.child(") + cut("GS.VIA_STEP = ", "\n-- (13.50, 23 Dec, the owner: \"andres body"))
ok(L.eval('GS.may("50_JackEncounter", "newstate59A116DC")') and L.eval('GS.may("Any", "StateEnd")'), "a listed step and a named one are set")
ok(not L.eval('GS.may("1000_sm0279_BackLockDoorOpen", "newstateAFAE66D6")') and L.eval("GS.n.unnamed_left") == 1, "a step that would skip the opening of a door is left alone")
new('jk = M({ "State00", "new state CDD49D1B", "StateEnd" }, "State00")')
ok(L.eval('GS.via_step("50_JackEncounter", "newstateF17B18DE", "State00", jk)') == "State00" and L.eval('GS.via_step("50_JackEncounter", "StateEnd", "newstate59A116DC", jk)') == "newstateCDD49D1B", "Jack's walk past: from its start, and put away at its end")

# 5. a later part of a scene does not bring its _00 with it
new('CFG.story = { my_chapter = function() return 4 end, seq = {}, seq_n = setmetatable({}, { __index = function() return 0 end }), FORCE_ALWAYS = {}, is_env = function() return false end, seq_of = function(id) local g, i = id:match("^(.-)_(%d+)$") return g, tonumber(i) end, loaded_names = function() return { "c04f00_00", "c04f00_01" } end }')
new(cut("function CFG.story.seq_decide(id)", "\n--"))
ok(L.eval('(CFG.story.seq_decide("c04f00_01"))') is None, "their _01 alone: my game's _00 is not played by hand")
new('CFG.story.their_seq = { c04f00_00 = os.clock() }')
ok(L.eval('(CFG.story.seq_decide("c04f00_01"))') == "c04f00_00", "they did play _00 first and I missed it: it is played")

# 6. the garage: the car's own timer and the runner's explosions
new('CALLS = {} S = { note = note, crash_here = 1, jack_var = function(v, on) CALLS[#CALLS + 1] = v .. tostring(on) end, remote = { flags = 512 }, car = { comp = { call = function(_, m, v) CALLS[#CALLS + 1] = m .. tostring(v) end } } }')
new(cut("function S.blast_follow(now)", "\nfunction S.") if "\nfunction S." in src[src.index("function S.blast_follow(now)") + 5:] else "")
new('S.blast_follow(1) S.blast_follow(2)')
ok(L.eval("table.concat(CALLS, ' ')") == "setEnableAutoExplosion(System.Boolean)false", "his last grab: my car's own timer goes off, once")
new('CALLS = {} S.remote.motion = "FirstExplosion" S.blast_follow(3) S.blast_follow(4) S.remote.state = "AfterExplosion" S.blast_follow(5) S.blast_follow(6)')
ok(L.eval("table.concat(CALLS, ' ')") == "requestExplosionnil requestSecondExplosionnil", "the runner's two explosions are mine too, each once")

# 7. the wrench
new("items = {} " + cut("items.SHARE_NAMES = {", "\nitems.SHARE_NAMES_NOTE") + cut("items.SHARE_WORDS = {", "\n-- Full ids") + cut("items.SHARE_EXCEPT = {}", "\n-- (12.13) PERSONAL"))
ok(L.eval('items.name_shared("EvOpener")') and not L.eval('items.name_shared("SpareKey")'), "the lug wrench is one for both")
#END
print("all good" if not bad else f"{bad} FAILED")
raise SystemExit(bad)
