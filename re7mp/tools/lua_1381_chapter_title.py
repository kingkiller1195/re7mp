# 13.81: no load into the chapter the other player has left for the title. py -3.12 tools/lua_1381_chapter_title.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
def cut(a, b): i = src.index(a); return src[i:src.index(b, i)] + "\n"
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
L = lupa.LuaRuntime(unpack_returned_tuples=True)
L.execute('''T = 100 os = { clock = function() return T end, time = function() return 0 end } sent = {} jumps = {} state = { role = "join" }
function say() end function peer_present() return true end function net_send(k, p) sent[#sent + 1] = p end
tracer = {} CFG = { ch = 5, door = {}, story = {}, opening = { title_now = function() return CFG.title == true end }, busy = { busy = false },
    flow = { MSG = 18, peer = {}, seq = {}, armed = {}, rearm_at = {}, n = { received = 0, bad_message = 0 }, note = function() end } }
function CFG.door.chapter() return CFG.ch end''')
L.execute("local F = CFG.flow\n" + cut("function F.receive(payload)", "\n-- The rows for the panel and the debug file"))
L.execute(cut("function CFG.story.my_chapter()", "\n-- (12.6) After a long warp"))
L.execute(cut("CFG.chap = { auto = false", "\n-- Why a jump cannot be asked for now") + cut("CFG.chap.HOST_AFTER_S,", "\nfunction CFG.chap.auto_go(") + cut("CFG.chap.TELL_S", "\nfunction CFG.chap.report()"))
L.execute(cut("CFG.loadcheck = { on = true", "\n-- the story parts of this chapter") + cut("function CFG.loadcheck.update(now)", "\nfunction CFG.loadcheck.report()"))
L.execute('''CFG.chap.auto = true refuse = false
function CFG.chap.auto_go(c, why) if refuse then return false, "refused" end jumps[#jumps + 1] = c .. " " .. why return true end
function run(s) for _ = 1, s do T = T + 1 CFG.chap.update(T) CFG.loadcheck.update(T) end end
function hear(p) CFG.flow.receive(p) end
function fresh() jumps, sent, CFG.flow.peer = {}, {}, {} CFG.flow.peer_ch, CFG.flow.peer_ch_at = nil, nil CFG.chap.follow_target, CFG.chap.follow_since = nil, nil
    CFG.loadcheck.pending, CFG.loadcheck.last_start, CFG.busy.ended_at, T = nil, -1e9, nil, T + 1000 end''')
n = lambda: L.eval("#jumps")
L.execute("fresh() hear('s|6|0000abcd:5') T = T + 13 CFG.busy.ended_at = T run(30)"); ok(n() > 0, "an older script that never tells its title: as before (this is the reported fault)")
L.execute("fresh() hear('s|6|0000abcd:5') hear('c|6') T = T + 4 hear('c|3') T = T + 9 CFG.busy.ended_at = T for _ = 1, 8 do run(5) hear('c|3') end"); ok(n() == 0, "the host went to the title: a loaded save stays where it is")
L.execute("fresh() hear('c|6') T = T + 20 CFG.busy.ended_at = T run(40)"); ok(n() == 0, "the host is silent (its own load): nobody jumps to old news")
L.execute("for _ = 1, 6 do hear('c|6') run(5) end"); ok(n() > 0, "the host really plays Chapter4: still followed")
L.execute("fresh() refuse = true CFG.busy.ended_at = T for _ = 1, 4 do hear('c|6') run(5) end refuse = false for _ = 1, 6 do hear('c|3') run(5) end"); ok(n() == 0, "a refused jump is not tried again once the host is at the title")
L.execute("fresh() CFG.ch = 6 run(3)"); a = L.eval("#sent"); L.execute("CFG.title = true run(1)"); ok(a == 1 and L.eval("sent[2]") == "c|3", "my own chapter is told once, and the title at once")
L.execute("CFG.busy.busy = true sent = {} run(20)"); ok(L.eval("#sent") == 0, "nothing is told during a load")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
