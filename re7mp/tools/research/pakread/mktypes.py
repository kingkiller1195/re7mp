import re,pickle
import os; G=os.environ.get("RE7_DIR","C:/Program Files (x86)/Steam/steamapps/common/RESIDENT EVIL 7 biohazard")+"/il2cpp_dump.json"
T={};t=None;fs=None;f=None;inr=False
with open(G,encoding='utf8',errors='replace') as h:
    for l in h:
        ind=len(l)-len(l.lstrip(' '))
        if ind==4 and l.rstrip().endswith('{'):
            t=l.strip().split('"')[1]; fs=[]; inr=False
        elif ind==8:
            if l.startswith('        "RSZ": ['): inr=True
            elif inr and l[8]==']': inr=False
            elif l.startswith('        "fqn"'): T[int(l.split('"')[3],16)]=(t,fs)
        elif inr:
            if ind==12 and l[12]=='{': f={}; fs.append(f)
            elif ind==16:
                k,v=l.strip().rstrip(',').split(': ',1); f[k.strip('"')]=v.strip('"')
pickle.dump({k:(n,[(x.get('potential_name') or x.get('name','?'),x['code'],int(x['size'],16),x['align'] and int(x['align']),x['array']=='true',x.get('type')) for x in v]) for k,(n,v) in T.items()},open('types.pkl','wb')); print(len(T))
