"""Data a function touches: rip-relative loads (mov/lea/cmp) with a peek at what is there. strq.py ADDR LEN"""
import sys, struct, re
from callq import Exe
x = Exe(); a, n = int(sys.argv[1], 16), int(sys.argv[2], 0); o = x.off(a); b = x.d[o:o+n]
def peek(va, depth=2):
    f = x.off(va)
    if f is None: return "?"
    raw = x.d[f:f+160]
    s = raw[:160].decode("utf-16le", "ignore").split("\0")[0]
    if len(s) >= 3 and all(32 <= ord(c) < 127 for c in s): return "U:" + s
    s = raw.split(b"\0")[0]
    if len(s) >= 4 and all(32 <= c < 127 for c in s): return "A:" + s.decode()
    q = struct.unpack_from("<Q", raw)[0]
    if depth and x.base < q < x.base + 0xA000000: return f"->{q:x} " + peek(q, depth - 1)
    return raw[:24].hex()
for i in range(len(b) - 7):
    rex = b[i]
    if rex & 0xF0 == 0x40 and b[i+1] in (0x8B, 0x8D, 0x3B, 0x39) and (b[i+2] & 0xC7) == 5:
        t = a + i + 7 + struct.unpack_from("<i", b, i + 3)[0]; print(f"+{i:04x} {'lea' if b[i+1]==0x8D else 'mov'} {t:x} {peek(t)}")
    elif b[i] in (0xBA, 0xB9) or (b[i] == 0x41 and b[i+1] in (0xB8, 0xB9)):
        j = i + (2 if b[i] == 0x41 else 1); v = struct.unpack_from("<I", b, j)[0]
        if v > 0xFFFF or v < 16: print(f"+{i:04x} imm {v:08x}")
