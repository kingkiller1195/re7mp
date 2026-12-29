# (13.135) No message is lost between the script and re7mp.exe. Runs the script's own message code (from "local netmsg" to the end of read_messages) with files that are tables.
#   python tools/lua_13135_messages.py      needs: pip install lupa
import re, sys, pathlib
from lupa import LuaRuntime
src = (pathlib.Path(__file__).parent.parent / "lua" / "re7mp.lua").read_text(encoding="utf-8")
a = src.index("local netmsg = {")
b = src.index("\n-- Chat\n", a)
part = src[a:b]
part = re.sub(r"CFG\.hostdiff\.KIND = 60.*?\n-- \(13\.30\) 4-PLAYER", "-- (13.30) 4-PLAYER", part, flags=re.S)
L = LuaRuntime(unpack_returned_tuples=True)
L.execute("""
CLOCK, WRITTEN, INBOX, FAIL = 100, nil, nil, false
local real = os
os = setmetatable({ clock = function() return CLOCK end }, { __index = real })
function say(t) SAID = t end
local function copy(t) if type(t) ~= "table" then return t end local o = {} for k, v in pairs(t) do o[k] = copy(v) end return o end
FILES = { MSG_OUT_FILE = "out", MSG_IN_FILE = "in", bread = function() return copy(INBOX) end, bwrite = function(_, t) if FAIL then return false end WRITTEN = copy(t) return true end }
CFG = { mp = {}, bridge = { msg = { QUIET_S = 0.25, ACTIVE_S = 3, ACTIVE_GAP_S = 0.016, next_at = 0, heard_at = -100, throttled = 0, reads = 0, BUDGET_S = 1, queue = {}, qi = 1, deferred_frames = 0, longest_queue = 0 },
    read = function() return copy(INBOX) end } }
""")
L.execute(part + "\nnet_send_, net_on_, flush, prime, read_all, N = net_send, net_on, flush_messages, prime_messages, read_messages, netmsg")
bad = 0
def check(ok, what):
    global bad
    bad += 0 if ok else 1
    print(("ok    " if ok else "FAIL  ") + what)
