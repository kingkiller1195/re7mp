#!/usr/bin/env python3
"""(13.141) THE BADGES' PICTURES: old struck medallions with the black mold growing over them (the owner chose this look: "the molded look the best"). All of it is drawn here (shapes, noise, light): no picture
of the game is used.

    python3 tools/make_badges.py            writes data/badges/re7.png (goes into the launcher, src/app.rc 301) and data/badges/re8.png (13.142: Resident Evil 8, src/app.rc 302). About a minute.

(13.149) The badges after those of RE8 are made by tools/mold/make_badges_more.py: the same recipe in a browser, nothing to install.
Needs numpy, scipy, Pillow and the font DejaVu Serif Bold. A sheet has 4 badges in a row, each CELL x CELL pixels with see-through corners, in the order of badges() in src/rank_card.hpp: a new badge goes to
the end of both lists. draw_medal (src/gui_card.inl) shrinks them, and makes the grey one (not earned) and the green tick (witnessed) itself.
"""
import math, pathlib

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter as G, distance_transform_edt as edt, zoom
N=720; F="/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf"
yy,xx=np.mgrid[0:N,0:N]; X=(xx-N/2)/(N/2); Y=(yy-N/2)/(N/2); R=np.hypot(X,Y); A=np.arctan2(Y,X)
def noise(seed,base=4,oct=6,gain=.55):
    r=np.random.default_rng(seed); o=np.zeros((N,N)); a=1
    for i in range(oct):
        k=min(N,base*2**i); g=r.standard_normal((k+3,k+3)); z=zoom(g,(N/k)*1.0,order=3)[:N,:N]; z=np.pad(z,((0,N-z.shape[0]),(0,N-z.shape[1])),mode='edge') if z.shape[0]<N else z; o+=a*z; a*=gain
    return (o-o.mean())/o.std()
def mask(draw):  # draw(d, S) in units of 100
    im=Image.new("L",(N*2,N*2),0); d=ImageDraw.Draw(im); k=N*2/100
    draw(d,lambda *p:[(x*k,y*k) for x,y in p],k); return np.asarray(im.resize((N,N),Image.LANCZOS))/255.
def bez(p,n=40):
    p=[np.array(q,float) for q in p]; out=[]
    for i in range(0,len(p)-1,3):
        a,b,c,e=p[i:i+4]
        for t in np.linspace(0,1,n): out.append(tuple(a*(1-t)**3+3*b*t*(1-t)**2+3*c*t*t*(1-t)+e*t**3))
    return out
# each sign: list of (height, mask) layers, later ones cut or add
def house():
    def body(d,P,k):
        d.polygon(P((50,21),(70,41),(66,41),(66,73),(34,73),(34,41),(30,41)),fill=255); d.polygon(P((18,53),(34,46),(66,46),(82,53),(82,56),(18,56)),fill=255)
        for x in (20,30.5,67,77.5): d.rectangle([*P((x,56))[0],*P((x+2.6,73))[0]],fill=255)
        d.rectangle([*P((16,73))[0],*P((84,77.5))[0]],fill=255); d.rectangle([*P((60,22))[0],*P((65,37))[0]],fill=255); d.rectangle([*P((58.8,21))[0],*P((66.2,24))[0]],fill=255)
    def cut(d,P,k):
        d.rectangle([*P((46,58))[0],*P((54,73))[0]],fill=255)
        for x,y,w,h in ((38,59,5,8),(57,59,5,8),(46.5,33,7,8)):
            d.rectangle([*P((x,y))[0],*P((x+w,y+h))[0]],fill=255)
        for y in (48,50.3,52.6): d.line(P((24,y+2),(76,y+2)),fill=120,width=int(.5*k))
    def bars(d,P,k):
        for x,y,w,h in ((38,59,5,8),(57,59,5,8),(46.5,33,7,8)):
            d.line(P((x+w/2,y),(x+w/2,y+h)),fill=255,width=int(.9*k)); d.line(P((x,y+h/2),(x+w,y+h/2)),fill=255,width=int(.9*k))
    return [(1,mask(body)),(-1.05,mask(cut)),(.8,mask(bars))]
def moon():
    a=np.clip((.50-np.hypot(X+.03,Y))*N/4,0,1); b=np.clip((.41-np.hypot(X-.18,Y+.08))*N/4,0,1); m=a*(1-b); L=[(1,m)]
    for cx,cy,r in ((-.38,.06,.055),(-.27,.27,.075),(-.30,-.17,.045),(-.06,.40,.05),(-.18,-.33,.035),(-.36,.2,.03)):
        q=np.hypot(X-cx,Y-cy); L.append((-.55,np.clip((r-q)*N/8,0,1)*m)); L.append((.25,np.exp(-((q-r*1.15)/.012)**2)*m))
    def cl(d,P,k):
        for x0,y,w,t in ((38,62,44,2.6),(46,67.5,34,2.0),(55,57,27,1.8)):
            d.polygon(P(*[(x0+w*u,y-t*math.sin(math.pi*u)*(1+.35*math.sin(9*u))) for u in np.linspace(0,1,40)],*[(x0+w*u,y+t*.8*math.sin(math.pi*u)) for u in np.linspace(1,0,40)]),fill=255)
    L.append((.75,mask(cl))); return L
