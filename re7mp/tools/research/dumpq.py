"""Query REFramework's il2cpp_dump.json without loading all of it.
  dumpq.py index                 build type -> byte range index (once)
  dumpq.py types REGEX           list type names matching
  dumpq.py show TYPE [MREGEX]    fields + method signatures (+parent chain names)
  dumpq.py methods MREGEX [TREGEX]  find methods by name across types
"""
import sys, re, json, os, pickle
DUMP = os.path.join(os.environ.get("RE7_DIR", r"C:\Program Files (x86)\Steam\steamapps\common\RESIDENT EVIL 7 biohazard"), "il2cpp_dump.json")
IDX = os.path.join(os.path.dirname(os.path.abspath(__file__)), "dump.idx")
TOP = re.compile(rb'^    "(.*)": \{\s*$')

def build():
    idx, starts = {}, []
    with open(DUMP, "rb") as f:
        pos = 0
        for line in f:
            m = TOP.match(line)
            if m: starts.append((m.group(1).decode("utf-8", "replace"), pos))
            pos += len(line)
        end = pos
    for i, (n, s) in enumerate(starts):
        idx[n] = (s, starts[i + 1][1] if i + 1 < len(starts) else end)
    pickle.dump(idx, open(IDX, "wb")); print(len(idx), "types")

def load(): return pickle.load(open(IDX, "rb"))

def get(idx, name):
    s, e = idx[name]
    with open(DUMP, "rb") as f:
        f.seek(s); raw = f.read(e - s).decode("utf-8", "replace").rstrip().rstrip(",")
    try: return json.loads("{" + raw + "}")[name]
    except json.JSONDecodeError: return json.loads("{" + raw)[name]  # last type: outer brace included

def sig(mname, m):
    ps = ", ".join(f'{p.get("type","?")} {p.get("name","")}' for p in m.get("params", []))
    r = m.get("returns", {}).get("type", "void")
    return f"{r} {re.sub(r'\d+$','',mname)}({ps})"

def show(idx, name, mre=None):
    t = get(idx, name)
    chain, p = [], t.get("parent")
    while p and p in idx and len(chain) < 12:
        chain.append(p); p = get(idx, p).get("parent")
    print("TYPE", name, "\n parents:", " > ".join(chain))
    rx = re.compile(mre, re.I) if mre else None
    for fn, f in (t.get("fields") or {}).items():
        if not rx or rx.search(fn): print("  F", f.get("type"), fn, f.get("offset_from_fieldptr", ""))
    for mn, m in (t.get("methods") or {}).items():
        if not rx or rx.search(mn): print("  M", sig(mn, m))

def methods(idx, mre, tre=None):
    rx, trx = re.compile(mre), re.compile(tre) if tre else None
    for n in idx:
        if trx and not trx.search(n): continue
        try: t = get(idx, n)
        except Exception: continue
        for mn, m in (t.get("methods") or {}).items():
            if rx.search(mn): print(n, "::", sig(mn, m))

if __name__ == "__main__":
    c = sys.argv[1]
    if c == "index": build()
    elif c == "types":
        rx = re.compile(sys.argv[2], re.I)
        for n in load():
            if rx.search(n): print(n)
    elif c == "show": show(load(), sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
    elif c == "methods": methods(load(), sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
