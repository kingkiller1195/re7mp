// (13.147) THE CASSETTE, 386 x 212: a shell with screws, a torn paper label, the reels behind a window, a photo under tape. What takes a colour of the player's own is baked twice (linear): what is there without
// the colour, and how much of the colour is added; the launcher puts them together (gui_extras.inl, draw_cassette). The finishes, in the order of finishes() in src/rank_card.hpp:
const FIN=['plain','static','clear','rust','wood','mold','gold','master'],SEED=[7,19,118,93,77,31,52,140];
const w=386,h=212,win={l:78,t:146,w:230,h:44,r:7},cx=[122,264],cy=168;
const rbox=(x,y,l,t,w,h,r)=>{const qx=Math.abs(x-l-w/2)-w/2+r,qy=Math.abs(y-t-h/2)-h/2+r;return Math.hypot(Math.max(qx,0),Math.max(qy,0))+Math.min(Math.max(qx,qy),0)-r}; // below 0 = inside
// a clear shell: the two packs of tape, the posts, the guide
const inside=(x,y)=>{let c=[.10,.115,.12],H=0,s=.05;for(const i of[0,1]){const d=Math.hypot(x-cx[i],y-cy),R0=i?58:82;if(d<R0){c=[.17,.105,.072].map(v=>v*(1+.22*Math.sin(d*3.1)));s=.2;H=1.2*sm(R0-d,0,2)}}for(const[a,b]of[[22,168],[364,168],[34,196],[352,196],[193,190]]){const d=Math.hypot(x-a,y-b);if(d<6){c=[.62,.64,.63];H=2.6*sm(6-d,0,1.5);s=.5}}if(Math.abs(y-190-Math.abs(x-193)*.02)<1.3&&x>26&&x<360){c=[.20,.12,.08];s=.35;H=.8}return{h:H,c,s,g:.1}}
const shell=(fin,B,sd)=>{
 return(x,y)=>{const o=Math.max(.6,-rbox(x,y,1,1,w-2,h-2,9));let H=-4.2*(1-sm(o,0,5))-1.5*Math.exp(-(((o-9)/.8)**2)),c=B,s=.20,g=.09;const n=fbm(x*.45,y*.45,sd,2),k=scr(x,y,sd+5,.3)+scr(x,y,sd+8,-.6)*.8;
  const ribL=x>13&&x<30&&y>30&&y<182,ribR=x>w-30&&x<w-13&&y>30&&y<182;if(ribL||ribR)H+=1.0*Math.sin(y*Math.PI/2.2);
  const lab=rbox(x,y,34,10,w-68,126,5);H-=1.3*sm(-lab,-1,1.2);const wn=rbox(x,y,win.l-5,win.t-5,win.w+10,win.h+10,10);H+=1.4*sm(-wn,-1.5,2);
  if(y>196&&x>96&&x<w-96)H-=1.2*sm(Math.sin(x*Math.PI/9),.2,.6);const ar=x>40&&x<58&&Math.abs(y-168)<(58-x)*.45&&x<58;if(ar)H+=.9;const ar2=x>w-58&&x<w-40&&Math.abs(y-168)<(w-40-x)*.45;if(ar2)H+=.9;
  for(const[a,b]of[[15,15],[w-15,15],[15,h-15],[w-15,h-15],[w/2,203]]){const d=Math.hypot(x-a,y-b);if(d<6.4){H-=1.5*sm(6.4-d,0,1.2);if(d<4.8){H+=1.9*Math.sqrt(1-(d/4.8)**2);c=[.42,.41,.39];s=.5;const q=Math.min(Math.abs((x-a)*.8+(y-b)*.6),Math.abs((x-a)*.6-(y-b)*.8));if(q<.75&&d<3.4){H-=1.2;c=[.05,.05,.05]}}}}
  const metal=c!==B;let dirt=sm(fbm(x*.022,y*.03,sd+3,5,.6),.0,1)*.5+(1-sm(o,0,14))*.3;
  if(!metal){
   if(fin=='wood'){const p=fbm(x*.008,y*.22,sd+9,5,.6),q=fbm(x*.02+p,y*.7,sd+12,3);c=[.40,.255,.135].map(v=>v*(1+.55*p+.22*q));H+=p*.7+q*.25;s=.10}
   if(fin=='gold'){const q=sm(fbm(x*.03,y*.03,sd+9,5,.62),.1,.95);c=mix([.80,.56,.19],[.24,.16,.06],q*.75);s=.55;g=.12;H+=fbm(x*.3,y*.3,sd+4,3)*.35;dirt*=.7}
   if(fin=='rust'){const q=fbm(x*.035,y*.035,sd+9,6,.62),z=sm(q,-.25,.25);c=mix(B.map(v=>v*.8+.05),mix([.40,.17,.065],[.20,.085,.045],sm(fbm(x*.12,y*.12,sd+13,4),-.4,.5)),z);H+=z*(fbm(x*.35,y*.35,sd+14,4,.65)*1.4)-(.9*sm(.12-Math.abs(q),0,.1));s=.2*(1-z)}
   if(fin=='static'){const q=noise(Math.floor(x/2.2)+.5,Math.floor(y/1.6)+.5,sd+9)*.5+.5,z=sm(noise(x*.02,Math.floor(y/3)*.8,sd+10),.1,.5);c=mix(B,[.72,.74,.74],z*q*.75)}
   if(fin=='clear'){c=mix(B,[.66,.74,.76],.35);s=.5;g=.06}
  }
  if(!metal&&fin=='master'){const a=Math.atan2(y-168,x-193),d=Math.hypot(x-193,y-168),ray=Math.cos(a*22),z=sm(ray,.90,.985)*sm(d,18,60),bd=Math.exp(-(((o-7)/2.1)**2));c=mix([.035,.028,.03],[.36,.03,.035],sm(y,60,212)*.9+.1*fbm(x*.05,y*.05,sd,4));const q=Math.max(z*.85,bd);c=mix(c,mix([.80,.57,.20],[.34,.22,.07],sm(fbm(x*.05,y*.05,sd+9,4),0,.9)*.7),q);H+=q*1.1;s=.30+.3*q;g=.08;dirt*=.5}
  const wear=cl(k*.6+sm(3.6-o,0,2.5)*.35*(fbm(x*.09,y*.09,sd+6,3)+.6));c=c.map((v,i)=>{v=v+([.055,.045,.035][i]-v)*dirt*.62;return v+([.74,.72,.68][i]-v)*wear*(fin=='gold'?.1:.24)});
  let r={h:H+n*.12-k*.55,c,s,g,a:1};if(fin=='clear'&&!metal){const a=.34+.45*sm(5-o,0,4)+.25*cl(k*.6),q=inside(x,y);r.c=mix(q.c,r.c,a);r.h=r.h*.7+q.h*.5};
  if(fin=='mold'){const e=Math.min(x,y,w-x,h-y),m=mold(x,y,w,h,sd+40,46);r=wet(r,m,x,y,sd+60)}
  return r}};