def axe():
    def h(d,P,k): d.polygon(P(*bez([(57,25),(56,40),(49,52),(43,66)]),*bez([(43,66),(41,72),(37,78),(33,82)]),*bez([(33,82),(36,85),(39,86),(41,85)]),*bez([(41,85),(44,78),(46,74),(48,68)]),*bez([(48,68),(54,55),(61,42),(62.5,26)])),fill=255)
    def head(d,P,k): d.polygon(P(*bez([(47,22),(55,24),(63,23),(70,17)]),*bez([(70,17),(80,24),(85,38),(83,53)]),*bez([(83,53),(77,44),(69,39),(60,39)]),*bez([(60,39),(55,38.5),(50,38),(45,37)]),(43,30)),fill=255)
    def bev(d,P,k): d.polygon(P(*bez([(70,17),(80,24),(85,38),(83,53)]),*bez([(83,53),(79,41),(76,29),(70,17)])),fill=255)
    def grain(d,P,k):
        for o in (-1.4,.2,1.6): d.line(P(*bez([(59+o,42),(56+o,52),(48+o,62),(44+o,74)])),fill=170,width=int(.45*k))
    return [(.75,mask(h)),(-.18,mask(grain)),(1.05,mask(head)),(-.55,mask(bev))]
def fly():
    def wing(s):
        def f(d,P,k): d.polygon(P(*[(50+s*(x-50),y) for x,y in bez([(52,44),(60,30),(80,20),(90,31)])+bez([(90,31),(95,45),(72,62),(54,56)])]),fill=255)
        return mask(f)
    def veins(d,P,k):
        for s in (1,-1):
            for q in ([(54,46),(64,38),(76,31),(87,31)],[(54,48),(66,43),(78,40),(89,40)],[(54,50),(64,49),(74,49),(83,49)],[(70,40),(72,43),(73,46),(74,49)],[(78,34),(80,37),(80,40),(79,44)]): d.line(P(*[(50+s*(x-50),y) for x,y in bez(q)]),fill=255,width=int(.8*k))
    def legs(d,P,k):
        for s in (1,-1):
            for q in ([(53,42),(60,34),(63,26),(70,20)],[(54,55),(64,64),(72,66),(79,73)],[(53,60),(59,70),(62,76),(64,86)]): d.line(P(*[(50+s*(x-50),y) for x,y in bez(q)]),fill=255,width=int(1.7*k),joint="curve")
    el=lambda cx,cy,a,b:np.sqrt(np.clip(1-((X-cx)/a)**2-((Y-cy)/b)**2,0,1))
    ab=el(0,.36,.145,.34); th=el(0,-.06,.16,.17); hd=el(0,-.29,.12,.1); ey=el(-.095,-.31,.075,.085)+el(.095,-.31,.075,.085)
    seg=ab*(np.sin((Y-.1)*58)>.72)
    w=np.clip(wing(1)+wing(-1),0,1)
    return [(.55,mask(legs)),(.42,w),(.3,mask(veins)*w),('d',1.3*ab),(-.35,G(seg,2)),('d',1.4*th),('d',1.0*hd),('d',.7*ey)]
def h10():
    def t(d,P,k):
        d.text((50*k,46*k),"10",font=ImageFont.truetype(F,int(41*k)),anchor="mm",fill=255); d.text((50*k,72*k),"H O U R S",font=ImageFont.truetype(F,int(7.6*k)),anchor="mm",fill=255)
        d.line(P((30,64.5),(70,64.5)),fill=255,width=int(1.1*k))
    return [(1,mask(t))]
def rew():  # the two reels of a tape, and the arrows
    L=[]
    def a(d,P,k):
        d.polygon(P((49,31),(49,69),(20,50)),fill=255); d.polygon(P((80,31),(80,69),(51,50)),fill=255)
    def g(d,P,k):
        for x in (0,31): d.line(P((44+x,40),(44+x,60),(28.5+x,50),(44+x,40)),fill=255,width=int(1.3*k),joint="curve")
    return [(1,mask(a)),(-.4,mask(g))]
def dome(m,w):  # flat top with soft shoulders
    d=edt(m>.5); return np.minimum(d/w,1)**.7
ALB={1:np.array([.50,.29,.17]),2:np.array([.50,.51,.53]),3:np.array([.66,.47,.19])}
DIRT={1:np.array([.05,.045,.035]),2:np.array([.035,.037,.04]),3:np.array([.06,.04,.02])}
def scratches(seed,n=46):
    r=np.random.default_rng(seed); im=Image.new("L",(N*2,N*2),0); d=ImageDraw.Draw(im)
    for _ in range(n):
        x,y=r.uniform(0,2*N,2); a=r.normal(.6,.7); l=abs(r.normal(0,190))+30; c=r.normal(0,.15); pts=[(x+l*t*math.cos(a+c*t),y+l*t*math.sin(a+c*t)) for t in np.linspace(0,1,12)]
        d.line(pts,fill=int(r.uniform(70,255)),width=int(r.choice([1,1,2,3])))
    return np.asarray(im.resize((N,N),Image.LANCZOS))/255.
