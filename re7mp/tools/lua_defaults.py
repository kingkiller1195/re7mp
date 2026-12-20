"""(13.13) The shipped settings reach a player who already has a settings file, once, without undoing what they chose in re7mp.exe.  py -3.12 tools/lua_defaults.py"""
import json, re
import lupa.lua54 as lupa
src = open("lua/re7mp.lua", encoding="utf-8").read().replace("\r\n", "\n")
a = src.index("\nfunction CFG.defaults.get()"); b = src.index("\nfunction CFG.defaults.report()")
shipped = json.load(open("data/re7mp/defaults.json", encoding="utf-8"))
bad = 0
def check(what, ok, extra=""):
    global bad; bad += not ok; print(("ok    " if ok else "FAIL  ") + what, "" if ok else extra)
def merge(user, rev=None):
    R = lupa.LuaRuntime(); g = R.globals()
    d = {"format": 1, "settings": shipped["settings"], "settings_rev": shipped["settings_rev"] if rev is None else rev}
    g.D = R.table_from(d, recursive=True); g.U = None if user is None else R.table_from(user, recursive=True)
    R.execute("json={load_file=function() return D end} CFG={defaults={FILE='x'}}" + src[a:b])
    return R.eval("CFG.defaults.merge_settings(U)"), R.eval("CFG.defaults.rev"), R.eval("CFG.defaults.carried")
S = shipped["settings"]
new, rev, carried = merge(None)
check("a new player gets them all", all(new[k] == v for k, v in S.items() if not isinstance(v, (dict, list))) and rev == shipped["settings_rev"] and carried is None)
old = {"gimmick_force_all": False, "enemy_clips": False, "enemy_drive_ai": False, "revive_pct": 55, "disk_slow": True, "hp_bars": False, "pool_bar": False, "death_mode_choice": 2,
       "hostline_on": False, "enemy_boxes": True, "who_choice": "mia", "load_by_path": False}
m, rev, carried = merge(old)
check("an old file gets the new values", m["gimmick_force_all"] is True and m["enemy_clips2"] is True and m["enemy_drive_ai"] is True)
check("the launcher's and the display choices stay", all(m[k] == old[k] for k in ("hp_bars", "pool_bar", "death_mode_choice", "hostline_on", "enemy_boxes", "who_choice", "revive_pct", "disk_slow")))
check("30 % revive, and slow disk mode is not shipped", S["revive_pct"] == 30 and "disk_slow" not in S)
check("a loader switched off by a crash stays off", m["load_by_path"] is False)
check("the number is saved, and what was changed is listed", rev == 1 and "gimmick_force_all=true" in list(carried.values()))
m, rev, carried = merge({**old, "defaults_rev": 1})
check("only once: a later choice stays", m["gimmick_force_all"] is False and m["revive_pct"] == 55 and carried is None and rev == 1)
m, rev, carried = merge({**old, "defaults_rev": 1}, 0)
check("an older defaults file does not lower the number", rev == 1 and carried is None)
i = src.index("local function settings_snapshot"); snap = src[i:src.index("\nlocal function load_settings", i)]
unknown = [k for k in S if not re.search(r"\b" + k + r"\b", snap)]
check("every shipped key is one the script still knows", not unknown, unknown)
check("defaults and script are the same build", shipped["build"] == re.search(r'BUILD = "([^"]+)"', src).group(1))
R = lupa.LuaRuntime(); check("the whole script compiles", R.eval("function(s) return load(s) ~= nil end")(src))
raise SystemExit(bad)
