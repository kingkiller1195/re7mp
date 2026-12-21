# (13.17) enemy grabs as scripted moves, the names of the player's clips, no "Independent". The real script text with fake game objects: py -3.12 tools/lua_1317.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def fn(head):
    i = src.index("\n" + head) + 1
    return src[i:src.index("\nend\n", i) + 5]
L = LuaRuntime(unpack_returned_tuples=True); bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L.execute('''
CFG = { jack = { PATH_MAX = 200, n = {} }, door = {}, mot = { path_text = function(p) return p end } } tracer = { crumb = function() end } sdk = { typeof = function(t) return t end }
function CFG.door.get(o, name, a) local v = o[name] if type(v) == "function" then return v(a) end return v end
function CFG.door.field(o, name) return o[name] end
function bank(id, path) return { get_BankID = id, get_MotionList = { get_ResourcePath = path } } end
function fsm(...) local b = { ... } return { getActiveMotionBankCount = #b, getActiveMotionBank = function(i) return b[i + 1] end } end
function player(task, jacked, layer_bank, jack)
  local layer = { get_Jacked = jacked, get_MotionBankID = layer_bank, get_JackFrom = jack and { ["getComponent(System.Type)"] = jack } }
  local comp = { ["app.EventActionController"] = { get_isActive = true, CurrentTask = task }, ["via.motion.Motion"] = { getLayer = layer } }
  return { ["getComponent(System.Type)"] = function(t) return comp[t] end }
end
''')
i = src.index("\nCFG.jack.ALIAS = {") + 1
L.execute(src[i:src.index("\n", i)])
for h in ("valid_path(p)", "norm(n)", "from_layer(go)", "read(go)", "own_clip(name, path)"):
    L.execute(fn("function CFG.jack." + h))
T = "Animation/Enemy/em2000/motlist/Battle2/em2000Chapter1Battle2_Throw_PL.motlist"
E = "Animation/Ingame/c01/c01e04_00/motlist/c01e04_00_pl0000.motlist"
L.globals().T, L.globals().E = T, E
ev = L.eval
ok(ev('{ CFG.jack.read(player({ get_eventParam = { ["<eventAction>k__BackingField"] = { get_motionJackFsm = fsm(bank(0, E)) } } }, true, 0, nil)) }')[1] == E, "a level event is read as before")
r = ev('{ CFG.jack.read(player({ get_eventParam = {} }, true, 1, fsm(bank(0, E), bank(1, T)))) }')
ok(r[1] == T and r[2] == 1, "a grab: the list on the layer, with its bank")
ok(ev('CFG.jack.read(player({ get_eventParam = {} }, false, 1, fsm(bank(1, T))))') is None, "a task that plays nothing on the body: nothing told")
ok(ev('CFG.jack.read(player({ get_eventParam = {} }, true, 5, fsm(bank(1, T))))') is None, "another bank on the layer: nothing told")
n = L.globals().CFG.jack.norm; own = L.globals().CFG.jack.own_clip
for a, b in (("sm1858_Interact_ValveDoor_Open", "pl0000_Interact_ValveDoor_Open_sm1858"), ("sm1998_Interact_Push_Tram_Next", "pl0000_Interact_Push_Tram_sm1998_Next"), ("wp1250_Interact_SetCandle", "pl0000_Interact_SetCandle_wp1250"),
             ("SidewaysMoveF", "pl0000_Hands_Sideways_move"), ("LadderUpL", "pl0000_Hands_Ladder-Up_L"), ("SidewaysMoveB", "pl0000_Hands_Sideways_moveB")):
    ok(n(a) == n(b), a + " is " + b)
ok(n("sm1998_Interact_Push_Tram") != n("pl0000_Interact_Push_Tram_End_sm1998"), "the push is not the end of the push")
ok(own("em2000_Battle1_Mount_PL_v1", None)[0] is True and own("em2000_Battle1_KnifeCatch_Loop_Tree", None) is False and own("sm1858_Interact_ValveDoor_Open", None) is False, "the player's half of a grab plays, a prop's clip does not")
i = src.index("local DEATH_MODES = {"); L.execute(src[i:src.index("\n}\n", i) + 3].replace("local ", "", 1))
ok(ev("#DEATH_MODES") == 4 and "Independent" not in src[i:src.index("\n}\n", i)], "no Independent, the numbers stay")
sys.exit(1 if bad else 0)
