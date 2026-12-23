# (13.49) A press of the other player on something that can be used again (stove, interphone, fridge ...) is played, not dropped by the counts; one-time things keep the old rules.
# The real apply_one of the script under lupa, the game's part made up: py -3.12 tools/lua_1349.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime()
L.execute('''NOW = 100 os = { clock = function() return NOW end } LOG = {}
state = { local_pos = { x = 0, y = 0, z = 0 } } tracer = { crumb = function() end }
function dist2d(p, x, z) return math.sqrt((p.x - x) ^ 2 + (p.z - z) ^ 2) end
function cc(o, m) if o == nil then return nil end return o[m] and o[m](o) end
function gfield(o, n) return o and o[n] end
CFG = { flow = {}, jack = { s = nil }, anchor = nil, prop = {} }
X = { n = { applied = 0, already = 0, refused = 0, too_far = 0, no_count = 0, not_loaded = 0, other_chapter = 0 }, tracked = {}, last_apply = {}, mine_pressed = {}, GAP_S = 2, MUTE_S = 2, NEAR_APPLY_M = 50,
  NEAR_LOCK_M = 12, NEAR_PART = {}, CART = "sm1998_tramcar", FORCE_NEAR_M = 6 }
function X.event(t) LOG[#LOG + 1] = t end function X.reach() end function X.scripted_name() return false end function X.soft_name() return false end
function X.door_name() return false end function X.is_cut(a) return a:lower():find("interactsendfsm_cut", 1, true) ~= nil end
function X.force_name(a) return false end function X.bring_name(a) return false end function X.lift_moving() return false end
function X.count_of(c) return c.InteractSuccessCount end
function names_of(c) return c.name:lower() end
function button(key, name)
  local go = { up = true, get_Update = function(g) return g.up end }
  local c = { name = name, InteractSuccessCount = 0, IsEnable = true, on = true, plays = 0, get_GameObject = function() return go end, get_Enabled = function(s) return s.on end }
  c.call = function(s, m) if m == "successInteract" then s.plays = s.plays + 1 s.InteractSuccessCount = s.InteractSuccessCount + 1 end end
  X.tracked[key] = { c = c, x = 1, z = 1, count = 0 } return c end
function mine(key) local c = X.tracked[key].c c.InteractSuccessCount = c.InteractSuccessCount + 1 X.mine_pressed[key] = NOW end
function theirs(key, n, t) return X.apply_one({ key = key, n = n, ch = "", t = t or NOW }, NOW) end''')
L.execute(cut("\nX.REPEAT_NAMES, X.REPEAT_FRESH_S", "\n-- (13.45) NOT WHILE THE LIFT") + cut("\nfunction X.apply_one(e, now)", "\nfunction X.apply_pending"))
L.execute('stove = button("s", "Interact_Burner/sm1790_StoveBurner01A_OnOff") shutter = button("g", "sm9013_InteractSendFsm/sm9013_ShutterSwitch01A_Push") gate = button("i", "InteractSendFsm/sm0193_IronGate01A")')
L.execute('mine("s") NOW = NOW + 5')
ok(L.eval('theirs("s", 2)') is True and L.eval("stove.plays") == 1, "taking turns: they press 5 s after me: played (it was dropped)")
L.execute('NOW = NOW + 5 for _ = 1, 4 do mine("s") end NOW = NOW + 5')
ok(L.eval('theirs("s", 3)') is True and L.eval("stove.plays") == 2, "my count is far ahead of theirs: played all the same")
L.execute('NOW = NOW + 40 mine("s") NOW = NOW + 0.5')
ok(L.eval('theirs("s", stove.InteractSuccessCount)') is True and L.eval("stove.plays") == 2, "both at the same moment: one use, not two")
L.execute('NOW = NOW + 40 stove.IsEnable = false T0 = NOW')
ok(L.eval('theirs("s", 9, T0)') is False and L.eval("stove.plays") == 2, "it cannot be used just now: the press waits")
L.execute('NOW = NOW + 2 stove.IsEnable = true')
ok(L.eval('theirs("s", 9, T0)') is True and L.eval("stove.plays") == 3, "usable again: played")
L.execute('NOW = NOW + 40 CFG.jack.s = { path = "a/sm1790/x.motlist", t = NOW } X.tracked["s<sm1790"] = X.tracked["s"] T0 = NOW')
ok(L.eval('theirs("s<sm1790", 20, T0)') is False, "my own Ethan is at it: waits")
L.execute('NOW = NOW + 3')
ok(L.eval('theirs("s<sm1790", 20, T0)') is True and L.eval("stove.plays") == 4, "he is done: played")
L.execute('NOW = NOW + 40 stove.IsEnable = false T0 = NOW - 7')
ok(L.eval('theirs("s", 3, T0)') is True and L.eval("stove.plays") == 4, "older than 6 s and not usable: the old rules (count): dropped, never stuck waiting")
L.execute('mine("g") NOW = NOW + 5')
ok(L.eval('theirs("g", 2)') is True and L.eval("shutter.plays") == 0, "the garage shutter, both pressed: NOT pressed again (12.95)")
L.execute('mine("i") NOW = NOW + 3')
ok(L.eval('theirs("i", 1)') is True and L.eval("gate.plays") == 1, "the iron gate as before (13.37)")
fresh = L.eval('(function() local b = button("n", "InteractSendFsm/sm0100_Faucet01A_OpenClose") theirs("n", 1) return b.plays end)()')
ok(fresh == 1, "a first use is played as before")
print("all good" if not bad else f"{bad} FAILED"); raise SystemExit(bad)