def ramp(x,a,b): return np.clip((x-a)/(b-a),0,1)
def shade(h,sil,metal,seed,wear=1.0,rust=0.0,on=True,sg=None,cutin=False):
    n1,n2,n3=noise(seed,3,7),noise(seed+1,24,5,.7),noise(seed+2,6,6)
    H=h*34+n1*1.1+n2*.22-scratches(seed+3)*1.1
    H-=ramp(n3,1.35,2.2)*3.2                                   # pits
    gy,gx=np.gradient(H); nz=1/np.sqrt(gx*gx+gy*gy+1); nx,ny=-gx*nz,-gy*nz
    cav=G(h,16)-h; ao=np.clip(1-ramp(cav,.02,.5)*.8,0,1); cave=ramp(cav+.05*n1,.0,.27)
    rx,ry,rz=2*nz*nx,2*nz*ny,2*nz*nz-1                          # mirrored view: a dim room, one window top left, a weak warm lamp right
    env=.10+.20*ramp(-ry,-.6,1)+1.5*np.exp(-(((rx+.45)/.30)**2+((ry+.52)/.26)**2))+.42*np.exp(-(((rx-.62)/.25)**2+((ry-.25)/.4)**2))
    env=env+.16*np.exp(-((ry+.12)/.10)**2)
    dif=np.clip(-.50*nx-.58*ny+.64*nz,0,1)
    edge=ramp(-(G(h,5)-h)*-1*-1+0,.03,.16)                      # rubbed bright on what stands out
    rub=np.clip(ramp(h-G(h,7),.015,.12)*wear+.25*ramp(n3,.2,1.6)*wear,0,1)
    up=ramp(sg,.12,.55) if sg is not None else np.zeros((N,N)); field=(1-ramp(R,.80,.845)) if not cutin else np.ones((N,N))*.55
    rub=np.clip(rub+(.62*up if not cutin else 0),0,1)
    alb=ALB[metal]; tar=np.clip(.86+.14*n1+.10*n3-.78*rub,0,1)   # tarnish
    base=alb[None,None]*(1-tar[...,None]*.80)+np.array([.075,.062,.05])*tar[...,None]*.5
    col=base*(dif[...,None]*.62+.10)+base*env[...,None]*(1.55*(1-tar[...,None]*.62))
    if metal==1: g=ramp(n3*.5+cave*1.5,.75,1.9)[...,None]*.55; col=col*(1-g)+np.array([.17,.25,.20])*(dif[...,None]*.8+.1)*g     # green in the hollows
    col=col*(1-cave[...,None]*.80)+DIRT[metal]*cave[...,None]*.80
    if rust>0:
        r=ramp(noise(seed+9,4,7)+.8*cave+.7*ramp(R,.5,1),1.55-rust,2.3-rust)[...,None]; rc=np.array([.15,.058,.026])*(.55+.35*n2[...,None]*.5+.4)*(dif[...,None]*.9+.12); col=col*(1-r)+np.clip(rc,0,1)*r
    if not cutin: col*=1-.50*(field*(1-up))[...,None]
    else: col*=1-.80*up[...,None]
    col*=ao[...,None]
    col*=(1-.30*ramp(X*.6+Y*.8,-.2,1.1))[...,None]
    if not on: g=col.mean(2,keepdims=True); col=(g*.55+.018)*np.array([.95,1,1.06])
    col=np.clip(col*1.75,0,None); col=col/(1+col*.35); return np.clip(col,0,1)**(1/2.2),sil
def out(col,sil): return Image.fromarray((np.dstack([col,sil])*255).astype('u1'),"RGBA")
def aa(m): return np.clip(m*N/3,0,1)
def ring(r0,w,s=.015): return ramp(R,r0-w,r0-w+s)*(1-ramp(R,r0-s,r0))
def medallion(name,metal,seed,on=True,scale=.86):   # 1: a cast medallion
    wob=.012*np.sin(3*A+seed)+.006*np.sin(7*A+seed*2)+.003*noise(seed+5,5,4); rim=.965+wob; sil=aa(rim-R)
    h=ramp(rim-R,0,.05)**.6*.75; h=h*(1-ramp(.84-R,0,.03)*.72)
    h+=.16*ring(.80,.022)
    if metal==3: h+=.32*sum(np.clip(1-np.hypot(X-.895*math.cos(t),Y-.895*math.sin(t))/.026,0,1)**.5 for t in np.arange(40)*math.pi/20)
    if metal==2: h+=.12*(np.sin(A*60)>.0)*ring(.945,.09,.02)
    sg=sign(name,scale); return out(*shade(h+sg*.72,sil,metal,seed,1.0,.0,on,sg))
