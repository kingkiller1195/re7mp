# BioRand seeds in the script (13.55, CFG.biorand): which seed is mine, the same one on both sides, the held new game, the key items a seed can move. Against a small stand-in of the game:
# py -3.12 tools/lua_1355_biorand.py (needs lupa). The module is cut out of the real script. No file of BioRand is used.
import os, re, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
a = src.index("CFG.biorand = {"); code = src[a:src.index("\nend -- do\n", a) + 11]
# the real lists of what is one for both players, as they are now (a name that is added there is seen by this test)
def table(name):
    i = src.index("\nitems.%s = {" % name) + 1; t = src[i:]
    return t[:re.search(r"^[^\n]*?(?<!-)\}[ \t]*(--[^\n]*)?$", re.sub(r"--[^\n]*", lambda m: " " * len(m.group()), t), re.M).end()]
SHARED = table("SHARE_NAMES") + "\n" + table("SHARE_WORDS")
bad = 0
def ok(c, what):
    global bad; bad += not c; print("ok   " if c else "FAIL ", what)
FP, FP2 = "00112233aabbccdd", "ffffffffffffffff"
def cfg(more=""): return '{ ["biorand-seed"] = 1234567, ["random-items"] = true, ["random-enemies"] = false, ["extra-enemy-amount"] = 0, ["start-chapter"] = "Normal"%s }' % more
def rec(state="in", seed="1234567", fp=FP): return '{ v = 1, state = "%s", seed = "%s", fp = "%s", files = { { p = "reframework/data/BioRand7/config.json" } } }' % (state, seed, fp)
def game(record="nil", config="nil", role="host"):
    L = lupa.LuaRuntime(unpack_returned_tuples=True)
    L.execute("items = {}\n" + SHARED + "\nSHARED_NAMES, SHARED_WORDS = items.SHARE_NAMES, items.SHARE_WORDS")
    L.execute('''NOW, PEER, SENT, CHAT, H = 100, false, {}, {}, {}
    os.clock = function() return NOW end
    FILES_ = { ["re7mp_biorand.json"] = %s, ["BioRand7/config.json"] = %s }
    json = { load_file = function(n) return FILES_[n] end }
    state, RE7 = { role = "%s", remote_name = "Sam" }, {}
    items = { SHARE_NAMES = SHARED_NAMES, SHARE_WORDS = SHARED_WORDS }
    CFG = { DEFAULT_NAME = "The other player", mp = { peers = {} }, team = {} }
    function peer_present() return PEER end
    function net_send(k, p) SENT[#SENT + 1] = k .. ":" .. p end
    function net_on(k, f) H[k] = f end
    function chat_add(w, t) CHAT[#CHAT + 1] = t end
    function say() end
    imgui = { text = function(t) DRAWN = (DRAWN or "") .. t .. "|" end, text_colored = function(t) DRAWN = (DRAWN or "") .. "RED " .. t .. "|" end, button = function(t) DRAWN = (DRAWN or "") .. "[" .. t .. "]" return PRESS end }''' % (record, config, role))
    L.execute(code + "\nfunction tick(s) for _ = 1, s do NOW = NOW + 1 CFG.biorand.update(NOW) end end\nfunction hear(p) H[66](p) end")
    return L
def said(L): return L.eval("table.concat(CHAT, ' // ')")
def sent(L): return L.eval("#SENT")

# normal play: nothing is shown, held or changed
L = game(); L.execute("PEER = true tick(3) hear('s|1|none||||') hear('s|1|none|||') tick(200) CFG.biorand.panel()")
ok(L.eval("CFG.biorand.me.state") == "none" and said(L) == "" and L.eval("DRAWN") is None and L.eval("CFG.biorand.block()") is None, "nobody has a seed: no word of it, nothing held")
ok(not L.eval("CFG.biorand.own('Battery')") and not L.eval("CFG.biorand.own('WorkroomKey')"), "nobody has a seed: the key items keep their rules")
ok(4 <= sent(L) <= 6 and L.eval("SENT[1]") == "66:s|1|none|||", "a few short messages in 200 s (%d)" % sent(L))
L = game(); L.execute("PEER = true tick(120)"); ok(said(L) == "" and L.eval("CFG.biorand.block()") is None, "an older version on the other side, no seed here: nothing")
# which seed is mine
ok(L.eval("CFG.biorand.match(CFG.biorand.me, nil)") == "none", "unknown only counts with a seed here")
L = game(rec(), cfg()); ok(L.eval("CFG.biorand.me.state .. CFG.biorand.me.seed .. CFG.biorand.me.fp") == "in1234567" + FP, "the launcher's record and BioRand's settings agree")
ok(game(rec("hand"), cfg()).eval("CFG.biorand.me.state") == "in", "put in by hand, checked by the launcher")
L = game("nil", cfg()); ok(L.eval("CFG.biorand.me.state .. CFG.biorand.me.seed") == "unread1234567", "put in by hand, not checked yet: its number is known")
L.execute('FILES_["re7mp_biorand.json"] = %s PEER = true tick(31)' % rec("hand")); ok(L.eval("CFG.biorand.me.state") == "in" and FP in L.eval("SENT[#SENT]"), "the launcher finishes its check later: read again and told")
ok(game(rec(seed="99"), cfg()).eval("CFG.biorand.me.state") == "unread", "a record about another seed is not believed")
ok(game(rec(), "nil").eval("CFG.biorand.me.state") == "unread" and game(rec("installing"), "nil").eval("CFG.biorand.me.state") == "unread", "files missing or half-way: not checked")
ok(game('{ state = "in", seed = "5", fp = "%s", files = {} }' % FP, "nil").eval("CFG.biorand.me.state") == "in", "a seed without scripts")
ok(game(rec().replace("v = 1,", "v = 1, bad = true,"), cfg()).eval("CFG.biorand.me.state .. CFG.biorand.me.fp") == "unread", "(13.60) the launcher found an exchanged file: not checked")
ok(game("5", '"x"').eval("CFG.biorand.me.state") == "none", "broken files")
# two players
def pair(theirs, role="host", me=(rec(), cfg())):
    L = game(*me, role=role); L.execute("PEER = true tick(2)")
    if theirs: L.execute("hear('%s')" % theirs)
    L.execute("tick(30)"); return L
