# object names and script files of a scene in file order: names.py ID REGEX [before after]
from rsz import *
import sys
b=D[int(sys.argv[1])]; pat=re.compile(sys.argv[2],re.I); A,B=(int(x) for x in (sys.argv[3:5] or (2,6)))
g=sys.argv[5] if len(sys.argv)>5 else None
s=[(m.start(),m.group().decode('utf-16le')) for m in re.finditer(rb'(?:[\x20-\x7e]\x00){5,}',bytes(b))]
s=[x for x in s if x[1] not in('none','None') and not x[1].endswith(('.mdf2','.mesh','.tex'))]
last=-1
for k,(o,t) in enumerate(s):
    if pat.search(t):
        for j in range(max(last+1,k-A),min(len(s),k+B+1)): print(hex(s[j][0]),('* ' if j==k else '  ')+s[j][1][:150]); last=j
        print('--')