const reels=(R,sd,t={})=>(x,y)=>{const X=x+win.l,Y=y+win.t;let c=[.028,.025,.022],H=0,s=.03,g=.1;const full=[(t.wound??.62)*46+15,(1-(t.wound??.62))*46+15];
  for(const i of[0,1]){const d=Math.hypot(X-cx[i],Y-cy);if(d<full[i]&&d>15){c=[.105,.066,.048].map(v=>v*(1+.35*Math.sin(d*4.2)+.18*noise(d*1.3,3,sd)));s=.16;H=0;const a=Math.atan2(Y-cy,X-cx);s*=.4+1.2*Math.pow(Math.abs(Math.cos(a*1-.9)),6)}}
  for(const i of[0,1]){const d=Math.hypot(X-cx[i],Y-cy);if(d<=17){const a=Math.atan2(Y-cy,X-cx[i])+(t.turn||.4)+i;c=R.map(v=>v*(.92+.10*fbm(X*.3,Y*.3,sd+3,3)));H=2.4*sm(17-d,0,1.4)-1.2*Math.exp(-(((d-13.4)/.8)**2));s=.22;const hole=9.4+(Math.cos(a*6)>.55?-2.6:0);if(d<hole){c=[.03,.028,.026];H=-2.5;s=0}const sp=Math.cos(a*3);if(d>9.8&&d<12.6&&sp>.86){c=R.map(v=>v*.5);H-=.8}}}
  if(Y>184){c=[.16,.10,.07];s=.12}return{h:H,c,s,g}}