def molded(name,metal,seed,on=True,scale=.86):      # 3: the medallion, with the black mold growing over it
    im=np.asarray(medallion(name,metal,seed,on,scale)).astype(float)/255; col,sil=im[...,:3],im[...,3]
    f=noise(seed+20,5,7,.62); t=sum(np.exp(-((((A-a0+math.pi)%(2*math.pi)-math.pi)-.28*np.sin(R*9+a0*3)-.05*f)*R/(.055*(1.25-R*.2)*(.35+R)))**2)*ramp(R,.42+.12*math.sin(a0*5),.95) for a0 in np.array([.5,1.15,2.0,2.9,3.6,4.9])+seed*.37)
    g=np.clip(ramp(R+.10*f,.80,1.02)*ramp(np.sin(A-.9-seed)+.5*f,-.1,.7)+ramp(t+.12*f,.34,.7),0,1)
    H=G(g,3)*22+noise(seed+21,40,4,.75)*1.6*g+np.abs(noise(seed+22,14,4))*3.5*g; gy,gx=np.gradient(H); nz=1/np.sqrt(gx*gx+gy*gy+1); nx,ny=-gx*nz,-gy*nz
    sp=np.exp(-(((2*nz*nx+.45)/.24)**2+((2*nz*ny+.52)/.22)**2)); d=np.clip(-.5*nx-.58*ny+.64*nz,0,1); mc=np.array([.040,.036,.034])*(d[...,None]*1.5+.25)+sp[...,None]*np.array([.34,.35,.36]); mc=np.clip(mc*.8,0,1)**(1/2.2)
    if not on: mc=mc*.7
    sh=np.clip(G(g,9)*1.1,0,1)[...,None]; col=col*(1-.6*sh*(1-g[...,None])); a=np.clip(g*1.3,0,1)[...,None]; col=col*(1-a)+mc*a
    s2=np.maximum(sil,np.clip(g*1.5,0,1)*aa(1.0-R)); return out(np.clip(col,0,1),s2)
sym=lambda pts:list(pts)+[(100-x,y) for x,y in reversed(pts)]
def num(big,small,size=41):
    def s():
        def t(d,P,k):
            d.text((50*k,46*k),big,font=ImageFont.truetype(F,int(size*k)),anchor="mm",fill=255); d.text((50*k,72*k)," ".join(small),font=ImageFont.truetype(F,int(7.6*k)),anchor="mm",fill=255); d.line(P((30,64.5),(70,64.5)),fill=255,width=int(1.1*k))
        return [(1,mask(t))]
    return s
def two():  # two people side by side, from behind: hair, collar, shoulders, a jacket
    def man(dx,s,y0,long=False):
        q=lambda P,pts:P(*[(50+dx+(x-50)*s,y0+(y-50)*s) for x,y in pts])
        def body(d,P,k): d.polygon(q(P,sym(bez([(50,43),(46,43),(45,46),(41,48.5)])+bez([(41,48.5),(33,51),(27.5,53),(26,62)])+bez([(26,62),(25,70),(24.5,78),(24,87)])+[(50,87)])),fill=255)
        def head(d,P,k):
            d.polygon(q(P,sym(bez([(50,18),(43,18),(40.5,24),(41,31)])+bez([(41,31),(41.3,36),(44,39),(45.5,41)])+[(45.5,47),(50,48)])),fill=255)
            for s2 in (1,-1): a,b=q(P,[(50+s2*9.3-1.4,28.5)])[0],q(P,[(50+s2*9.3+1.4,34)])[0]; d.ellipse([*a,*b],fill=255)
            if long: d.polygon(q(P,sym(bez([(50,16.5),(40,16.5),(38,26),(39,36)])+bez([(39,36),(38.5,44),(40,51),(43,55)])+[(50,57)])),fill=255)
        def cut(d,P,k):
            if long:
                for u in (-7,-3.5,0,3.5,7): d.line(q(P,bez([(50+u*.5,20),(50+u,30),(50+u*1.05,42),(50+u*.75,54)])),fill=200,width=int(.9*k))
            else: d.line(q(P,bez([(42,37),(46,40.5),(54,40.5),(58,37)])),fill=230,width=int(1.0*k)); d.line(q(P,bez([(44,47),(47,50),(53,50),(56,47)])),fill=230,width=int(1.2*k))
            for u in (1,-1): d.line(q(P,[(50+u*x,y) for x,y in bez([(16.5,61),(14.5,68),(15,78),(15.5,87)])]),fill=255,width=int(1.2*k))
            d.line(q(P,bez([(37,58),(44,61),(56,61),(63,58)])),fill=190,width=int(.9*k)); d.line(q(P,[(50,61),(50,87)]),fill=150,width=int(.8*k))
        return mask(body),mask(head),mask(cut)
    ab,ah,ac=man(13.5,.80,54,True); bb,bh,bc=man(-10,.98,50); low=np.clip((.70-np.hypot(X*.92,Y+.02))*N/6,0,1); f=np.maximum(bb,bh)*low; gap=1-np.clip(G(f,5)*2.4,0,1)
    return [(.55,ab*low*gap),(.72,ah*low*gap),('+',-.4,ac*low*gap*np.maximum(ab,ah)),(.85,bb*low),(1.1,bh*low),('+',-.5,bc*f)]
