# bytes of a game function: hexq.py TYPE METHODREGEX
import sys, pickle
from callq import *
a2n, n2a = pickle.load(open(IDX,"rb")); x=Exe(); keys=sorted(a2n)
for m,a in find(n2a, sys.argv[1], sys.argv[2]):
    b=body(x,keys,a); print(m,hex(a),len(b)); 
    for o in range(0,min(len(b),1600),32): print('%04x'%o, b[o:o+32].hex(' '))
