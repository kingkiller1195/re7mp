"""What does a game function call? Uses the function addresses in il2cpp_dump.json and the bytes of re7.exe (read only).
  callq.py index                      build address -> name map (once, callq.idx)
  callq.py calls TYPE METHODREGEX     named calls (E8/E9 rel32) + refs to other known functions (lea), in order
  callq.py who TYPE METHODREGEX       which named functions call it
"""
import sys, re, pickle, os, struct, bisect
G = os.environ.get("RE7_DIR", r"C:\Program Files (x86)\Steam\steamapps\common\RESIDENT EVIL 7 biohazard")
HERE = os.path.dirname(os.path.abspath(__file__)); IDX = os.path.join(HERE, "callq.idx")
def index():
    a2n, n2a, t, m = {}, {}, None, None
    rt = re.compile(rb'^    "(.*)": \{'); rm = re.compile(rb'^            "(.*)": \{'); rf = re.compile(rb'^                "function": "([0-9a-f]+)"')
    with open(G + r"\il2cpp_dump.json", "rb") as f:
        for l in f:
            x = rt.match(l)
            if x: t = x.group(1).decode(); continue
            x = rm.match(l)
            if x: m = re.sub(r"\d+$", "", x.group(1).decode()); continue
            x = rf.match(l)
            if x:
                a = int(x.group(1), 16); a2n.setdefault(a, []); 
                if len(a2n[a]) < 4: a2n[a].append(t + "::" + m)
                n2a.setdefault(t, []).append((m, a))
    pickle.dump((a2n, n2a), open(IDX, "wb")); print(len(a2n), "functions")
class Exe:
    def __init__(s):
        s.d = open(G + r"\re7.exe", "rb").read(); d = s.d
        pe = struct.unpack_from("<I", d, 0x3c)[0]; n = struct.unpack_from("<H", d, pe + 6)[0]; o = struct.unpack_from("<H", d, pe + 20)[0]
        s.base = struct.unpack_from("<Q", d, pe + 48)[0]; s.sec = []
        for i in range(n):
            q = pe + 24 + o + i * 40; nm = d[q:q+8].rstrip(b"\0").decode("latin1"); vs, va, rs, rp = struct.unpack_from("<IIII", d, q + 8); s.sec.append((nm, va, vs, rp, rs))
    def off(s, va):
        r = va - s.base
        for nm, v, vs, rp, rs in s.sec:
            if v <= r < v + rs: return rp + r - v
def find(n2a, t, mre): return [(m, a) for m, a in n2a.get(t, []) if re.search(mre, m)]
def body(x, keys, a, cap=20000):
    i = bisect.bisect_right(keys, a); e = keys[i] if i < len(keys) else a + cap
    o = x.off(a); return x.d[o:o + min(e - a, cap)]
def calls(x, a2n, keys, a):
    b = body(x, keys, a); out = []
    for i in range(len(b) - 5):
        if b[i] in (0xE8, 0xE9): t = a + i + 5 + struct.unpack_from("<i", b, i + 1)[0]; k = "call"
        elif b[i+1] == 0x8D and b[i] in (0x48, 0x4C) and (b[i+2] & 0xC7) == 5 and i + 7 <= len(b): t = a + i + 7 + struct.unpack_from("<i", b, i + 3)[0]; k = "ref"
        else: continue
        if t in a2n: out.append((i, k, t))
    return len(b), out
if __name__ == "__main__":
    if sys.argv[1] == "index": index(); sys.exit()
    a2n, n2a = pickle.load(open(IDX, "rb")); keys = sorted(a2n); x = Exe()
    if sys.argv[1] == "secs": print(hex(x.base), x.sec); sys.exit()
    for m, a in find(n2a, sys.argv[2], sys.argv[3]):
        if sys.argv[1] == "calls":
            n, c = calls(x, a2n, keys, a); print(f"== {m} {a:x} ({n} bytes)")
            for i, k, t in c: print(f"   +{i:04x} {k} {t:x} {a2n[t][:2]}")
        else:
            print(f"== callers of {m} {a:x}")
            for nm, v, vs, rp, rs in x.sec:
                d = x.d; lo = x.base + v
                if not (lo <= a < lo + rs): continue
                pat = re.compile(rb"[\xE8\xE9]", re.S)
                for mm in pat.finditer(d, rp, rp + rs - 5):
                    i = mm.start(); va = lo + i - rp
                    if va + 5 + struct.unpack_from("<i", d, i + 1)[0] == a:
                        j = bisect.bisect_right(keys, va) - 1; print(f"   {va:x} in {a2n[keys[j]][:2]} +{va-keys[j]:x}")
