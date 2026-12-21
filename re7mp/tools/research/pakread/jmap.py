# joint map of a character: which joints each layer mask covers.  py -3.15 jmap.py PATH
import sys,struct
from path import find
from pak import E,data
p=sys.argv[1]; r=find(p); print(r)
b=data(E[r[0]]); print(len(b)); open('jmap.bin','wb').write(b)
for i in range(0,min(len(b),512),16): print('%04x'%i,b[i:i+16].hex(' ',4),''.join(chr(c) if 32<=c<127 else '.' for c in b[i:i+16]))
Q=lambda o:struct.unpack_from('<Q',b,o)[0]; I=lambda o:struct.unpack_from('<I',b,o)[0]
def w(o):
    s=''
    while b[o:o+2]!=b'\0\0': s+=b[o:o+2].decode('utf-16le'); o+=2
    return s
for k in range(16):
    o=0x50+k*0x20; a,c,z,i,n=Q(o),Q(o+8),Q(o+16),I(o+24),I(o+28)
    print('MASK',i,'n',n,'first',[hex(I(a+4*j)) for j in range(min(n,3))],'weights',b[c:c+min(n,60)].hex(' '),)
for o in(Q(0x10),Q(0x18),Q(0x20),Q(0x28)):
    print(hex(o)); 
    for i in range(o,min(o+96,len(b)),16): print('%04x'%i,b[i:i+16].hex(' ',4))
from path import mm
N="root Hip Waist Stomach Chest Neck Head".split()+[s+j for s in('L_','R_') for j in('Shoulder','UpperArm','Forearm','Hand','Wrist','Thigh','Knee','Shin','Foot','Toe','Wep','Weapon','Thumb1','Index1','Middle1','Ring1','Pinky1','Little1')]
H={mm(x.encode('utf-16le')):x for x in N}
for k in range(16):
    o=0x50+k*0x20; a,c,n=Q(o),Q(o+8),I(o+28)
    print(I(o+24),[H[I(a+4*j)]+'='+str(b[c+j]) for j in range(n) if I(a+4*j) in H])
