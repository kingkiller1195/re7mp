"""13.9997: a ladder's rungs and an enemy's hold on the other player's body, run outside the game with the real functions.   py -3.12 tools/lua_1399_step.py
The hip and object heights are the keys of pl0000_Hands_Ladder-Up_L (30 frames), read in the game's Ladder.motlist."""
import random
import lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
def cut(a, b):
    i = src.index(a); return src[i:src.index(b, i)]
bad = 0
def ok(v, t):
    global bad
    print("ok   " if v else "WRONG", t); bad += 0 if v else 1
HIP = [(0, .764), (1, .764), (2, .781), (4, .807), (7, .864), (9, .938), (11, .923), (14, .848), (18, .752), (22, .757), (26, .761), (30, .764)]
def curve(k, f):
    f = max(k[0][0], min(k[-1][0], f))
    for (a, x), (b, y) in zip(k, k[1:]):
        if f <= b: return x + (y - x) * (f - a) / (b - a)
OBJ = [(0, 0), (12, 0), (22, .3), (30, .3)]
def world():
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute('''NOW = 0 os.clock = function() return NOW end state = { role = "join" } enemy = { driven = {}, roots = {} } sdk = { typeof = function(x) return x end }
    peer_present = function() return true end say = function() end SENT = {} function has() return false end
    CFG = { low = { nr = { sent = 0, received = 0, used_frames = 0, bad = 0 }, send = function(k, a) SENT[#SENT + 1] = { k, a } end }, gmot = {}, door = { get = function(o, m) return o[m] and o[m](o) end } }
    CFG.jack = { n = {}, s = {}, BANK = 30 } CFG.low.root_finish = function(c) return c.x, c.y, c.z, c.yaw end''')
    L.execute(cut("CFG.low.ROOT, CFG.low.ROOT_HZ", "CFG.low.ROOT_REST_S"))
    L.execute("CFG.low.ROOT_DELAY_S = 0.15")
    L.execute(cut("function CFG.low.on_remote_root(", "-- (13.52, 23 Dec, the owner: \"the stand in also"))
    L.execute(cut("function CFG.low.root_place(", "function CFG.low.root_finish("))
    L.execute(cut("function CFG.jack.holder_frame(r)", "function CFG.jack.want(rec, now)"))
    return L
def climb(new, seed):
    """20 rungs; 60 pictures a second here, places 30 and rungs 12 a second from there, 60 to 180 ms on the way in the order they were sent. Returns the worst step back down (m)."""
    random.seed(seed); L = world(); g = L.globals(); P = 30 / 60
    mail, last, n_r, n_l, t = [], 0, 0, 0, 0.0
    start = None; high = 0; drop = 0; errs = []; old_start = None; seen = -1
    while t < 20 * P:
        g.NOW = 100 + t; f = (t % P) * 60; rung = int(t / P); y = rung * .3 + curve(OBJ, f)
        at = max(last, t + random.uniform(.06, .18))
        if t >= n_r / 30: mail.append((at, "r", f"0.0_{y:.3f}_0.0_0.0_{100 + t:.3f}")); n_r += 1; last = at
        if t >= n_l / 12: mail.append((at, "l", f"{4 + rung % 2}_{rung}_{f:.1f}_{100 + t:.3f}")); n_l += 1; last = at
        while mail and mail[0][0] <= t:
            a, k, m = mail.pop(0)
            if k == "r": L.eval("CFG.low.on_remote_root")(m, 100 + t)
            else:
                L.eval("CFG.jack.lad_heard")(m, 100 + t)
                _, r, fr, _ = m.split("_")
                if int(r) != seen: seen, old_start = int(r), t - float(fr) / 60  # the old way: from the frame told, when it was heard
        got = L.eval("CFG.low.root_place")(100 + t)
        if got and t > 1:
            by = got[1]
            if new:
                q = L.eval("CFG.jack.lad_now")(100 + t); fr = q[2] if isinstance(q, tuple) else None
            else: fr = min(30, (t - old_start) * 60)
            if fr is not None:
                h = by + curve(HIP, fr); high = max(high, h); drop = max(drop, high - h)
        t += 1 / 60
    return drop
true_drop = 0; hi = 0
for i in range(600):
    t = i / 60; h = int(t / .5) * .3 + curve(OBJ, (t % .5) * 60) + curve(HIP, (t % .5) * 60); hi = max(hi, h); true_drop = max(true_drop, hi - h)
old = max(climb(False, s) for s in range(4)); neu = max(climb(True, s) for s in range(4))
print(f"      the hip goes back down on the way up by at most: in the climber's own game {true_drop*100:.1f} cm, before {old*100:.1f} cm, now {neu*100:.1f} cm")
ok(old > true_drop + .05, "the old way shows the twitch"); ok(neu < true_drop + .03, "now it is within 3 cm of the climber's own game")
L = world(); L.execute('CFG.jack.lad_tell(4, 3.2, true, 12.5) CFG.jack.lad_tell(5, 1, true, 13)')
ok(L.eval("SENT[1][1] == 'lad' and SENT[1][2] == '4_1_3.2_12.500' and SENT[2][2]:match('^5_2_') ~= nil"), "a rung goes out as one event, each with its number")
ok(L.eval("SENT[1][2]:match('^[%w_%.%-]+$') ~= nil"), "and only with signs the event parser takes")
ok(L.eval("CFG.jack.lad_now(13)") is None, "nothing told (an older script): the old way")
# a hold: the enemy at 1.05, the body told 0.25 s late
L = world(); L.execute('''local function v(x, z) return { x = x, y = 0, z = z } end
function mk(id, x) local l = { get_Jacked = function() return true end, get_MotionID = function() return id end, get_Frame = function() return EF end }
  local m = { getLayer = function() return l end } return { go = { ["getComponent(System.Type)"] = function() return m end }, xf = { call = function() return v(x, 0) end } } end
enemy.driven = { Em2000 = mk(31, 1), Em2000_far = mk(31, 30), Em3000 = mk(31, 0.5) }
CFG.body = { xf = { call = function() return v(0, 0) end } } BF, SETS = 0, 0
LAY = { call = function(_, m, x) if m == "set_Frame" then BF, SETS = x, SETS + 1 end end }
CFG.gmot.build_layer = function() return LAY end CFG.gmot.num = function(_, n) return n == "get_Frame" and BF or 335 end CFG.gmot.cur = { key = "k" }
R = { path = "Animation/Enemy/em2000/motlist/Battle1/em2000Chapter1Battle1_Finish_PL.motlist", clip = 31 }''')
worst = 0
for i in range(300):
    L.execute(f"EF = {i * 1.05} T = CFG.jack.holder_frame(R) SP = CFG.jack.pace({{}}, 'k', nil, T) BF = BF + SP" if i > 15 else "EF = 0")
    if i > 20: worst = max(worst, abs(L.eval("EF - BF")))
ok(worst < 4, f"a hold at boss speed 1.05: never more than {worst:.1f} frames from her (without it: 15 frames late and 15 more by the end)")
ok(L.eval("SETS") == 1, "put to her frame once, then only the speed")
L.execute("R.clip = 30"); ok(L.eval("CFG.jack.holder_frame(R)") is None, "she plays another number: not followed")
L.execute("R.clip = 31 enemy.driven = {}"); ok(L.eval("CFG.jack.holder_frame(R)") is None, "nobody there: the frame that was told")
print("ALL OK" if not bad else f"{bad} WRONG"); raise SystemExit(bad)