def bars():  # a cell window with bent bars
    def fr(d,P,k): d.rounded_rectangle([*P((22,18))[0],*P((78,82))[0]],int(3*k),fill=255)
    def hole(d,P,k): d.rectangle([*P((29,25))[0],*P((71,75))[0]],fill=255)
    def b(d,P,k):
        for q in ([(35.5,24),(35.5,42),(35.5,58),(35.5,76)],[(45,24),(45,40),(39.5,48),(44,76)],[(55,24),(55,38),(61.5,50),(56,76)],[(64.5,24),(64.5,42),(64.5,58),(64.5,76)]): d.line(P(*bez(q)),fill=255,width=int(3.4*k),joint="curve")
        d.rectangle([*P((28,33))[0],*P((72,36))[0]],fill=255); d.rectangle([*P((28,64))[0],*P((72,67))[0]],fill=255)
    f,h=mask(fr),mask(hole)
    def riv(d,P,k):
        for x in (25.5,74.5):
            for y in (21.5,50,78.5): d.ellipse([*P((x-1.5,y-1.5))[0],*P((x+1.5,y+1.5))[0]],fill=255)
    return [(.9,f*(1-h)),(.8,mask(b)),('+',.6,mask(riv))]
def lamp():  # a storm lantern
    def a(d,P,k):
        d.arc([*P((35,12))[0],*P((65,44))[0]],180,360,fill=255,width=int(1.8*k))
        d.polygon(P(*sym([(50,24),(45,24),(44,29),(38,33),(36,37),(50,37)])),fill=255); d.polygon(P(*sym([(50,67),(37,67),(34,72),(32,80),(33,83),(50,83)])),fill=255)
        for s in (1,-1): d.line(P((50+s*17,28),(50+s*18.5,72)),fill=255,width=int(2.2*k))
    def gl(d,P,k): d.polygon(P(*sym(bez([(50,38),(41,38),(41,38),(40,40)])+bez([(40,40),(34,48),(35,58),(40,66)])+[(50,66)])),fill=255)
    def fl(d,P,k): d.polygon(P(*bez([(50,43),(53,50),(56,54),(54,60)]),*bez([(54,60),(52,65),(47,65),(46,60)]),*bez([(46,60),(44,55),(49,52),(50,43)])),fill=255)
    def w(d,P,k):
        for y in (44,53,62): d.line(P((36.5,y),(63.5,y)),fill=255,width=int(1.0*k))
        d.line(P((37,75),(63,75)),fill=255,width=int(.8*k))
    return [(.95,mask(a)),(.45,mask(gl)*.95),('+',.95,mask(fl)),('+',.35,mask(w))]
def fat():  # the fat one: a mound of growths, no neck, a split of teeth where the face was
    def b(d,P,k): d.polygon(P(*bez([(50,20),(43,19),(39,25),(38,32)]),*bez([(38,32),(29,31),(17,39),(15,54)]),*bez([(15,54),(13,64),(13,74),(18,81)]),*bez([(18,81),(22,84),(27,81),(28,74)]),*bez([(28,74),(29,80),(31,84),(35,87)]),(66,87),*bez([(66,87),(70,83),(72,79),(73,72)]),*bez([(73,72),(75,79),(81,82),(84,78)]),*bez([(84,78),(88,70),(87,60),(84,51)]),*bez([(84,51),(81,38),(71,31),(62,33)]),*bez([(62,33),(61,25),(57,20),(50,20)])),fill=255)
    lumps=np.zeros((N,N)); rr=np.random.default_rng(12)
    for _ in range(120):
        x,y=rr.uniform(-.68,.68),rr.uniform(-.40,.72); s=rr.uniform(.035,.075) if rr.random()<.7 else rr.uniform(.09,.15)
        q=np.sqrt(np.clip(1-((X-x)**2+((Y-y)*1.15)**2)/s**2,0,1)); lumps=np.maximum(lumps,q*(.35+s*4))
    ropes=np.clip(1-np.abs(np.sin(X*9+2.2*np.sin(Y*5)+noise(3,4,4)*.7))/.16,0,1)*.5
    def arm(d,P,k):
        for q in ([(30,45),(25,55),(30,64),(28,75)],[(71,46),(76,55),(71,64),(73,73)]): d.line(P(*bez(q)),fill=255,width=int(2.0*k))
    def m(d,P,k): d.polygon(P(*bez([(41,30),(44,24),(56,23),(59.5,31)]),*bez([(59.5,31),(60,43),(54,50),(49.5,50)]),*bez([(49.5,50),(44,49),(40.5,41),(41,30)])),fill=255)
    def t(d,P,k):
        for i,x in enumerate((43.3,46,48.8,51.6,54.4,57)):
            l=(5,7.5,6,8,6.5,5)[i]; y=(29.5,27.2,26.4,26.3,27.2,29.5)[i]; d.polygon(P((x-1.2,y),(x+1.2,y),(x+.2,y+l)),fill=255)
            if 0<i<5: yb=(0,46.5,49,49,46.8)[i]; d.polygon(P((x-1.1,yb),(x+1.1,yb),(x,yb-(5,6,7,5,6)[i])),fill=255)
    B=mask(b); M=mask(m); inside=B*(1-np.clip(G(M,4)*1.6,0,1)); e=np.clip(G(B,8)*2-1,0,1)
    return [(.85,B),('+',.85,lumps*inside*e),('+',.5,ropes*inside*e),('+',-.9,mask(arm)*B),('+',-1.5,M),('+',1.7,mask(t))]
