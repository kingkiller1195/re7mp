import pickle,re
import os; G=os.environ.get("RE7_DIR","C:/Program Files (x86)/Steam/steamapps/common/RESIDENT EVIL 7 biohazard")+"/il2cpp_dump.json"
P={};t=None
with open(G,encoding='utf8',errors='replace') as h:
    for l in h:
        if l.startswith('    "') and l.rstrip().endswith('{'): t=l.split('"')[1]
        elif l.startswith('        "parent"'): P[t]=l.split('"')[3]
pickle.dump(P,open('par.pkl','wb'))
