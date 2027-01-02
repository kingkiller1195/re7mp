# does re7.exe use one piece of code for several methods? shared.py TYPE.METHOD ...   (hooking such a one hooks them all)
import sys,re,pickle,os,dumpq
idx=dumpq.load(); P=os.path.join(os.path.dirname(os.path.abspath(__file__)),'shared.idx')
if not os.path.exists(P):
    import collections; by=collections.defaultdict(list)
    for t in idx:
        try: d=dumpq.get(idx,t)
        except Exception: continue
        for k,v in (d.get('methods') or {}).items():
            a=v.get('function')
            if a: by[a].append(t+'.'+re.sub(r'\d+$','',k))
    pickle.dump(dict(by),open(P,'wb'))
by=pickle.load(open(P,'rb')); at={m:a for a,l in by.items() for m in l}
for m in sys.argv[1:]:
    a=at.get(m); l=by.get(a,[])
    print(('SHARED ' if len(set(l))>1 else 'alone  ')+m,a,len(l),[x for x in l if x!=m][:5])
