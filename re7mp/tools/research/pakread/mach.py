# one machine short: states, transitions and what they do.  mach.py FSMID...
from rsz import *
import sys,subprocess,os
for i in sys.argv[1:]:
    o=subprocess.run([sys.executable,'fsm.py',i],capture_output=True,text=True,encoding='utf8').stdout.split('\n')
    out=[];cur=None
    for l in o:
        if l.startswith(' ['): cur=[l.strip(),[],[]]; out.append(cur)
        elif cur is None: print(l[:60])
        elif '->' in l[:12]: cur[2].append(l.split('->')[1].split(' if ')[0].strip())
        elif l.strip():
            t=l.strip(); n=t.split('{')[0].replace('fsm.',''); k=re.findall(r'(StateName|StateCheck|ItemID|Activate|TargetObj|FsmObj|InteractObj|Val|TriggerId|Name)=([^,}\]]+)',t)
            cur[1].append(n+('('+','.join(v[:30] for q,v in k if v)+')' if k else ''))
    for a,b,c in out: print(a,'; '.join(b)[:230],('=> '+', '.join(c)) if c else '')