def snip():  # the two blades of the garden shears
    def half(s):
        def f(d,P,k):
            q=lambda pts:P(*[(50+s*(x-50),y) for x,y in pts])
            d.polygon(q(bez([(47,54),(52,42),(61,26),(70,13)])+bez([(70,13),(70,28),(62,45),(53.5,58)])),fill=255)
            d.line(q(bez([(52,53),(45,62),(41,66),(38,70)])),fill=255,width=int(4*k)); a,b=q([(24,66)])[0],q([(43,86)])[0]; d.ellipse([min(a[0],b[0]),a[1],max(a[0],b[0]),b[1]],outline=255,width=int(3.6*k))
        return mask(f)
    def ed(d,P,k):
        for s in (1,-1): d.line(P(*[(50+s*(x-50),y) for x,y in bez([(50,51),(56,41),(63,27),(69,16)])]),fill=255,width=int(.9*k))
        d.line(P((48.4,52),(51.6,56)),fill=255,width=int(.9*k))
    def pv(d,P,k): d.ellipse([*P((47,51))[0],*P((53,57))[0]],fill=255)
    a,b=half(1),half(-1); return [(.62,a),(1.0,b),(1.25,mask(pv)),('+',-.5,mask(ed))]
def ff():
    def a(d,P,k): d.polygon(P((51,31),(51,69),(80,50)),fill=255); d.polygon(P((20,31),(20,69),(49,50)),fill=255)
    def g(d,P,k):
        for x in (0,-31): d.line(P((56+x,40),(56+x,60),(71.5+x,50),(56+x,40)),fill=255,width=int(1.3*k),joint="curve")
    return [(1,mask(a)),(-.4,mask(g))]
def castle():
    def tower(d,P,x,w,top,base,roof):
        d.rectangle([*P((x-w/2,top))[0],*P((x+w/2,base))[0]],fill=255); d.polygon(P((x-w/2-1.8,top),(x,top-roof),(x+w/2+1.8,top)),fill=255)
    def a(d,P,k):
        for x,w,t,rf in ((50,13,33,20),(33,9,43,16),(67,9,43,16),(21,8,53,13),(79,8,53,13)): tower(d,P,x,w,t,76,rf)
        d.rectangle([*P((21,60))[0],*P((79,76))[0]],fill=255); d.rectangle([*P((14,76))[0],*P((86,80))[0]],fill=255)
        for x in np.arange(26,76,5.0): d.rectangle([*P((x-1.2,57))[0],*P((x+1.2,60.5))[0]],fill=255)
    def c(d,P,k):
        d.rectangle([*P((45.5,68))[0],*P((54.5,76))[0]],fill=255); d.ellipse([*P((45.5,63))[0],*P((54.5,73))[0]],fill=255)
        for x,y in ((50,38),(50,48),(33,48),(67,48),(33,65),(67,65),(21,59),(79,59),(41,65),(59,65)): d.rectangle([*P((x-1.3,y))[0],*P((x+1.3,y+5))[0]],fill=255); d.ellipse([*P((x-1.3,y-1.3))[0],*P((x+1.3,y+1.3))[0]],fill=255)
    return [(1,mask(a)),(-1.0,mask(c))]
def wolf():
    head=sym([(50,30),(43,28),(36,15),(29,31),(24,42),(17,55),(25,55),(23,63),(32,63),(33,71),(41,72),(44,83),(50,86)])
    def a(d,P,k): d.polygon(P(*head),fill=255)
    def muz(d,P,k): d.polygon(P(*sym([(50,45),(44,55),(39,66),(42,76),(50,82)])),fill=255)
    def c(d,P,k):
        for s in (1,-1):
            f=lambda *p:P(*[(50+s*(x-50),y) for x,y in p])
            d.polygon(f((30,46),(43,53),(41,56),(33,53)),fill=255); d.polygon(f((36,21),(40,31),(33,33)),fill=255)
            for q in ([(27,50),(31,57),(30,62)],[(33,57),(36,64),(36,70)],[(46,31),(46,38),(48,44)],[(40,33),(39,38),(41,43)]): d.line(f(*q),fill=200,width=int(1.0*k),joint="curve")
        d.polygon(P((45,65),(55,65),(53,69),(50,71),(47,69)),fill=255); d.line(P((50,70),(50,75)),fill=255,width=int(1.2*k)); d.line(P((43,73),(46,76.5),(50,75),(54,76.5),(57,73)),fill=255,width=int(1.3*k),joint="curve")
    def t(d,P,k):
        for x in (45.2,54.8): d.polygon(P((x-1.3,76),(x+1.3,76),(x,80.5)),fill=255)
    return [(.8,mask(a)),('+',.6,mask(muz)),('+',-1.3,mask(c)),('+',.7,mask(t))]
