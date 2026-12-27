# Checks of 13.67: Jack never keeps his older weapon beside the new one. py -3.12 tools/lua_1367_jackw.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
BASE = '''NOW = 100 os.clock = function() return NOW end SENT, ADDR = {}, 0 function net_send(k, t) SENT[#SENT + 1] = t end function peer_present() return true end
  function O(name) ADDR = ADDR + 1 local o, t = { a = ADDR, name = name, drawn = false }, {} o.t = t
    function o:get_address() return self.a end
    function o:call(m, v) if m == "get_Name" then return name elseif m == "get_Transform" then return t elseif m == "get_DrawSelf" then return self.drawn elseif m == "set_DrawSelf" then self.drawn = v
      elseif m == "get_GameObject" then return self else error(m) end end
    function t:call(m) if m == "get_GameObject" then return o elseif m == "get_Parent" then return self.up else error(m) end end return o end
  JACK, SCENE, JOINT = O("em3000"), O("AttackDave"), O("joint") JOINT.t.up = JACK.t
  SHOVEL, ROLLER, AXE = O("Shovel"), O("Roller"), O("FireAxe") RIGHT, LEFT = nil, nil
  MGR = { get_field = function(_, n) if n == "ManagedWeapons" then return { SHOVEL, ROLLER, AXE } end end, call = function(_, m) if m == "get_equipWeaponRight" then return RIGHT elseif m == "get_equipWeaponLeft" then return LEFT else error(m) end end }
  state = { role = "host" } enemy = { driven = {}, roots = { { name = "Em3000_n1", go = JACK } }, vision_here = function() return false end }
  CFG = { own = { MSG = 1, peer = {}, mine = {} }, marg = { jobs = {} }, molded = { find_comp = function() return MGR end }, mold = { items = function(a) return a end } }
  function hold(w) w.t.up, w.drawn = JOINT.t, true end
  function seen() local r = {} for _, w in ipairs({ SHOVEL, ROLLER, AXE }) do if w.drawn then r[#r + 1] = w.name end end return table.concat(r, ",") end
  function last() return SENT[#SENT] end
  function tick(s) for _ = 1, s * 4 do NOW = NOW + 0.25 CFG.ewpn.update(NOW) end end'''
def new(copy):
    L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute(BASE); L.execute(cut("CFG.ewpn = { on = true", "\n-- (12.149, the owner")  + "end")
    L.execute(cut("function W.on_message", "\nfunction W.report").replace("function W.", "function CFG.ewpn.").replace("W.", "CFG.ewpn.").replace("CFG.ewpn.CFG.ewpn.", "CFG.ewpn."))
    L.execute("W = CFG.ewpn EQ = {} function W.equip(_, _, it) EQ[#EQ + 1] = it.name hold(it.go) end"); L.execute('enemy.driven["Em3000_n1"] = {}' if copy else ""); return L

L = new(False); L.execute("hold(SHOVEL) RIGHT = SHOVEL tick(2)"); ok(L.eval("last()") == "w|Em3000_n1|Shovel" and L.eval("seen()") == "Shovel", "runner: a single weapon stays, and is told")
L.execute("SHOVEL.t.up, RIGHT = SCENE.t, nil tick(2)"); ok(L.eval("last()") == "w|Em3000_n1|-", "he puts the shovel down in the scene: told as an empty hand")
L.execute("hold(AXE) RIGHT = AXE tick(2)"); ok(L.eval("last()") == "w|Em3000_n1|FireAxe", "he takes the axe: only the axe is told"); ok(L.eval("SHOVEL.drawn"), "the shovel in the scene stays visible")
L.execute("AXE.drawn, RIGHT = false, nil tick(2)"); ok(L.eval("last()") == "w|Em3000_n1|-", "the axe is put away: told")
L = new(False); L.execute("tick(6)"); ok(L.eval("#SENT") == 0, "a body that never held anything tells nothing")
L.execute('W.on_message("Em3000_n1|Shovel", NOW) tick(1)'); ok(L.eval("seen()") == "Shovel", "and still takes the other game's word (12.57)")
L = new(False); L.execute('SHOVEL.t.up, SHOVEL.drawn = SCENE.t, true W.on_message("Em3000_n1|Shovel", NOW) tick(1)'); ok(L.eval("#EQ") == 0, "the shovel he has just put down is not pushed back into his hand")
L = new(False); L.execute("hold(SHOVEL) hold(AXE) RIGHT = SHOVEL tick(1)"); ok(L.eval("seen()") == "Shovel" and L.eval("last()") == "w|Em3000_n1|Shovel", "runner, an axe left over from when he was a copy: hidden")
L = new(False); L.execute("hold(SHOVEL) hold(AXE) RIGHT, LEFT = SHOVEL, AXE tick(1)"); ok(L.eval("seen()") == "Shovel,FireAxe", "two weapons in two hands: both stay")
L = new(False); L.execute("hold(AXE) RIGHT = SHOVEL tick(1)"); ok(L.eval("seen()") == "FireAxe", "the only one he shows stays, known to the manager or not")

L = new(True); L.execute('hold(SHOVEL) W.on_message("Em3000_n1|Shovel", NOW) tick(1)'); ok(L.eval("seen()") == "Shovel" and L.eval("#SENT") == 0, "copy: a single weapon stays")
L.execute('W.on_message("Em3000_n1|FireAxe", NOW) tick(2)'); ok(L.eval("seen()") == "FireAxe", "copy: old weapon, then the new one: only the new one")
L.execute('W.on_message("Em3000_n1|-", NOW) tick(1)'); ok(L.eval("seen()") == "", "copy: his hand is empty there: empty here")
L = new(True); L.execute('SHOVEL.t.up, SHOVEL.drawn = SCENE.t, true W.on_message("Em3000_n1|FireAxe", NOW) tick(1)'); ok(L.eval("seen()") == "Shovel,FireAxe", "copy whose own scene has the shovel too: it is not hidden there")
L = new(False); L.execute('hold(SHOVEL) RIGHT = SHOVEL tick(1) enemy.driven["Em3000_n1"] = {} tick(1) enemy.driven["Em3000_n1"] = nil SHOVEL.drawn = false SENT = {} tick(5)'); ok(L.eval("#SENT") == 0, "handed over and back with an empty hand: the other game's weapon is not wiped")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
