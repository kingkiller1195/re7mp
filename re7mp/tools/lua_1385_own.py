# 13.85: save points and doors that shut behind one player are left to each game. py -3.12 tools/lua_1385_own.py (needs lupa). The code is cut out of the real script.
import os, lupa.lua55 as lupa
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, "..", "lua", "re7mp.lua"), "rb").read().decode("utf-8").replace("\r\n", "\n")
i = src.index("GS.OWN = {"); code = src[i:src.index("\nfunction GS.left_out", i)]
L = lupa.LuaRuntime(unpack_returned_tuples=True); L.execute("GS = {}" + code)
bad = 0
for name, want in [("50_AutoSave_Loft_CardKey", True), ("50_AutoSave_Snakekeygo", True), ("25_EntranceDoorClose", True), ("300_VideoRoomLock", True), ("200_ValveDoorClosed", True),
                   ("500_VideoRoomUnLock", False), ("900_WashRoomDoorUnLock", False), ("1280_CakeBomb_DoorOpen", False), ("100_BackEntranceDoor_Mes", False)]:
    good = L.eval("GS.own")(name) == want; bad += not good; print("ok   " if good else "FAIL ", name, "own" if want else "shared")
print("all fine" if not bad else f"{bad} FAILED"); raise SystemExit(bad > 0)
