# what each step of a machine does, with the numbers: acts.py MACHINE-FILE-ID-or-NAME-REGEX [state regex]
import sys,re,pickle; sys.path.insert(0,'.')
from fsm import *
def dump(i,rx='.'):
    r,act,cond,nodes,tr,w=parse(i)
    for h,(n,a) in nodes.items():
        if not re.search(rx,seen_as(n)): continue
        print(seen_as(n))
        for x in a:
            if x in act:
                o=act[x]; v=r.inst[o]; f=[(k,(r.inst[y[1]] if isinstance(y,tuple) and y[1]<len(r.inst) else y)) for k,y in v[1] if not k.startswith('_') and y not in (None,'',0,False,[])]
                print('    ',v[0].split('.')[-1],str(f)[:int(sys.argv[3]) if len(sys.argv)>3 else 420])
if __name__=='__main__':
    a=sys.argv[1]
    if a.isdigit(): ids=[int(a)]
    else:
        import path; r=path.find(a); ids=[r[0]] if r else []
    for i in ids: print('#',i); dump(i,sys.argv[2] if len(sys.argv)>2 else '.')
