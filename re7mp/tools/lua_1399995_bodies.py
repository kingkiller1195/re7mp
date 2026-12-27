# 13.99995: the same fall, the closed hand, what hangs on somebody is no prop. py -3.12 tools/lua_1399995_bodies.py (needs lupa). Functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''T = 100 LAY = { b = 10, m = 3501, f = 5 } played = {} set = 0
CFG = { door = { get = function(o, m) if m == "getLayer" then return LAY elseif m == "get_MotionBankID" then return LAY.b elseif m == "get_MotionID" then return LAY.m elseif m == "get_Frame" then return LAY.f end end, try = function(o, m, v) LAY.f = v set = set + 1 end },
    eanim = { EMPTY = 65535, FPS = 60, motion_of = function() return {} end, has_clip = function() return true end, play = function(l, b, m, f) l.b, l.m, l.f = b, m, f played[#played + 1] = b .. "/" .. m return true end },
    mold = { molded = function(n) return n:match("^Em4") ~= nil end }, molded = { n = {}, copies = {}, corpses = {}, is_there = function() return true end } }
enemy = { remote = {} } function die(n, c) CFG.molded.corpses = { [n] = { c = c or { go = {}, xf = {} }, at = T } } played = {} end
function said(n, b, m, f, alive) enemy.remote[n] = { alive = alive == true, bank = b, motion = m, frame = f, frame_at = T } end''')
L.execute(cut("CFG.molded.FALL = {", "\nfunction CFG.molded.dying_tick(now)"))
L.execute("die('Em4000_a') said('Em4000_a', 40, 7000, 3) CFG.molded.same_fall(T)"); ok(L.eval("played[1]") == "40/7000" and L.eval("LAY.f") == 3, "the host's death clip, at its frame")
L.execute("T = T + 0.6 said('Em4000_a', 40, 8220, 1) CFG.molded.same_fall(T)"); ok(L.eval("played[2]") == "40/8220", "and the next one")
L.execute("for i = 1, 20 do T = T + 0.11 LAY.b, LAY.m = 10, 3500 said('Em4000_a', 40, 8220, i * 6) CFG.molded.same_fall(T) end"); ok(L.eval("#played") == 7, "the body's own action covers it again and again: six times at most")
L.execute("LAY = { b = 40, m = 8220, f = 2 } die('Em4000_a') said('Em4000_a', 40, 8220, 60) CFG.molded.same_fall(T)"); ok(L.eval("#played") == 0 and L.eval("LAY.f") == 60, "the right clip, behind: brought level")
L.execute("LAY = { b = 0, m = 0, f = 0 } die('Em4000_a', { go = {}, xf = {}, dead_here = true }) CFG.molded.same_fall(T)"); ok(L.eval("#played") == 0, "it died here first: left lying")
L.execute("die('Em4000_a') said('Em4000_a', 20, 1010, 60) CFG.molded.same_fall(T) die('Em5400_a') said('Em5400_a', 40, 1, 1) CFG.molded.same_fall(T)"); ok(L.eval("#played") == 0, "no death clip, or an insect: nothing")
L.execute("die('Em4000_a') said('Em4000_a', 40, 8220, 1) CFG.molded.copies.Em4000_a = {} CFG.molded.same_fall(T)"); ok(L.eval("#played") == 0, "out again already: nothing")
# the hand
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("LOW = true CFG = { mbank = { on = true, act_on = true, REMOTE_TTL = 5, ACT_TTL = 1, remote = { at = 10 }, overlay_remote = function() end }, jack = { active = function() end }, gmot = { GUN_POSE = true, ITEM_SET = 200, GUN = { STAND = 2001 }, carried_low = function() return LOW end } }")
L.execute(cut("CFG.gmot.FINGERS = 125", "\nCFG.gmot.gun_has = {}"))
ok(L.eval("(function() local w = CFG.gmot.low_fingers({}, 10) return w and w.mask == 125 and w.type == 200 and w.motion == 2001 end)()") is True, "a bomb carried low: the right fingers of the item pose")
ok(L.eval("(function() CFG.mbank.act_remote = { at = 10 } local a = CFG.gmot.low_fingers({}, 10) CFG.mbank.act_remote = nil LOW = false return a == nil and CFG.gmot.low_fingers({}, 10) == nil end)()") is True, "not while it is thrown, not with anything else")
# props
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute("P = {} function T(names) local t for i = #names, 1, -1 do local up, n = t, names[i] t = { call = function(s, m) if m == 'get_Parent' then return up elseif m == 'get_Name' then return n end return s end } end return t end")
L.execute(cut("local function body_name(lname)", "\n-- every REFRESH_S: the props of the scene").replace("local function ", "function "))
ok(L.eval("P.hangs(T({ 'WoodChip', 'R_Hand', 'Em2000_n1' })) and not P.hangs(T({ 'sm1196_Tire01A', 'c03_Garage_dynamic' })) and not P.hangs(T({ 'loose' }))") is True, "in somebody's hand; in a room; nowhere")
ok(L.eval("weaponish_name('woodchip') and weaponish_name('sm9344_dolla_rigidbody02') and not weaponish_name('sm1436_ballplastic01b_havoktumble') and not weaponish_name('sm0045_can01a_nonbreakdynamic')") is True, "chip and doll parts out, ball and can stay")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
