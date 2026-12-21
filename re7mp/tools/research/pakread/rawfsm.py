import sys; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from fsm import *
i=int(sys.argv[1]); r,act,cond,nodes,tr,w=parse(i)
print({hex(k):v[0] for k,v in nodes.items()}); print(cond); print([hex(x) for x in w])
for k,v in act.items(): print(hex(k),str(r.show(v))[:600])
for o in r.obj: print(str(r.show(o))[:700])