held = lambda L: L.eval("CFG.biorand.block()") is not None
L = pair("s|1|in|1234567|%s|" % FP); ok("same BioRand seed" in said(L) and not held(L) and L.eval("#CHAT") == 1, "the same seed: said once, not held")
L = pair("s|1|none|||"); ok("NO BioRand seed" in said(L) and held(L) and "Start anyway" in L.eval("CFG.biorand.block()"), "they have none: the host's new game is held")
L.execute("RE7.dlc_name = 'x'"); ok(not held(L), "a DLC start is not"); L.execute("RE7.dlc_name = nil PRESS = true CFG.biorand.panel()"); ok(not held(L), "'Start anyway' lets it through")
L.execute("hear('s|1|in|1234567|%s|') tick(3) hear('s|1|in|7|%s|') tick(3)" % (FP, FP2)); ok(held(L), "... once: another mismatch later is held again")
ok(held(pair("s|1|in|7|%s|" % FP2)) and held(pair("s|1|in|1234567|%s|" % FP2)) and held(pair("s|1|in|7|%s|" % FP, me=("nil", "nil"))), "another number, other files, a seed only there: held")
ok(held(pair("s|1|unread|7||")), "two numbers are a mismatch even when the files were not checked")
L = pair("s|1|unread|1234567||"); ok(not held(L) and "could not be compared" in said(L), "their files could not be read: said, not held")
L = pair(None); ok(not held(L) and "does not say" in said(L), "an older version there: said after a while, not held")
L = pair("s|1|none|||", role="join"); ok(not held(L) and "NO BioRand seed" in said(L), "a joiner shows it and holds nothing")
L = pair("s|1|none|||"); L.execute("PEER = false tick(3)"); ok(not held(L) and L.eval("next(CFG.biorand.others)") is None, "they left: nothing held")
for p in ("s|1|maybe|||", "s|2|in|1|x|", "s|1|in|1|zz|", "junk", "s|1|in|1|1|a|b"): L.execute("hear('%s')" % p)
ok(L.eval("next(CFG.biorand.others)") is None, "odd messages are dropped")
# a lobby of 4: everybody counts, by the name in the message
L = game(rec(), cfg()); L.execute("PEER = true CFG.team.me = 'Host|y' CFG.mp.peers = { { name = 'Ben' }, { name = 'Kim' } } tick(2) hear('s|1|in|1234567|%s|Sam') hear('s|1|in|1234567|%s|Ben') hear('s|1|none|||Kim') tick(3)" % (FP, FP))
ok(held(L) and "Kim has NO" in L.eval("CFG.biorand.block()") and L.eval("SENT[1]").endswith("|Host y"), "player 4 without the seed holds it")
L.execute("hear('s|1|in|1234567|%s|Kim') tick(3)" % FP); ok(not held(L), "all four have it: free")
L.execute("CFG.mp.peers = { { name = 'Ben' } } tick(20)"); ok(L.eval("CFG.biorand.others.Kim") is None and L.eval("CFG.biorand.others.Ben") is not None, "one who left is forgotten")
# parts that are not supported
L = game(rec(), cfg(', ["random-events"] = true').replace('["random-enemies"] = false', '["random-enemies"] = true')); L.execute("PEER = true tick(400) CFG.biorand.panel()")
ok(said(L).count("does not support yet") == 1 and "extra enemies" in said(L) and "random events" in L.eval("DRAWN"), "enemies and events: said once, and in the panel")
# the key items BioRand moves today: its supported keys minus the ones it leaves in place (KeyItemLocationModifier.cs, da783a32a1)
L = game(rec(), cfg())
moved = "3CrestKeyA 3CrestKeyB Battery PendulumClock MorgueKey WorkroomKey TalismanKey Crank SilhouettePazzlePiece SilhouettePazzlePieceOldHouse EvCable EvOpener SpareKey EthanCarKey".split()
stay = "ChainCutter EntranceHallKey HandAxe Fuse FuseCh4 FloorDoorKey 3CrestKeyC Lantern LucasCardKey LucasCardKey2 SerumComplete Candle_Lighted MasterKey SerumMaterialA SerumMaterialB SerumTypeE Coin Herb Handgun_G17".split()
ok(all(L.eval("CFG.biorand.own('%s')" % i) for i in moved) and L.eval("(function() local n = 0 for _ in pairs(CFG.biorand.MOVED) do n = n + 1 end return n end)()") == len(moved), "the 14 key items it moves are each player's own")
ok(not any(L.eval("CFG.biorand.own('%s')" % i) for i in stay) and not L.eval("CFG.biorand.own(nil)"), "the ones it leaves in place, and everything else, keep their rules")
# (13.60) every name that is one for both in normal play is in MOVED or STAY: a new one has to be looked up in docs/BIORAND.md and put into one of them (until then it is each player's own)
new = L.eval("""(function() local B, out = CFG.biorand, {}
    for n in pairs(items.SHARE_NAMES) do if not B.MOVED[n] and not B.STAY[n] then out[#out + 1] = n end end
    for _, w in ipairs(items.SHARE_WORDS) do local known = false
        for _, t in ipairs({ B.MOVED, B.STAY }) do for n in pairs(t) do known = known or n:find(w, 1, true) ~= nil end end
        for _, n in ipairs(B.STAY_WORDS) do known = known or n == w end
        if not known and w ~= "doghead" and w ~= "statue" then out[#out + 1] = w end end
    return table.concat(out, " ") end)()""")