const label=(L,SP,sd)=>(x,y,w,h)=>{const e=edge(x,y,w,h)+fbm(x*.22,y*.22,sd+80,3)*1.5,n=fbm(x*.022,y*.034,sd+82,5,.6),f=noise(x*1.6,y*.5,sd+84),st=sm(n,.10,.95),ring=Math.exp(-(((Math.hypot(x-w*.80,y-h*.86)-23)/1.5)**2))*(.4+.4*n);let c=L.map(v=>v*(.95+.04*f));if(y<13)c=mix(c,SP,.90-.4*sm(f+n,.35,1.3));if(y>14&&y<15)c=mix(c,SP,.6);if(y>40&&Math.abs((y-46)%17)<.5&&x>10&&x<w-104)c=mix(c,[.42,.35,.27],.34);c=mix(c,[.40,.28,.15],Math.min(.7,st*.52+ring*.6));c=mix(c,[.30,.21,.12],(1-sm(e,0,6))*.5);const cr=Math.max(0,1-Math.abs(fbm(x*.011+sd,y*.017,sd+92,3)*20))*.8,k=scr(x,y,sd+95,.8);c=mix(c,[.82,.79,.72],cl(cr*.18+k*.35));return{h:n*.4+f*.08-cr*.6+sm(e,0,1.2)*.9,c:c.map(v=>v*.93),s:.02,a:sm(e,.3,1.4)}}
const dirt=(s,a)=>(x,y,w,h)=>{const k=scr(x,y,s,1.2)*.9+scr(x,y,s+2,.2)*.6,st=sm(fbm(x*.03,y*.034,s+4,5,.62),.1,1.1)*.7+(1-sm(edge(x,y,w,h)+fbm(x*.1,y*.1,s+6,3)*6,0,7))*.5,d=sm(noise(x*.9,y*.9,s+8),.86,.95)*.5,l=cl(k*.5+d);return l>st*.6?{h:0,c:[.80,.77,.70],a:l*.5*a}:{h:0,c:[.05,.036,.022],a:cl(st)*.62*a}}
// the glass over the reels
const reelsGlass=(x,W,H)=>{const g=x.createLinearGradient(0,0,W*.62,H*2.2);[[0,'#ffffff3a'],[.15,'#ffffff3a'],[.26,'#ffffff0a'],[.44,'#ffffff00'],[.60,'#ffffff12'],[.68,'#ffffff00']].forEach(([a,c])=>g.addColorStop(a,c));x.fillStyle=g;x.fillRect(0,0,W,H);x.drawImage(mat(win.w,win.h,2,dirt(77,.6)),0,0);const s=x.createLinearGradient(0,0,0,H*.35);s.addColorStop(0,'#000000c0');s.addColorStop(1,'#00000000');x.fillStyle=s;x.fillRect(0,0,W,H)};
// [without the colour, half of what the colour adds]: out = first + 2 * colour * second
const linear=(w,h,q,f,top)=>{const a=mat(w,h,q,f([0,0,0])),b=mat(w,h,q,f([.5,.5,.5]));for(const c of[a,b])if(top)top(c.getContext('2d'),c.width,c.height);const x=b.getContext('2d'),p=a.getContext('2d').getImageData(0,0,a.width,a.height),r=x.getImageData(0,0,a.width,a.height);for(let i=0;i<r.data.length;i+=4){for(let k=0;k<3;k++)r.data[i+k]=Math.max(0,r.data[i+k]-p.data[i+k]);r.data[i+3]=255}x.putImageData(r,0,0);return[a,b]};
const polaroid=()=>{const c=document.createElement('canvas');c.width=240;c.height=276;const x=c.getContext('2d');x.fillStyle='#ddd6c6';x.fillRect(0,0,240,276);x.clearRect(15,15,210,210);x.fillStyle='#0000003a';x.fillRect(15,15,210,3);x.fillRect(15,15,3,210);x.drawImage(mat(80,92,3,dirt(127,.9)),0,0);return c};
