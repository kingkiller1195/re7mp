# which functions of types matching REGEX touch [reg+OFFSET]: offq.py REGEX 0xOFFSET  (dump field offset + 0x50 for components)
import sys,pickle,re,struct
from callq import *
a2n,n2a=pickle.load(open(IDX,'rb')); x=Exe(); keys=sorted(a2n); rx=re.compile(sys.argv[1]); off=struct.pack('<I',int(sys.argv[2],0)); seen=set()
for t in n2a:
    if t.startswith('System') or not rx.search(t): continue
    for m,a in n2a[t]:
        if (m,a) in seen or x.off(a) is None: continue
        seen.add((m,a)); b=body(x,keys,a,8000); i=b.find(off)
        while i>2:
            print(t,m,hex(a),hex(i),b[max(0,i-4):i+6].hex(' ')); i=b.find(off,i+1)