def goat():
    sk=sym([(50,33),(42,34),(38,42),(39,51),(43,58),(45,70),(46,80),(50,83)])
    def a(d,P,k):
        d.polygon(P(*sk),fill=255)
        for s in (1,-1): d.polygon(P(*[(50+s*(x-50),y) for x,y in ((40,42),(29,46),(24,53),(33,52),(40,48))]),fill=255)
    def horn(d,P,k):
        c=bez([(45,35),(40,16),(16,14),(13,37)])+bez([(13,37),(12,55),(29,60),(31,49)])
        for i,(x,y) in enumerate(c):
            w=5.6*(1-i/len(c))**.75+.5
            for s in (1,-1): X0=50+s*(x-50); d.ellipse([*P((X0-w,y-w))[0],*P((X0+w,y+w))[0]],fill=255)
    def rib(d,P,k):
        c=bez([(45,35),(40,16),(16,14),(13,37)])+bez([(13,37),(12,55),(29,60),(31,49)])
        for i in range(5,70,5):
            (x,y),(u,v)=c[i],c[i+1]; w=5.6*(1-i/len(c))**.75+.5; l=math.hypot(u-x,v-y) or 1; nx,ny=-(v-y)/l*w,(u-x)/l*w
            for s in (1,-1): d.line(P((50+s*(x+nx-50),y+ny),(50+s*(x-nx-50),y-ny)),fill=220,width=int(1.0*k))
    def c(d,P,k):
        for s in (1,-1):
            f=lambda *p:P(*[(50+s*(x-50),y) for x,y in p])
            d.polygon(f((41,45),(46.5,48),(46,53),(42,51.5)),fill=255); d.polygon(f((47,67),(49,69),(48.8,76),(47.4,74)),fill=255)
        d.line(P((50,36),(49.4,43),(50.4,50),(50,60)),fill=170,width=int(.8*k))
    return [(.8,mask(horn)),('+',-.55,mask(rib)),(1.0,mask(a)),('+',-1.4,mask(c))]
def rose():
    L=[]; pet=np.zeros((N,N)); cx,cy=0,-.24
    TH=np.arctan2(Y-cy,X-cx); RR=np.hypot(X-cx,Y-cy)
    for ring,(rad,n,off,ht) in enumerate(((.44,5,.3,.55),(.34,5,.95,.75),(.235,4,.2,.95),(.14,3,.8,1.1))):
        for i in range(n):
            t=off+i*2*math.pi/n; px,py=cx+math.cos(t)*rad*.42,cy+math.sin(t)*rad*.42; q=np.hypot(X-px,Y-py)/(rad*.66)
            h=ht*np.clip(1-q**6,0,1)**.5*(.72+.28*np.clip(q,0,1)**2.2); pet=np.where(q<1,np.maximum(h,np.where(pet>0,pet-.16*np.exp(-((q-1)/.10)**2),0)),pet-.34*np.exp(-((q-1)/.09)**2)*(pet>0))
    sp=(np.abs(((RR/.115-TH/(2*math.pi))%1)-.5)<.13)&(RR<.115); pet=pet-.4*G(sp.astype(float),2)
    def stem(d,P,k):
        d.line(P(*bez([(50,52),(51,64),(47,73),(51,84)])),fill=255,width=int(2.6*k),joint="curve")
        for x,y,s in ((50.3,66,1),(48.7,74,-1)): d.polygon(P((x,y-1.8),(x+4*s,y-2.4),(x,y+1.4)),fill=255)
    def leaf(d,P,k):
        for q in ([(49.5,72),(58,58),(70,60),(79,62)],[(49,69),(40,55),(30,58),(22,59)]):
            c=bez(q); m=(q[0],q[3]); lo=bez([q[3],(q[3][0]-(8 if q[3][0]>50 else -8),q[3][1]+12),(q[0][0]+(10 if q[3][0]>50 else -10),q[0][1]+4),q[0]]); d.polygon(P(*c,*lo),fill=255)
    def vein(d,P,k):
        for q in (((50,72),(76,62.5)),((49,69),(25,59.5))): d.line(P(*q),fill=255,width=int(.9*k))
    return [(.6,mask(stem)),(.6,mask(leaf)),('+',-.5,mask(vein)),('d',np.clip(pet,0,1.4))]
