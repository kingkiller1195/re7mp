# The other player's body stays shown while one of the two squeezes through a gap, and is still hidden in a cutscene both are in (13.70):
# py -3.12 tools/lua_1370_gaps.py (needs lupa). The functions are cut out of lua/re7mp.lua.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i + 1)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''FLAGS, CUT, LOG = 0, false, {} function has(f, b) return f & b ~= 0 end function remote_flags_now() return FLAGS end function say(t) LOG[#LOG + 1] = t end
CFG = { POSE_SCENE = 32768, HIDE_NEAR_DISTANCE = 0.4, body = { on_title = function() return false end }, guard = { cutscene = function() return CUT end },
  dw = { eye = function() return { x = 0, y = 0, z = 0 } end }, jack = { on = true, TTL = 4, ENDED_AFTER = 0.6, s = { t = 0 } } }
state = { hidden_until = 0, render_pos = { x = 1, y = 0, z = 0 } }''')
L.execute(cut("function CFG.jack.active(", "-- (12.37, 3 Dec) THE FRIEND ON A LADDER"))
L.execute(cut("function CFG.jack.mine(", "-- The banks the game added"))
L.execute(cut("CFG.scene_hide = {", "-- Walls . The stand-in").replace("local function remote_hidden", "function remote_hidden"))
L.execute('''function why(mine, theirs, cut, flag, x) CUT, FLAGS = cut, flag and 32768 or 0 state.render_pos.x = x or 1 CFG.jack.s = { path = mine, t = 100 }
  CFG.jack.remote = theirs and { path = theirs, at = 99 } or nil return remote_hidden(100) end''')
why = L.globals().why
gap, beam, lad = ("Animation/Props/%s/motlist/%s.motlist" % (n, n) for n in ("NarrowArea", "LowCeilingArea", "Ladder"))
scene = "Animation/Ingame/c03/c03e60_00/motlist/c03e60_00_pl0000.motlist"
hid = "you are both in a cutscene"
ok(why(scene, scene, True, True) == hid, "both in a real cutscene: hidden")
ok(why(None, None, True, True) == hid, "both in a cutscene without a move heard: hidden")
L.execute("CFG.solo = { c01_step = function() return 100 end }"); ok(why(lad, lad, True, True) == hid, "the ladder that breaks (the 13.38 fall starts on one): hidden as before")
L.execute("CFG.solo = nil"); ok(why(lad, lad, True, True) is None, "any other ladder (13.97): seen")
ok(why(gap, gap, True, True) is None, "both in the gap: shown")
ok(why(gap, None, True, True) is None and why(None, gap, True, True) is None, "only one side's move known yet: shown")
ok(why(beam, beam, True, True) is None, "both under the beam: shown")
ok(why(gap, None, True, False) is None and why(None, gap, False, True) is None, "only one of us in it: shown")
ok(why(gap, gap, True, True, 0.2) == "too close to your camera", "right at my camera: still hidden")
n = L.eval("#LOG"); why(gap, gap, True, True); why(gap, gap, True, True); ok(L.eval("#LOG") <= n + 1, "said once per change, not every frame")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
