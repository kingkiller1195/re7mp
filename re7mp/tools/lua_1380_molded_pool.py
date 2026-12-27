# 13.80: a dead Molded copy gives its body back to the game's pool. py -3.12 tools/lua_1380_molded_pool.py (needs lupa). The function is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''tracer = { crumb = function() end } function say() end
CFG = { deadhide = { n = {} }, marg = { jobs = {} }, mold = { points = {}, molded = function(n) return tostring(n):match("^Em4") ~= nil end }, molded = { copies = {}, find_comp = function(go) return { call = function(_, m) go.log = go.log .. m .. " " end } end,
    repool = function(c) c.go.log = c.go.log .. "repool" c.pool = nil end } }
function body(addr) local g = { up = true, drawn = false, log = "", addr = addr }
    function g:get_address() return self.addr end
    function g:call(m, v) if m == "get_Valid" then return true elseif m == "get_UpdateSelf" then return self.up elseif m == "set_UpdateSelf" then self.up = v self.log = self.log .. "sleep " elseif m == "set_DrawSelf" then self.drawn = v end end
    return g end
function try(name, pool, g) CFG.deadhide.free_molded({ rec = { name = name }, go = g, c = { go = g, pool = pool } }) local q = CFG.marg.jobs CFG.marg.jobs = {} for _, f in ipairs(q) do f() end return g.up end''')
L.execute(cut("CFG.deadhide.lain, CFG.deadhide.LAIN_S", "\nfunction CFG.deadhide.mark("))
ok(L.eval("(function() G = body(1) return try('Em4000_a', {}, G) end)()") is False and L.eval("G.log") == "recoveryAll sleep repool", "no spawn point names it: parts back, asleep, in its pool, in that order")
L.execute("CFG.mold.points = { { s = { get_field = function() return body(2) end } } }"); ok(L.eval("try('Em4000_b', {}, body(2))") is True, "a spawn point still names it: left to the game")
L.execute("CFG.molded.copies.x = { addr = 3 }"); ok(L.eval("try('Em4000_c', {}, body(3))") is True, "taken again as a copy meanwhile: left alone")
ok(L.eval("try('Em4000_d', nil, body(4))") is True, "not from a pool: left alone"); ok(L.eval("try('Em5400_e', {}, body(5))") is True, "an insect has its own way (13.59)")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
