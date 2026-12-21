# which scenes/prefabs hold a component type + nearby names: comp.py TYPE
from rsz import *
import sys
h=[k for k,(n,f) in T.items() if n==sys.argv[1]][0]; hb=struct.pack('<I',h)
for i,b in D.items():
    if b[:4] in (b'SCN\0',b'PFB\0') and hb in b:
        s=[x.decode('utf-16le') for x in re.findall(rb'(?:[\x20-\x7e]\x00){4,}',b)]
        print(i,len(b),b.count(hb),[x for x in dict.fromkeys(s) if re.search(sys.argv[2] if len(sys.argv)>2 else '.',x,re.I)][:14])
