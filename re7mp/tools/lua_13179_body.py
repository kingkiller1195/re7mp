# 13.179: a stand-in Ethan that is up is not taken down again to look for a character this game cannot load
import re, pathlib, lupa
src = pathlib.Path(__file__).resolve().parent.parent.joinpath("lua/re7mp.lua").read_text(encoding="utf8")
steps = set(re.findall(r'R\.stage = "(\w+)"', src))
L = lupa.LuaRuntime()
L.execute("CFG = { who = {} }")
L.execute(re.search(r"^CFG\.who\.STANDS = .*$", src, re.M).group(0))
cond = re.search(r"^    if (W\.unavailable and W\.unavailable == want and .*) then\r?$", src, re.M).group(1)
f = L.eval("function(stage, plays) local W = CFG.who W.unavailable, W.gave_up_at, W.AGAIN_S = 'zoe', 0, 10 W.playing = function() return plays end "
           "local R, want, now = { stage = stage }, 'zoe', 11 local player_object = function() return 1 end local stands = W.STANDS[R.stage] == true return (" + cond + ") == true end")
bad = 0
for stage, plays, want in (("running", "ethan", False), ("go", "ethan", False), ("size", "ethan", False), ("parts", "ethan", False), ("make", "ethan", True), ("failed", "ethan", True), ("running", "zoe", True)):
    ok = f(stage, plays) is want
    bad += not ok
    print("ok   " if ok else "WRONG", stage, "I play", plays, "-> tried again:", want)
for s in ("parts", "size", "go", "running"):
    if s != "running" and s not in steps: bad += 1; print("WRONG: no step is called", s)
print("all good" if not bad else "FAILED"); raise SystemExit(bad > 0)
