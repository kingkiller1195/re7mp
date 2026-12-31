# 13.160: the title's "Versus Mode" words are written in the menu's own update, never while it is drawn, and only when they are not there. Run: py -3.12 tools/lua_13160_vr_menu.py
import pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua/re7mp.lua").read_text(encoding="utf-8").replace("\r\n", "\n")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
i = src.index("CFG.versus = {"); body = src[i:src.index("function CFG.versus.tick(now)", i)]
L = LuaRuntime(); L.execute('''NOW = 0 os.clock = function() return NOW end CFG = {} WRITES, DRAW = 0, 0
 local function guid(s) return { call = function() return s end } end
 local function obj(tn, m) return setmetatable({ call = function(o, w, ...) return m[w](o, ...) end, get_address = function(o) return tostring(o) end, get_type_definition = function() return { get_full_name = function() return tn end } end }, {}) end
 SLOTS = {}
 for i = 0, 3 do
   local s = { row = i, id = "id" .. i, msg = "" }
   s.text = obj("via.gui.Text", { get_Name = function() return "m_name" end, get_Next = function() end, get_MessageId = function() return guid(s.id) end, set_MessageId = function(_, g) s.id = g.call() s.msg = "row" end,
     set_Message = function(_, x) if BAD then error("dead") end WRITES = WRITES + 1 s.msg = x end })
   s.item = obj("via.gui.SelectItem", { get_ListIndex = function() return s.row end, get_Child = function() return s.text end, get_Next = function() return SLOTS[i + 2] and SLOTS[i + 2].item end })
   SLOTS[i + 1] = s
 end
 local rows = {} for i = 0, 7 do rows[i] = { get_field = function() return guid("id" .. i) end } end
 local list = { call = function(_, w, i) if w == "get_Count" then return 8 end return rows[i] end }
 local gl = { call = function(_, w) if w == "get_ItemMax" then return 8 end return SLOTS[1].item end }
 STEP = 0
 GO = { get_address = function() return "go" end, call = function() return true end }
 MENU = { call = function() return GO end, get_field = function(_, f) if f == "_Step" then return { call = function() return STEP end } elseif f == "_StepParam" then return list end return { call = function() return gl end } end }
 re = { on_pre_gui_draw_element = function() DRAW = DRAW + 1 end }
 sdk = { to_managed_object = function() return MENU end, find_type_definition = function(t) return { get_method = function(_, m) return t .. "." .. m end } end, hook = function(m, a, b) HOOK, PRE, POST = m, a, b end }''')
L.execute(body); L.execute('CFG.versus.menu, CFG.versus.menu_go = MENU, "go" function frame(s) NOW = NOW + (s or 0.01) PRE({ 0, 1 }) return POST(7) end')
ok(L.eval("DRAW") == 0 and L.eval("HOOK") == "app.TitleSubMenu.updateStepMain", "nothing is hung on the drawing; the menu's own update is")
L.execute("for i = 1, 20 do frame() end"); ok(L.eval("WRITES") == 0, "our line is not on the screen: nothing is written")
L.execute("for i, s in ipairs(SLOTS) do s.row = i + 0 s.id = 'id' .. i end for i = 1, 20 do frame() end"); ok(L.eval("WRITES") == 1 and L.eval("SLOTS[4].msg") == "VERSUS MODE", "scrolled to it: written once, not on every picture")
L.execute("SLOTS[4].id, SLOTS[4].msg = 'other', '' frame()"); ok(L.eval("SLOTS[4].msg") == "VERSUS MODE", "the game wrote over it: there again on the next step")
L.execute("CFG.versus.say_till = NOW + 1 frame()"); ok(L.eval("SLOTS[4].msg") == "UNDER CONSTRUCTION", "pressed: under construction")
L.execute("W = WRITES STEP = 3 for i = 1, 20 do frame() end"); ok(L.eval("WRITES == W"), "another list is in use: left alone")
L.execute("STEP = 0 BAD = true for i = 1, 6 do CFG.versus.menu = MENU SLOTS[4].id = 'x' .. i frame() end"); ok(L.eval("CFG.versus.on == false and frame() == 7"), "it fails five times: given up for good, the menu goes on")
raise SystemExit(1 if bad else 0)
