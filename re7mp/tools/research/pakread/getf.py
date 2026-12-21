# names in a file by its path: getf.py PATH [REGEX]
import sys,re
from path import find
import pak
r=find(sys.argv[1]); print(r)
b=pak.data(pak.E[r[0]])
rx=re.compile(sys.argv[2] if len(sys.argv)>2 else '.')
s=[x.decode('utf-16le') for x in re.findall(rb'(?:[\x20-\x7e]\x00){3,}',b)]
print(len(b),b[:8],[x for x in dict.fromkeys(s) if rx.search(x)][:160])