run = L.execute
# 1. 200 messages in one frame; re7mp.exe looks after every write
run("""
SEEN, ORDER = 0, true
function exe_looks() for _, m in ipairs(WRITTEN and WRITTEN.msgs or {}) do if m.id > (LAST or 0) then LAST = m.id SEEN = SEEN + 1 if m.p ~= "m" .. SEEN then ORDER = false end end end end
for i = 1, 200 do net_send_(3, "m" .. i) end
flush(CLOCK) exe_looks()
""")
check(L.eval("SEEN == 200 and ORDER"), "200 messages sent in one frame all leave, in order")
run("for i = 201, 260 do CLOCK = CLOCK + 0.1 net_send_(3, 'm' .. i) flush(CLOCK) exe_looks() end")
check(L.eval("SEEN == 260 and ORDER and #N.outbox <= 20 and N.lost == 0"), "the outbox is small again afterwards")
# 2. a write that fails is made again by itself
run("FAIL = true CLOCK = CLOCK + 0.1 net_send_(3, 'm261') flush(CLOCK) FAIL = false CLOCK = CLOCK + 0.1 flush(CLOCK) exe_looks()")
check(L.eval("SEEN == 261 and N.write_failed == 1"), "a failed write is tried again without a new message")
# 3. a script that has just been loaded skips everything that was there, also what is not in the file yet
run("INBOX = { epoch = 5, top = 150, lost = 0, msgs = {} } for i = 1, 64 do INBOX.msgs[i] = { n = i, k = 3, p = 'old' } end GOT = {} net_on_(3, function(p) GOT[#GOT + 1] = p end) prime()")
run("CLOCK = CLOCK + 1 read_all() flush(CLOCK)")
check(L.eval("#GOT == 0 and WRITTEN.got == 150 and WRITTEN.gotep == 5"), "a freshly loaded script starts after all of them and says so")
# 4. re7mp.exe's side (src/inbox.hpp): 300 came during a load; the window moves on as the script reads
run("""
Q = {} for i = 151, 450 do Q[#Q + 1] = { n = i, k = 3, p = "n" .. i } end
for _ = 1, 40 do
    while Q[1] and Q[1].n <= WRITTEN.got do table.remove(Q, 1) end
    INBOX = { epoch = 5, top = 450, lost = 0, msgs = { table.unpack(Q, 1, math.min(64, #Q)) } }
    CLOCK = CLOCK + 0.1 read_all() flush(CLOCK)
end
OK = #GOT == 300 for i, p in ipairs(GOT) do if p ~= "n" .. (150 + i) then OK = false end end
""")
check(L.eval("OK"), "300 messages of a long load all arrive, once each, in order")
# 5. another run of re7mp.exe
run("INBOX = { epoch = 6, top = 2, msgs = { { n = 1, k = 3, p = 'a' }, { n = 2, k = 3, p = 'b' } } } GOT = {} CLOCK = CLOCK + 1 read_all() CLOCK = CLOCK + 0.1 flush(CLOCK)")
check(L.eval("#GOT == 2 and WRITTEN.got == 2 and WRITTEN.gotep == 6"), "a new run of re7mp.exe counts from the beginning")
# 6. an older re7mp.exe (no top, no lost)
run("INBOX = { epoch = 7, msgs = { { n = 9, k = 3, p = 'z' } } } GOT = {} CLOCK = CLOCK + 1 read_all()")
check(L.eval("#GOT == 1"), "an older re7mp.exe still works")
# 7. the shared item box: twelve kinds of item and a weapon in one visit
a = src.index("X.ROOM = 165")
b = src.index("function X.update(now)", a)
run("X = { MSG = 37, n = { told = 0 } } BOX = {} net_send_old = net_send_ function net_send(k, p) assert(#p <= 180, 'too long') BOX[#BOX + 1] = p end\n" + src[a:b])
run("""
want, parts = {}, {}
for i = 1, 12 do parts[i] = "SomeLongItemName" .. i .. ":+1" .. i end parts[13] = "GrenadeLauncher:+1@1/23/23*1/24*0/25*0"
X.tell(parts, 123.456)
back, nums = {}, {}
for _, p in ipairs(BOX) do for e in p:match("^b|(.+)$"):gmatch("[^;]+") do if e:match("^u%d+$") then nums[e] = true else back[#back + 1] = e end end end
SAME = #back == #parts for i, e in ipairs(parts) do if back[i] ~= e then SAME = false end end
k = 0 for _ in pairs(nums) do k = k + 1 end
""")
check(L.eval("SAME and #BOX > 1 and k == #BOX"), "a full visit to the item box goes in several messages, nothing cut")
# 8. (13.136) whose turn it is at the item box: two and three games, real update / receive
a, b = src.index("X.ROOM = 165"), src.index("-- the method of `obj`'s type named `name`")
c = src.index("function X.receive(payload)"); d = src.index("net_on(X.MSG", c)
GAME = """
function game(role)
    local G = { NOW = 0, OUT = {}, BOX = { Herb = 1 }, OPEN = false }
    local env = setmetatable({ state = { role = role, remote_name = "x" }, CFG = {}, draw = { text = function() G.drawn = true end }, sdk = {}, peer_present = function() return true end }, { __index = _G })
    local seed = #ALL + 5
    env.os = { clock = function() return G.NOW end, time = function() return seed end }
    env.net_send = function(k, p) G.OUT[#G.OUT + 1] = p end
    env.X = { MSG = 37, on = true, EVERY = 0.1, at = -100, pending = {}, PENDING_S = 600, APPLY_MAX = 4, APPLY_EVERY = 0.5, apply_at = -100, guns = {}, n = setmetatable({}, { __index = function() return 0 end }) }
    env.X.note = function() end
    env.X.count = function() local t = {} for k, v in pairs(G.BOX) do t[k] = v end return t end
    env.X.box_open = function() return G.OPEN end
    env.X.apply_one = function(id, n) G.BOX[id] = (G.BOX[id] or 0) + n end
    assert(load(CODE, "x", "t", env))()
    G.X = env.X ALL[#ALL + 1] = G return G
end
function run(s) -- 0.1 s steps, a message takes one
    for _ = 1, math.floor(s * 10 + 0.5) do
        T = T + 0.1
        local all = {}
        for _, g in ipairs(ALL) do all[g], g.OUT = g.OUT, {} end
        for _, g in ipairs(ALL) do g.NOW = T end
        for from, l in pairs(all) do for _, p in ipairs(l) do for _, g in ipairs(ALL) do if g ~= from then g.X.receive(p) end end end end
        for _, g in ipairs(ALL) do g.X.at = -100 g.X.update(T) end
    end
end
function waits(g) return g.X.wait_why(T) ~= nil end
"""
L.globals().CODE = src[a:b] + src[c:d]
L.execute("ALL = {} T = 0 " + GAME)
L.execute("""
A, B, C = game("host"), game("join"), game("join") run(1) w0 = waits(B)
A.OPEN = true run(1) w1 = waits(B) and waits(C) and not waits(A) run(30) w2 = waits(B)
A.BOX.Herb = 0 A.OPEN = false run(0.2) w3 = waits(B) or B.BOX.Herb == 0 run(1.5) w4, herb = waits(B), B.BOX.Herb + C.BOX.Herb
B.OPEN = true C.OPEN = true run(3) both = (B.X.second and 1 or 0) + (C.X.second and 1 or 0) red = (B.drawn or C.drawn) and not A.drawn
B.OPEN, C.OPEN = false, false run(1) w5 = waits(A) or waits(B) or waits(C)
A.OPEN = true run(1) B.OPEN = true run(5) s1, s2 = A.X.second, B.X.second B.OPEN = false run(1)
ALL = { B, C } run(5) w6 = waits(B) run(5) w7 = waits(B)
""")
check(L.eval("not w0 and w1 and w2"), "the box waits while somebody is at it, however long")
check(L.eval("w3 and not w4 and herb == 0"), "and until what they took is out of my box too")
check(L.eval("both == 1 and red and not w5"), "opened at the same moment: exactly one is asked to shut it")
check(L.eval("not s1 and s2"), "whoever comes second is the one who is asked")
check(L.eval("w6 and not w7"), "somebody who is gone holds nobody for longer than 8 s")
sys.exit(1 if bad else 0)
