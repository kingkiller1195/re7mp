# 13.205: the lift's door also in Mia's tape; a skipped scene's voices are stopped, nothing else. Outside the game. Run: py -3.12 tools/lua_13205.py
import pathlib, sys
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = LuaRuntime(); L.execute("""STOPPED, N = {}, {} function snd(name, on) return { call = function(_, m) if m == "stopAll()" then STOPPED[#STOPPED + 1] = name return end return { call = function(_, w) if w == "get_Name" then return name end return on ~= false end } end } end
 LIST = { snd("Pl2000"), snd("Em3000"), snd("c04f00_00_em6000"), snd("Em3500", false), snd("Pl2000GenomeCodex"), snd("snd_gn_SND_COL_ENV_AMB"), snd("snd_bgm_EVELINE_SIGN"), snd("snd_container_ff050"), snd("MenuManager"), snd("sm0713_Generator") }
 sdk = { typeof = function(t) return t end } scene_object = function() return { call = function() return LIST end } end CFG = { mold = { items = function(t) return t end } } C = { n = {}, note = function(t) N[#N + 1] = t end }""")
L.execute(cut("function C.hush()", "function C.stop(why, now)") + " C.hush()")
ok(L.eval("table.concat(STOPPED, ' ')") == "Pl2000 Em3000 c04f00_00_em6000", "the people of the scene fall silent: not the room, the music, the level's box, the watch, or somebody who is switched off")
ok("C.hush" in cut("function C.stop(why, now)", "C.speed(1)"), "as the scene runs at its own speed again")
c = cut("X.CAGE_CH = {", "X.CAGE_EVERY_S"); ok("[6] = true" in c and "[12] = true" in c and "X.CAGE_CH[ch]" in cut("function X.cage_tick(now)", "X.cages.at > X.CAGE_LIST_S"), "the lift waits in the ship, the mine and Mia's tape")
print("all good" if not bad else f"{bad} FAILED"); sys.exit(bad and 1)