ok(new == "" and L.eval("(function() local n = 0 for _ in pairs(items.SHARE_NAMES) do n = n + 1 end return n end)()") >= 13, "every shared name was checked against BioRand" + (": NOT " + new if new else ""))
L.execute("items.SHARE_NAMES.talismankey = true items.SHARE_NAMES.morguekey = true items.SHARE_NAMES.lantern = true items.SHARE_NAMES.silhouettepazzlepiece = true items.SHARE_NAMES.brandnewkey = true items.SHARE_WORDS[#items.SHARE_WORDS + 1] = 'oddkey'")
ok(all(L.eval("CFG.biorand.own('%s')" % i) for i in ("TalismanKey", "MorgueKey", "SilhouettePazzlePiece", "BrandNewKey", "OddKey_2")) and not any(L.eval("CFG.biorand.own('%s')" % i) for i in ("Lantern", "SpringCoil", "FoundFootage030", "Coin", "TreasureMap01")), "made one for both later: the crow and scorpion key, the statuettes and a name nobody checked are each player's own on a seed; the lantern and the winding key are not")
L2 = game(); L2.execute("items.SHARE_NAMES.brandnewkey = true"); ok(not L2.eval("CFG.biorand.own('BrandNewKey')") and not L2.eval("CFG.biorand.own('TalismanKey')"), "... and without a seed the lists alone decide")
# (13.60) heard before their name is known: found again under the name, and held
L = game(rec(), cfg()); L.execute("state.remote_name = nil PEER = true tick(1) hear('s|1|none|||') tick(1) state.remote_name = 'Sam' tick(12)")
ok(held(L) and "Sam has NO" in L.eval("CFG.biorand.block()"), "their word came before their name: still theirs")
L.execute("state.remote_name = 'Ben' tick(1)"); ok(not held(L), "somebody else in their place: what Sam said does not count for Ben")
# the places in the script that ask it
n = len(re.findall(r"if CFG\.biorand and CFG\.biorand\.own\(id\) then", src))
ok(n == 3 and "local found = not (CFG.biorand and CFG.biorand.own(L.key)) and K.found(L, away)" in src and "if not (CFG.biorand and CFG.biorand.own(id)) then pcall(CFG.sharedkey.taken" in src and "not (CFG.biorand and CFG.biorand.block()) then f = f + FLAG_SEES" in src and "64, 66, 73, 74, 26, 37, 40, 54, 75, 76, 77, 79, 80, 83 }" in src, "the item sync (both ways), the shared key net, the ready flag and the route ask it")
rep = L.eval("CFG.biorand.report()"); ok(rep["mine"]["check_code"] == FP and "Sam" not in str(L.eval("(function() local r = CFG.biorand.report() local s = '' for k, v in pairs(r) do s = s .. tostring(k) .. tostring(v) end return s end)()")), "the report has the check code and no names")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
