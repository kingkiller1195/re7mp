# every state machine file of a scene, with the object name before it: lv.py SCENEID
from rsz import *
import sys
from path import find
b=bytes(D[int(sys.argv[1])])
s=[(m.start(),m.group().decode('utf-16le')) for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}',b)]
tail=[x for x in s if x[0]>U(b,4)*32+64]
seen={}
last=None
for o,t in s:
    if t.endswith('.fsm'):
        if t not in seen: seen[t]=find(t)
        if seen[t]: print(seen[t][0],t.split('/')[-1],'<-',last)
    elif re.match(r'^[\w\[\] ]{5,}$',t) and not re.match(r'^(none|ActionEnd|ActionAllEnd|EventEnd|Default)$',t): last=t