def watch():
    q=np.hypot(X,Y-.06)
    def top(d,P,k):
        d.rectangle([*P((46.5,17))[0],*P((53.5,26))[0]],fill=255); d.rounded_rectangle([*P((43,11.5))[0],*P((57,18.5))[0]],int(1.5*k),fill=255)
        d.line(P((71,31),(76.5,25.5)),fill=255,width=int(4*k)); d.line(P((73.5,22.5),(79.5,28.5)),fill=255,width=int(3.4*k))
    def ticks(d,P,k):
        for i in range(12):
            t=i*math.pi/6; a,b=(22,28) if i%3==0 else (25,28); d.line(P((50+a*math.cos(t),53+a*math.sin(t)),(50+b*math.cos(t),53+b*math.sin(t))),fill=255,width=int((2.6 if i%3==0 else 1.5)*k))
    def kn(d,P,k):  # the hand of the watch is a knife
        rot=lambda pts,t:[(50+x*math.cos(t)-y*math.sin(t),53+x*math.sin(t)+y*math.cos(t)) for x,y in pts]
        d.polygon(P(*rot([(-2.6,2),(2.6,2),(2.6,-12),(0,-22),(-2.6,-15)],.75)),fill=255); d.polygon(P(*rot([(-5,2),(5,2),(5,4.6),(-5,4.6)],.75)),fill=255); d.polygon(P(*rot([(-1.9,4.6),(1.9,4.6),(2.4,15),(-2.4,15)],.75)),fill=255)
    ring=np.clip((.76-q)*N/6,0,1)*np.clip((q-.62)*N/6,0,1); face=np.clip((.62-q)*N/6,0,1)*.28
    return [(.8,mask(top)),('d',1.05*G(ring,3)),('d',face),('+',.75,mask(ticks)),(1.1,mask(kn))]
SIG = dict(house=house, moon=moon, axe=axe, fly=fly, h1=num("1", "HOUR"), h10=h10, h50=num("50", "HOURS"), h100=num("100", "HOURS", 33), r30=num("30", "ROUNDS"), rew=rew, ff=ff, two=two, bars=bars, lamp=lamp,
           fat=fat, snip=snip, castle=castle, wolf=wolf, goat=goat, rose=rose, watch=watch)
LAYERED = ("two", "bars", "lamp", "fat", "snip")  # their layers say for themselves whether they are added ("+") or laid on top
RE8 = ("castle", "wolf", "goat", "rose", "watch")


def sign(name, scale=.86):
    """The sign of a badge as a height for every pixel. Layers: (height, mask), ("+", height, mask) added, ("d", heights) as they are."""
    h = np.zeros((N, N))
    for l in SIG[name]():
        if l[0] == "d": h = np.maximum(h, l[1])
        elif l[0] == "+": h = h + l[1] * .5 * G(l[2], 1.3)
        elif l[0] < 0: h = h + l[0] * .5 * G(l[1], 1.4)
        elif name in LAYERED + RE8 or (l[1].max() > .9 and not (name in ("house", "moon", "fly") and l[0] < .9 and l[0] not in (.55, .42, .75))): h = np.maximum(h, l[0] * G(dome(l[1], 14), 1.2))
        else: h = h + l[0] * .5 * G(l[1], 1.2)
    n = int(N * scale * (1 if name not in RE8 else .76 if name == "watch" else .9))
    im = Image.fromarray(h.astype("f")).resize((n, n), Image.LANCZOS)
    o, p = np.zeros((N, N)), (N - n) // 2
    q = p - (0 if name not in RE8 else int(N * (.055 if name == "watch" else .035)))
    o[q:q + n, p:p + n] = np.asarray(im)
    if name in RE8:  # a small VIII under it
        o = np.maximum(o, .62 * G(mask(lambda d, P, k: d.text((50 * k, 81.5 * k), "VIII", font=ImageFont.truetype(F, int(7.4 * k)), anchor="mm", fill=255)), 1))
    return np.clip(o, -.2, 2)


# (sign, metal 1 bronze 2 silver 3 gold, seed of its wear and mold), in the order of badges()
RE7_SHEET = [("house", 1, 10), ("two", 2, 101), ("moon", 3, 17), ("bars", 3, 112), ("lamp", 1, 123), ("fat", 1, 134), ("axe", 2, 24), ("snip", 2, 145), ("fly", 3, 31), ("r30", 3, 156), ("h1", 1, 167),
             ("h10", 1, 38), ("h50", 2, 178), ("h100", 3, 189), ("rew", 2, 45), ("ff", 3, 200)]
RE8_SHEET = [("castle", 1, 31), ("wolf", 2, 40), ("goat", 3, 49), ("rose", 2, 58), ("watch", 1, 67)]
CELL = 192


def one(job): return molded(*job).resize((CELL, CELL), Image.LANCZOS)


if __name__ == "__main__":
    import multiprocessing as mp
    root = pathlib.Path(__file__).resolve().parent.parent
    with mp.Pool(min(4, mp.cpu_count())) as pool: done = pool.map(one, RE7_SHEET + RE8_SHEET)
    for file, first, count in (("data/badges/re7.png", 0, len(RE7_SHEET)), ("data/badges/re8.png", len(RE7_SHEET), len(RE8_SHEET))):
        sheet = Image.new("RGBA", (4 * CELL, (count + 3) // 4 * CELL))
        for i in range(count): sheet.paste(done[first + i], (i % 4 * CELL, i // 4 * CELL))
        (root / file).parent.mkdir(parents=True, exist_ok=True)
        sheet.save(root / file, optimize=True)
        print(file, sheet.size, (root / file).stat().st_size)
