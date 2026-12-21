# minidump: exception, registers, and re7.exe/DINPUT8 return addresses on the crashing thread's stack
import struct,sys
b=open(sys.argv[1],'rb').read(); n,dirr=struct.unpack_from('<II',b,8); S={}
for i in range(n):
    t,sz,rv=struct.unpack_from('<III',b,dirr+12*i); S[t]=(sz,rv)
mods=[]; rv=S[4][1]; c=struct.unpack_from('<I',b,rv)[0]
for i in range(c):
    o=rv+4+108*i; base,size=struct.unpack_from('<QI',b,o); nr=struct.unpack_from('<I',b,o+20)[0]; l=struct.unpack_from('<I',b,nr)[0]; mods.append((base,size,b[nr+4:nr+4+l].decode('utf-16le').split('\\')[-1]))
def nm(a):
    for ba,s,x in mods:
        if ba<=a<ba+s: return f'{x}+{a-ba:x}'
rv=S[6][1]; tid=struct.unpack_from('<I',b,rv)[0]; code,fl,rec,adr,npar=struct.unpack_from('<IIQQI',b,rv+8); par=struct.unpack_from('<15Q',b,rv+8+32)
print('tid',tid,'code %x'%code,nm(adr),'params',[hex(x) for x in par[:npar]])
csz,crv=struct.unpack_from('<II',b,rv+8+152)
R='rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15 rip'.split()
v=struct.unpack_from('<17Q',b,crv+0x78); print({r:(nm(x) or hex(x)) for r,x in zip(R,v)})
rv=S[3][1]
for i in range(struct.unpack_from('<I',b,rv)[0]):
    t=struct.unpack_from('<IIIIQQII',b,rv+4+48*i)
    if t[0]==tid:
        print('stack',hex(t[5]),t[6])
        st=t[5]; q=struct.unpack_from('<%dQ'%(t[6]//8),b,t[7])
        for k,x in enumerate(q):
            if st+8*k>=v[4]-0x10 and nm(x) and any(m in nm(x).lower() for m in('re7.exe','dinput8')): print(hex(st+8*k-v[4]),nm(x))
