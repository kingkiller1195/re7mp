# 13.211, the owner's reworded bug list: what can be tried without the game. Run: py -3.12 tools/lua_13211.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b, start=0): i = src.index(a, start); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
# --- the level's voices
L = LuaRuntime()
L.execute("""NOW = 100 os.clock = function() return NOW end SENT, SAID, PLAYED, LISTEN = {}, {}, {}, nil
function net_send(k, p) SENT[#SENT + 1] = p end function net_on() end function peer_present() return true end function as_text(x) return tostring(x) end
enemy = { roots = {}, driven = {} } state = { local_pos = { x = 0, y = 0, z = 0 }, render_pos = { x = 3, y = 0, z = 0 } } tracer = { crumb = function() end } ME = nil function player_object() return ME end
function obj(m, f) return { call = function(_, n, ...) local v = m[n] if type(v) == "function" then return v(...) end return v end, get_field = function(_, n) return f and f[n] end, get_address = function(s) return s end } end
function thing(name, x) local c = obj({ ["trigger(System.String)"] = function(id) PLAYED[#PLAYED + 1] = name .. ":" .. id end })
  return obj({ get_Name = name, get_Transform = obj({ get_Position = { x = x, y = 0, z = 0 }, get_GameObject = nil, get_Parent = nil }), ["getComponent(System.Type)"] = c }) end
SCENE = {} function scene_object() return obj({ ["findGameObject(System.String)"] = function(n) return SCENE[n] end }) end
sdk = { typeof = function(t) return t end, find_type_definition = function() return nil end, get_managed_singleton = function() return obj({ drawMessage = function(id, par) SAID[#SAID + 1] = id return {} end }) end,
  create_instance = function() return { add_ref = function() end, release = function() end, call = function() end } end }
CFG = {}""")
L.execute(cut("CFG.speech = { on = true, MSG = 49", "net_on(CFG.speech.MSG"))
L.execute("V = CFG.speech V.id_text = function(g) return g end V.id_make = function(t) return t end V.hooked = true function V.at_tv() return false end")
v = lambda e: L.eval(e)
ok(v("V.level('snd_Ch3_lvd_dialogue_c34_em3250_Lucus_House_Puzzle_Room') and V.level('snd_ch4-3_lvd_dialogue_em3550_ridicule') and not V.level('Em3000') and not V.level('snd_bgm_MEET_MIA_ZOE')"), "which objects are the level's voices")
L.execute("ID = '01234567-0123-0123-0123-0123456789ab' function line(go, id) return obj({ get_Param = obj({ get_Speaker = go, get_MessageID = id, get_IsUseGUIPreset = true }) }) end LUCAS = thing('snd_ch7_4_lvd_dialogue_JackLucas', 5)")
L.execute("V.started(line(LUCAS, ID), nil) V.update(NOW)")
ok(v("#SENT == 1 and SENT[1]") == "snd_ch7_4_lvd_dialogue_JackLucas|01234567-0123-0123-0123-0123456789ab|1|0|0", "a line of the level is told")
L.execute("NOW = 105 V.started(line(LUCAS, ID), nil) V.update(NOW)"); ok(v("#SENT") == 1, "the same line again within 25 s: not told twice")
L.execute("ME = thing('pl0000', 0) V.started(line(ME, '11111111-0123-0123-0123-0123456789ab'), nil) V.update(NOW)"); ok(v("#SENT") == 1, "my own player's thoughts are not told")
L.execute("SCENE['snd_ch4-3_lvd_dialogue_em3550_ridicule'] = thing('x', 10) V.receive('snd_ch4-3_lvd_dialogue_em3550_ridicule|22222222-0123-0123-0123-0123456789ab|1|0|0') V.update(NOW) NOW = NOW + 0.5 V.update(NOW)")
ok(v("#SAID == 1 and SAID[1]:sub(1, 8) == '22222222'"), "a told line is said by my own object of that name")
L.execute("V.receive('snd_a_dialogue_b|33333333-0123-0123-0123-0123456789ab|1|0|0') for i = 1, 8 do NOW = NOW + 0.5 V.update(NOW) end"); ok(v("#SAID == 1 and #V.pend == 0"), "no such object here: dropped, and the next ones are not held up")
L.execute("SCENE.snd_far_dialogue_b = thing('x', 500) state.render_pos.x = 400 V.receive('snd_far_dialogue_b|44444444-0123-0123-0123-0123456789ab|1|0|0') for i = 1, 4 do NOW = NOW + 0.5 V.update(NOW) end"); ok(v("#SAID") == 1, "far from me and from the one who set it off: not said"); L.execute("state.render_pos.x = 3")
L.execute("SENT = {} V.container(obj({}, { Target = obj({ get_Target = thing('snd_ch7_4_lvd_dialogue_em3052_bathroom', 4) }), TriggerId = 'SND_FSM_X' })) V.update(NOW)"); ok(v("SENT[1]") == "C|snd_ch7_4_lvd_dialogue_em3052_bathroom|SND_FSM_X", "a voice without text is told too")
L.execute("SCENE.snd_q_dialogue_r = thing('q', 4) V.receive('C|snd_q_dialogue_r|SND_Y') V.update(NOW) NOW = NOW + 0.5 V.update(NOW)"); ok(v("PLAYED[1]") == "q:SND_Y" and v("V.n.errors") == 0, "and played here; no errors " + str(v("V.last_error")))
L.execute("V.receive('Em3000|55555555-0123-0123-0123-0123456789ab|1|0|0')"); ok(v("#V.pend") == 1, "an enemy's line comes as before")
# --- the blades
J = LuaRuntime(); J.execute("""NOW = 10 HITS = 0 TIP = { x = 2, y = 1, z = 0 } CFG = { aim = { apply_strike = function() HITS = HITS + 1 end } } pstat = {} give = { player_pose = function() return 0, 0, 0 end } function player_object() return {} end
J = { armed = 3, go = 1, armed_go = 1, n = {}, note = function() end, ws = { get_field = function() return { get_elements = function() return { { call = function() return { x = TIP.x, y = TIP.y, z = TIP.z } end } } end } end } }
function step(dt, x) NOW = NOW + dt if x then TIP.x = x end J.tips(NOW) end""")
J.execute(cut("J.TIP_SPEED, J.TIP_M", "-- (13.211, the owner: \"Chainsaw noises"))
J.execute("step(0.05, 2) step(0.05, 1) step(0.05, 0.1) for i = 1, 20 do step(0.05) end"); ok(J.eval("HITS") == 1, "a fast blade through me and nothing done by the game: one hit")
J.execute("step(0.05, 2) step(0.05, 0.1) for i = 1, 16 do step(0.05) end"); ok(J.eval("HITS") == 1, "not a second one right after it")
J.execute("NOW = NOW + 5 step(0.05, 2) step(0.05, 2) step(0.05, 0.1) CFG.own_hurt_at = NOW + 0.1 for i = 1, 20 do step(0.05) end"); ok(J.eval("HITS") == 1 and J.eval("J.n.tips_game_did") == 1, "the game hurt me itself: no double hit")
J.execute("CFG.own_hurt_at = nil NOW = NOW + 5 TIP.x = 1 for i = 1, 40 do step(0.05, TIP.x - 0.03) end"); ok(J.eval("HITS") == 1, "slow blades (he only holds them) do nothing")
J.execute("NOW = NOW + 5 TIP.y = 3 step(0.05, 2) step(0.05, 2) step(0.05, 0.1) for i = 1, 20 do step(0.05) end"); ok(J.eval("HITS") == 1, "over my head: nothing")
# --- the sprinkler, the scenes' rules, the rows
B = LuaRuntime(); B.execute("ST = {} CFG = { bday = { machine = function(n) return ST[n] and n end }, gsync = { state = function(n) return ST[n] end } }"); B.execute(cut("CFG.bday.GAME_BEGINS", "function CFG.bday.rain_forget"))
ok(B.eval("CFG.bday.game_on()") is True, "no such script: as before"); B.execute("ST['1040_GameStart_Mes_Light_BGM_BoxSeInteractOff'] = 'newstate4B65DA5E'"); ok(B.eval("CFG.bday.game_on()") is False, "lights still on: the sprinkler keeps running")
B.execute("ST['1040_GameStart_Mes_Light_BGM_BoxSeInteractOff'] = 'AdvancedEnd'"); ok(B.eval("CFG.bday.game_on()") is True, "the lights went out: the closed valve counts")
rules = cut("CFG.story.SCENE_RULES = {", "-- (12.152, the owner: \"the second doghead")
for i in ("c03e31_01", "c03e65_00", "c03e65_01", "c03e66_00", "c07e44_00"): ok(f'{i} = "play"' in rules, f"{i}: nobody is moved")
for i in ("c03e50_01", "c03e50_02", "c04e77_00"): ok(f'{i} = "own"' in rules, f"{i}: begun by its script, not by name")
ok('c03e01_00 = "move"' in rules, "the cop's talk still brings the other player")
rows = cut("GS.RUN_ON = {", "GS.SAFE_S = 1.5")
for n in ("600_Event_Dave_FarWaitByWindow_FFS", "175_MiaRescuedEvent_SetBool_FFS", "500_BridgeEvelinArmCatch", "sm0134_WashStand01A_InteractTxt", "sm0003_Totan01A_OpenCh74"): ok(rows.count(f'pat = "^{n}$"') == 1, "one row for " + n)
# --- splitscreen: player 1 loads an older save
K = LuaRuntime(); K.execute("""NOW = 0 MENU = "Main" STEPS, SENT, BEGUN, TARGET = {}, {}, 0, nil os.clock = function() return NOW end CHOICE = {}
local function step() return { call = function(_, n, k) if n == "getStep" then return MENU == "Main" and 0 or MENU == "ContinueBefore" and 1 or 2 end if n == "changeStepNextUpdate" then MENU = "Continue" STEPS[#STEPS + 1] = k end end } end
local handle = { call = function(_, n, v) if n == "set_Result" then CHOICE[#CHOICE + 1] = v end return { call = function() end } end }
COMP = { get_field = function(_, n) return n == "_Step" and step() or n == "_cutinHandle" and handle end }
local function fld(n, i) return { is_static = function() return true end, get_data = function() return i end, get_name = function() return n end } end
sdk = { typeof = function(t) return t end, find_type_definition = function() return { get_fields = function() return { fld("Main", 0), fld("ContinueBefore", 1), fld("Continue", 2) } end } end }
CFG = { couch = nil, localcoop = { on = true, player = 2 }, peer_here = function() return true end, hostdiff = { at_menu = function() return true end }, mold = { items = function() return { COMP } end }, marg = { jobs = {} }, chap = { rank = function() return 1 end },
  story = { my_chapter = function() return 4 end }, latejoin = { send = function(p) SENT[#SENT + 1] = p end, target = function() return TARGET end, begin = function() BEGUN = BEGUN + 1 end }, leave = { same_time = function(t) if t == 500 then return "text", 7 end end } }
lobby = { phase = "idle" }""")
K.execute(cut("CFG.couch = { on = true", "function CFG.peer_here(now)").replace("K.scene()", "({ call = function() end })"))
run = "for i = 1, 20 do NOW = NOW + 0.6 CFG.couch.update(NOW) while #CFG.marg.jobs > 0 do table.remove(CFG.marg.jobs)() end end"
K.execute("CFG.couch.hear(NOW, 500) " + run); ok(K.eval("CFG.couch.slot and CFG.couch.slot.no") == 7 and K.eval("#CHOICE") > 0, "my save of that moment goes in through Continue: slot " + str(K.eval("CFG.couch.slot and CFG.couch.slot.no")) + " " + str(K.eval("CFG.couch.last_error")))
K.execute("MENU, CHOICE, CFG.couch.slot, STEPS = 'Main', {}, nil, {} CFG.couch.hear(NOW, 900) " + run); ok(K.eval("#STEPS == 0 and #CHOICE == 0 and BEGUN == 0"), "no save of that moment: Continue is not pressed")
K.execute("TARGET = true " + run); ok(K.eval("BEGUN") == 1, "... and I come in at player 1's place")
K.execute("TARGET, MENU, CHOICE, CFG.couch.slot = nil, 'Main', {}, nil CFG.couch.hear(NOW) " + run); ok(K.eval("#CHOICE > 0 and CFG.couch.slot == nil"), "a plain Continue is as before")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
