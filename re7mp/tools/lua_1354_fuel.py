# Checks of build 13.54's burner fuel against a small stand-in of the game: py -3.12 tools/lua_1354_fuel.py (needs lupa). The functions are cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)

# 1. a crate the other player broke
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''BURNER, TABLE, READY, ROLLS = true, "BurnerBullet", true, 0
    items = {} state = {} P = { n = { loot_made = 0 } } Vector3f = { new = function(x, y, z) return { x = x, y = y, z = z } end }
    function cc(o, ...) if o == nil then return nil end local ok, r = pcall(o.call, o, ...) if ok then return r end end
    function gfield(o, n) if o == nil then return nil end local ok, r = pcall(o.get_field, o, n) if ok then return r end end
    function txt(v) return v == nil and "" or tostring(v) end
    function P.parent_name() return "sm0128_FilingCabinet" end
    GM = { f = { IsChangeDropShellStack = false, ReliefStackNum = 7 } } function GM:get_field(n) return self.f[n] end function GM:set_field(n, v) self.f[n] = v end
    function GM:call(m, a) if m == "getSetItemID(via.GameObject)" then return "" end
        if m == "coreGetSetItemID(System.String)" then assert(a == "DROP_TABLE_DEFAULT") ROLLS = ROLLS + 1 self.f.IsChangeDropShellStack = true self.f.ReliefStackNum = 70 return TABLE end error(m) end
    sdk = { typeof = function() end, create_managed_string = function(s) return s end, get_managed_singleton = function() return GM end }
    function player_object() return { call = function() return { call = function(_, m, id, box) assert(m:find("isExistWeaponSpecifyBullet") and id == "BurnerBullet" and box == true) if BURNER == nil then error("x") end return BURNER end } end } end
    function box(tab) local c = { f = { SetItemID = tab or "DROP_TABLE_DEFAULT", ChangeStackNum = -1, IsDropItem = false } } function c:get_field(n) return self.f[n] end function c:set_field(n, v) self.f[n] = v end
        function c:call(m, n) if m == "get_GameObject" then return {} elseif m == "setItem" then self.f.SetItemID = TABLE self:call("setItemCore", -1)
            elseif m == "setItemCore" then self.made = (self.made or 0) + 1 if not READY and self.f.SetItemID == "BurnerBullet" then return end self.f.IsDropItem = true local k = n == -1 and GM.f.ReliefStackNum or n
                self.f.DropItem = { call = function() end } self.f.DropItemCompo = { call = function() return k end } end end
        return { c = c, name = "box", x = 1, y = 2, z = 3 } end
    function broke(id, n) R = box() M, OWN, N = make_loot(R, id and { item = id, item_n = n } or nil) return R.c.f.SetItemID end
    function count() return R.c.f.DropItemCompo and R.c.f.DropItemCompo:call("getStackNum") end''')
L.execute(cut("function items.is_fuel(id)", "\n\n") + cut('P.FUEL = "BurnerBullet"', "-- (12.48) switches that are PRESSED").replace("local function make_loot", "function make_loot"))
g = L.globals()
ok(g.broke("HandgunBullet", 10) == "BurnerBullet" and g.count() == 70 and g.M and g.R.c.made == 1, "I have the Burner and my table says fuel: one can, my table's number")
ok(L.eval("make_loot(R, { item = 'HandgunBullet', item_n = 10 })") is False and g.R.c.made == 1, "the same box gives nothing twice")
L.execute('TABLE = "ShotgunBullet" GM.f.ReliefStackNum = 7 GM.f.IsChangeDropShellStack = false')
ok(g.broke("HandgunBullet", 10) == "HandgunBullet" and g.count() == 10 and L.eval("GM.f.ReliefStackNum") == 7 and L.eval("GM.f.IsChangeDropShellStack") is False, "my table says something else: the breaker's item, the game's numbers put back")
L.execute('TABLE = "BurnerBullet"'); ok(g.broke("-", 0) == "BurnerBullet", "theirs was empty, mine is fuel")
n = g.ROLLS; ok(g.broke("BurnerBullet", 50) == "BurnerBullet" and g.count() == 50 and g.ROLLS == n, "they got fuel: the same for me, my table is not asked")
L.execute("BURNER = false"); ok(g.broke("HandgunBullet", 10) == "HandgunBullet" and g.ROLLS == n, "no Burner here: as before, my table is not asked")
L.execute("BURNER = nil"); ok(g.broke("HandgunBullet", 10) == "BurnerBullet" and g.ROLLS == n + 1, "the Burner cannot be read: the game's table decides")
L.execute("BURNER = true READY = false"); ok(g.broke("HandgunBullet", 10) == "HandgunBullet" and g.count() == 10 and L.eval("P.fuel.n.not_made") == 1, "fuel could not be made: the breaker's item after all")
ok(g.broke("-", 0) == "DROP_TABLE_DEFAULT" and not g.M, "nor anything else: the box keeps its table")
L.execute("READY = true"); n = g.ROLLS; ok(g.broke(None, None) == "BurnerBullet" and g.R.c.made == 1 and g.ROLLS == n, "an older build that tells no item: the game's own setItem, as before")
L.execute('D = { c = { get_field = function(_, n) return n == "SetItemID" and "BurnerBullet" or {} end } } P.note_drawer(D) P.note_drawer(D)')
ok(L.eval("P.fuel.n.drawers_with_fuel") == 1, "a locker is written down once"); L.execute("for i = 1, 60 do P.fuel_note('x') end"); ok(L.eval("#P.fuel.log") == 40, "the log stays short")

# 2. fuel that was discarded for the other player
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('items = {} give = { ground_drops = { { name = "wp1001_GasCan_Get", placed = { 5, 0, 5 } } } }')
L.execute(cut("function items.is_fuel(id)", "\n\n") + cut("function give.ground_taken(", "\n\n"))
t = L.eval("items.drop_taken")
ok(not t("wp1001_GasCan_Get", 9, 0, 9), "a can of the level elsewhere is not one of the drops"); ok(not t("wp1011_HandgunBullet_Get", 5, 0, 5), "nor is another item in that place")
ok(t("wp1001_GasCan_Get", 5.2, 0, 5) and t("wp1001_GasCan_Get", 5.2, 0, 5), "the discarded can is, and still when it is looked for again")
L.execute("give.ground_drops[1] = { name = 'wp1001_GasCan_Get', placed = { 5, 0, 5 }, picked = true }"); ok(not t("wp1001_GasCan_Get", 5, 0, 5), "one I picked up myself is not")
ok("not (rec.script_drop and items.is_fuel(id))" in src and "not (items.is_fuel(id) and items.drop_taken and items.drop_taken(name, x, y, z))" in src, "both ends of the pickup ask it")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
