// (13.149) THE BADGES' MEDALLIONS IN THE BROWSER: the recipe of tools/make_badges.py (metal, light, mold; the owner: "the molded look the best"), for a PC without numpy. data/badges/more.png = MORE below, in
// the order of badges() from kTeamBadges on (src/rank_card.hpp); a new one goes to the end of both. python tools/mold/make_badges_more.py
const N=720,M=N*N,F32=()=>new Float32Array(M),PI=Math.PI;
function rnd(s){return()=>{s|=0;s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296}}
const gauss=r=>Math.sqrt(-2*Math.log(1-r()))*Math.cos(2*PI*r()),cl=(x,a=0,b=1)=>x<a?a:x>b?b:x,ramp=(x,a,b)=>cl((x-a)/(b-a));
const X=F32(),Y=F32(),R=F32(),A=F32();for(let i=0;i<M;i++){X[i]=(i%N-N/2)/(N/2);Y[i]=((i/N|0)-N/2)/(N/2);R[i]=Math.hypot(X[i],Y[i]);A[i]=Math.atan2(Y[i],X[i])}
const map=f=>{const o=F32();for(let i=0;i<M;i++)o[i]=f(i);return o};
function noise(seed,base=4,oct=6,gain=.55){const o=F32(),r=rnd(seed*7919+3);let a=1;
 const w=t=>[((-t+2)*t-1)*t/2,((3*t-5)*t*t+2)/2,((-3*t+4)*t+1)*t/2,(t-1)*t*t/2];
 for(let n=0;n<oct;n++){const k=Math.min(N,base*2**n),q=k+4,g=Float32Array.from({length:q*q},()=>gauss(r)),row=new Float32Array(q*N);
  for(let x=0;x<N;x++){const p=x*k/N,c=p|0,z=w(p-c);for(let y=0;y<q;y++)row[y*N+x]=z[0]*g[y*q+c]+z[1]*g[y*q+c+1]+z[2]*g[y*q+c+2]+z[3]*g[y*q+c+3]}
  for(let y=0;y<N;y++){const p=y*k/N,c=p|0,z=w(p-c);for(let x=0;x<N;x++)o[y*N+x]+=a*(z[0]*row[c*N+x]+z[1]*row[(c+1)*N+x]+z[2]*row[(c+2)*N+x]+z[3]*row[(c+3)*N+x])}
  a*=gain}
 let m=0,s=0;for(const v of o)m+=v;m/=M;for(const v of o)s+=(v-m)**2;s=Math.sqrt(s/M);return o.map(v=>(v-m)/s)}
function G(f,sig){const r=Math.ceil(sig*3),k=[];let t=0;for(let i=-r;i<=r;i++){const v=Math.exp(-i*i/2/sig/sig);k.push(v);t+=v}
 let a=f;for(const [s,o] of [[1,N],[N,1]]){const b=F32();for(let l=0;l<N;l++)for(let p=0;p<N;p++){let v=0;for(let i=-r;i<=r;i++)v+=k[i+r]*a[l*o+cl(p+i,0,N-1)*s];b[l*o+p*s]=v/t}a=b}return a}
function dome(m,w){const d=F32(),I=1e9;for(let i=0;i<M;i++)d[i]=m[i]>.5?I:0; // exact distance to the edge, then a flat top with soft shoulders
 const v=new Int32Array(N),z=new Float64Array(N+1),f=new Float64Array(N);
 for(const [s,o] of [[N,1],[1,N]])for(let l=0;l<N;l++){for(let p=0;p<N;p++)f[p]=d[l*o+p*s];let k=0;v[0]=0;z[0]=-I;z[1]=I;
  for(let q=1;q<N;q++){let x;do{x=(f[q]+q*q-f[v[k]]-v[k]*v[k])/(2*q-2*v[k])}while(x<=z[k]&&--k>=0);k++;v[k]=q;z[k]=x;z[k+1]=I}
  k=0;for(let q=0;q<N;q++){while(z[k+1]<q)k++;d[l*o+q*s]=(q-v[k])**2+f[v[k]]}}
 return d.map(q=>Math.min(Math.sqrt(q)/w,1)**.7)}
function mask(draw,scale=.86){const c=new OffscreenCanvas(N,N),g=c.getContext('2d',{willReadFrequently:true}),k=N/100;g.setTransform(k*scale,0,0,k*scale,N/2*(1-scale),N/2*(1-scale));
 g.fillStyle=g.strokeStyle='#fff';g.lineCap='round';g.lineJoin='round';g.textAlign='center';g.textBaseline='middle';draw(g);const d=g.getImageData(0,0,N,N).data;return map(i=>d[i*4+3]/255)}
// ---- drawing: f = a filled path, s = a line; paths as in SVG, 100 x 100
const f=(...p)=>mask(g=>{for(const q of p)g.fill(new Path2D(q),'evenodd')}),s=(w,...p)=>mask(g=>{g.lineWidth=w;for(const q of p)g.stroke(new Path2D(q))});
const at=(p,x,y,k=1,t=0)=>mask(g=>{g.translate(x,y);g.rotate(t*PI/180);g.scale(k,k);g.fill(new Path2D(p),'evenodd')});
const el=(cx,cy,a,b)=>map(i=>Math.sqrt(cl(1-((X[i]/.86*50+50-cx)/a)**2-((Y[i]/.86*50+50-cy)/b)**2)));
const mul=(a,b)=>a.map((v,i)=>v*b[i]),not=a=>a.map(v=>1-v);
const O=(x,y,r)=>`M${x-r} ${y}a${r} ${r} 0 1 0 ${2*r} 0a${r} ${r} 0 1 0 ${-2*r} 0z`,B=(x,y,w,h)=>`M${x} ${y}h${w}v${h}h${-w}z`;
const HEART='M50 80C22 60 17 47 19 36C21 25 31 20 39 23C45 25 48 29 50 34C52 29 55 25 61 23C69 20 79 25 81 36C83 47 78 60 50 80z';
const BUST='M0 -21C5 -21 8 -17 8 -12C8 -6 5 -2 3.6 -1L3.6 2C9 4 16 5 17 13L17.5 24L-17.5 24L-17 13C-16 5 -9 4 -3.6 2L-3.6 -1C-5 -2 -8 -6 -8 -12C-8 -17 -5 -21 0 -21z';
const LINK='M-7 -11.5h14a11.5 11.5 0 0 1 0 23h-14a11.5 11.5 0 0 1 0 -23zM-6.5 -5.6a5.6 5.6 0 0 0 0 11.2h13a5.6 5.6 0 0 0 0 -11.2z';
const SPADE='M0 -11C2 -5 10 -2 10 4C10 9 4 10 1.6 6.6C1.8 9 3 11 5 12L-5 12C-3 11 -1.8 9 -1.6 6.6C-4 10 -10 9 -10 4C-10 -2 -2 -5 0 -11z';
const CARD='M-15 -22h30a3 3 0 0 1 3 3v38a3 3 0 0 1 -3 3h-30a3 3 0 0 1 -3 -3v-38a3 3 0 0 1 3 -3z';
const STAR=(x,y,r)=>'M'+Array.from({length:10},(_,i)=>{const t=-PI/2+i*PI/5,q=i%2?r*.42:r;return (x+q*Math.cos(t)).toFixed(2)+' '+(y+q*Math.sin(t)).toFixed(2)}).join('L')+'z';
const text=(t,x,y,px,sp=0)=>mask(g=>{g.font=`bold ${px}px Cambria, "DejaVu Serif", serif`;g.letterSpacing=sp+'px';g.fillText(t,x+sp/2,y)});
// each sign: [height, mask] laid on (the higher one is seen), ['+', height, mask] added or cut in, ['d', heights] as they are
const SIG={
 heart:()=>[[1,f(HEART)],['+',-1.5,s(3,'M18 50H36L41 38L48 63L54 43L58 50H82')]],
 bag:()=>[[.7,s(4,'M37 34V27C37 21 41 19 45 19H55C59 19 63 21 63 27V34')],[1,f('M22 34H78C81 34 83 36 83 39V73C83 77 81 79 77 79H23C19 79 17 77 17 73V39C17 36 19 34 22 34z')],['+',-.9,s(1.3,'M17 45H40M60 45H83')],['+',-.7,s(1,'M21 75H79')],['+',-1.1,f(O(50,57,15.5))],['+',2,f('M46 46H54V53H61V61H54V68H46V61H39V53H46z')]],
 chain:()=>{const a=at(LINK,31.5,68.5,1,-45),c=at(LINK,68.5,31.5,1,-45),b=s(6.6,'M36.5 63.5L63.5 36.5');return [[1,a],[1,c],['cut',G(s(8.5,'M37 63L63 37'),2)],[1.1,b],['+',.6,s(1.2,'M38 60.5L60.5 38')]]},
 four:()=>{const p=[[31,47,.86,.6],[69,47,.86,.6],[41,56,1,.85],[60,58,1,1.1]];const l=[];for(const [x,y,k,h] of p){const m=at(BUST,x,y,k),e=G(m,4);l.push(['cut',e],[h,m]);}return l},
 shuffle:()=>{const a='M17 34H30C46 34 52 66 68 66H71',b='M17 66H30C46 66 52 34 68 34H71';return [[.7,s(7.5,b)],['cut',G(s(9,'M40 42L60 58'),3)],[1,s(7.5,a)],[1,f('M69 22L86 34L69 46z','M69 54L86 66L69 78z')]]},
 bed:()=>[[.95,s(3.4,'M17 27V78M35 27V60M17 27C20 20 32 20 35 27','M84 46V78')],[.7,s(1.8,'M23 25V58M29 25V58')],[.95,f(O(17,25,3.4),O(35,25,3.4),O(84,44,3.4))],[.8,f('M17 58H84V68H17z')],[1.1,f('M21 57C20 49 27 47 34 48C39 49 39 57 39 57z')],[1,f('M39 58C40 46 50 44 57 46C66 47 73 44 80 50C83 53 82 58 82 58z')],['+',-.8,s(1,'M47 56C49 51 52 49 56 48M60 57C62 53 66 50 72 50','M18 63H83')]],
 dinner:()=>[['d',map(i=>{const q=Math.hypot(X[i]/.86*50,Y[i]/.86*50);return .55*cl((22-q)/1.4)-.35*cl((14.5-q)/2.5)+.35*Math.exp(-(((q-20)/1.5)**2))})],[1,s(3.2,'M19 45V80')],[1,f('M12.5 22H15V37H17.7V22H20.3V37H23V22H25.5V41C25.5 47 22 48 19 48C16 48 12.5 47 12.5 41z')],[1,s(3.4,'M80 55V80')],[1,f('M78 20C87 24 88 44 83 57H78z')],['+',-.6,s(.8,'M80.5 26V54')],[.95,at('M0 -9C5 -9 8 -5 8 0C8 6 3 9 -2 8C-8 7 -10 2 -8 -3C-6 -7 -3 -9 0 -9z',50,51,.95)],['+',.9,at('M0 -5C3 -5 4 -2 3 1C2 4 -3 4 -4 1C-5 -2 -3 -5 0 -5z',50,51)]],
 cake:()=>[[.75,f('M13 77H87V82H13z')],[.95,f('M20 55C20 51 23 50 26 50H74C77 50 80 51 80 55V77H20z')],[1.15,f('M20 58V54C20 49 24 48 27 48H73C76 48 80 49 80 54V58C80 63 74 63 73 59C72 65 65 65 64 59C63 67 56 66 55 59C54 63 47 63 46 59C45 68 37 67 36 59C35 64 28 64 27 59C26 62 20 62 20 58z')],[.8,s(3.2,'M32 47V34M44 47V31M56 47V31M68 47V34')],[1.2,f(...[[32,34],[44,31],[56,31],[68,34]].map(([x,y])=>`M${x} ${y-15}C${x+5} ${y-8} ${x+4} ${y-3} ${x} ${y-3}C${x-4} ${y-3} ${x-5} ${y-8} ${x} ${y-15}z`))],['+',-.6,s(1,'M22 70C30 67 34 73 42 70C50 67 54 73 62 70C70 67 72 73 78 70')]],
 skull:()=>[['d',el(50,43,29,29).map(v=>1.15*v)],[.8,f('M31 56H69V69C69 77 63 80 50 80C37 80 31 77 31 69z')],['d',el(31,57,8,6).map(v=>.8*v)],['d',el(69,57,8,6).map(v=>.8*v)],['+',-2.4,f('M30 46C32 39 44 40 45 47C46 56 40 59 35 58C29 57 28 52 30 46z','M70 46C68 39 56 40 55 47C54 56 60 59 65 58C71 57 72 52 70 46z','M50 54L55 65C53 67 51 65 50 63C49 65 47 67 45 65z')],['+',-1.1,s(1.2,'M37 69V79M43.5 70V80M50 70V80M56.5 70V80M63 69V79','M34 70H66')],['+',-1,s(1.3,'M58 16L55 23L60 28L56 35','M60 28L66 31')]],
 gasmask:()=>[[.6,s(5,'M24 38L12 30M76 38L88 30M27 60L15 69M73 60L85 69')],[.95,f('M50 15C70 15 79 28 78 45C77 58 70 66 63 70H37C30 66 23 58 22 45C21 28 30 15 50 15z')],['d',map(i=>{const q=Math.min(Math.hypot(X[i]/.86*50+14,Y[i]/.86*50+7),Math.hypot(X[i]/.86*50-14,Y[i]/.86*50+7));return 1.35*Math.exp(-(((q-11)/1.7)**2))})],['+',-1.3,f(O(36,43,9.4),O(64,43,9.4))],['+',.8,s(1.6,'M31 39C32 37 34 36 36 36','M59 39C60 37 62 36 64 36')],[1.2,f(O(50,72,13.5))],['+',-.9,f(O(50,72,9.6))],['+',1,f(O(50,72,2.6),...Array.from({length:6},(_,i)=>O(50+6.2*Math.cos(i*PI/3),72+6.2*Math.sin(i*PI/3),1.5)))],['+',-.7,s(1.1,'M50 16V28','M44 57L47 52H53L56 57')]],
 fist:()=>[[.75,f('M33 62H69L66 86H36z')],[.95,f('M25 42C25 38 28 36 31 36H70C75 36 78 40 78 46V56C78 64 73 69 66 69H38C30 69 25 64 25 56z')],...[[31,.98],[43,1.08],[55,1.08],[67,1]].map(([x,h])=>[h,mask(g=>{g.beginPath();g.roundRect(x-6,24+(x===31?3:x===67?2:0),11.6,27,5.6);g.fill()})]),['+',-.9,s(1.3,'M37 30V50M49 28V50M61 29V50')],['+',-.6,s(1,'M26 38H36M38 36H48M50 36H60M62 37H72')],[1.3,f('M24 49C24 45 28 44 32 45L55 50C60 51 61 57 57 59C54 61 50 60 46 59L34 58C28 57 24 55 24 49z')],['+',-.6,s(1,'M47 51C46 54 46 56 47 58','M39 75H64M40 80H62')]],
 reel:()=>[['d',map(i=>{const x=X[i]/.86*50,y=Y[i]/.86*50,q=Math.hypot(x,y);let v=.8*cl((34-q)/1.6)+.35*Math.exp(-(((q-32)/1.8)**2));for(let k=0;k<6;k++){const t=k*PI/3+PI/6,e=Math.hypot(x-20*Math.cos(t),y-20*Math.sin(t));v+=.3*Math.exp(-(((e-8.4)/1)**2));v-=.95*cl((7.6-e)/1.4)}return v+.45*cl((6.5-q)/1.2)-1.1*cl((2.6-q)/1)})],[.62,f('M69 76C76 80 82 80 90 78L91 84C82 87 72 86 63 80z')],['+',-1,f('M73 80.2h2v2h-2z','M78 81h2v2h-2z','M83 80.6h2v2h-2z')]],
 cards:()=>{const a=at(CARD,39,49,1.12,-14),b=at(CARD,60,52,1.12,12);return [[.7,a],['+',-1.1,at(CARD.replace(/M-15.*/,'M-14.5 -18.5h29v37h-29zM-13.3 -17.3v34.6h26.6v-34.6z'),39,49,1.12,-14)],['+',-1.2,at('M0 -7C4 -11 9 -8 8 -3C7 1 3 5 0 8C-3 5 -7 1 -8 -3C-9 -8 -4 -11 0 -7z',30,45,.62,-14)],['cut',G(b,4)],[1.05,b],['+',-1.4,at(SPADE,60,52,1.18,12)],['+',-1.2,at(SPADE,50.5,31.5,.34,12)],['+',-1.2,at(SPADE,69.5,72.5,.34,192)]]},
 n21:()=>[[1,text('21',50,46,47)],[1,text('EXACT',50,73,8,2.6)],[1,s(1.1,'M30 65.5H70')]],
 hand:()=>[[1,f('M33 88L34 76C27 70 23 62 16 55C12 51 17 46 22 49C27 52 30 56 33 58L29 30C28 24 35 23 37 28L42 49L43 21C43 15 51 15 51 21L52 48L58 24C59 18 67 20 66 26L62 51L70 36C73 31 80 34 77 40C73 50 71 62 68 70C67 74 66 77 66 80L67 88z')],['+',-.8,s(1.1,'M34 57C41 53 54 53 63 57','M38 73C41 64 48 61 60 63','M36 60C41 66 42 73 40 80')],['+',-.6,s(.9,'M31.5 39L38 37.5M43.5 33H50.5M55.5 36L63 38M69 45L74 47.5','M34 48L41 46M44 42H51M54 44L61 46')],['+',-.7,s(1.1,'M35 83H66')]],
 drop:()=>[['d',map(i=>{const x=X[i]/.86*50,y=Y[i]/.86*50+50;if(y<14||y>76)return 0;const c=54,r=y>c?Math.sqrt(cl(22*22-(y-c)**2,0,1e4)):22*Math.sin(PI/2*cl((y-14)/(c-14)))**1.6;return r<=0?0:1.15*Math.sqrt(cl(1-(x/r)**2))**.8})],['+',1.1,s(3,'M36 58C36 64 40 69 45 71')],[.6,f(O(24,76,4),O(76,74,5),O(68,84,3),O(35,85,3.2),O(18,63,2.2),O(82,60,2.4))]],
 cup:()=>[[.75,s(4.2,'M31 29C17 26 16 44 34 50','M69 29C83 26 84 44 66 50')],[1.05,f('M29 20H71C71 42 66 56 54 59V68H46V59C34 56 29 42 29 20z')],[1.15,f('M27 17H73V23H27z')],[.95,f('M39 67H61V72H39z','M33 72H67V83H33z')],['+',-1.2,f(STAR(50,38,10))],['+',-.7,s(1,'M38 77.5H62')]],
 rabbit:()=>[[1,f('M12 60C14 50 24 42 36 42C46 42 52 45 58 44C60 40 63 37 67 36C61 30 56 22 58 18C61 14 69 24 72 31C71 23 74 15 78 17C82 20 79 30 78 36C84 38 88 43 89 47C89 51 84 52 79 52C76 56 71 59 68 61L80 69C83 72 80 75 76 74L58 66C52 68 45 68 39 66L27 73L15 82C11 84 8 81 11 77L20 67C16 66 13 64 12 60z')],[.8,f(O(12.5,55,4.6))],['+',-1.5,f(O(79.5,43.5,1.9))],['+',-.7,s(1.1,'M36 64C29 62 26 55 31 49','M60 63C57 60 57 56 60 53','M62 22L69 33M77 21L75 33')]],
 wall:()=>{const hole='M50 22L56 27L66 25L67 35L76 41L71 50L77 60L68 65L66 75L56 73L49 80L42 73L31 75L31 64L22 58L29 49L23 39L33 35L35 25L44 28z',w=f(B(15,20,70,60)),h=f(hole);const lines=[];for(let y=20;y<=80;y+=10)lines.push(`M15 ${y}H85`);for(let r=0;r<6;r++)for(let x=r%2?22:29;x<85;x+=14)lines.push(`M${x} ${20+r*10}v10`);
  return [[.72,w],['+',-.9,mul(s(1.5,...lines),not(h))],['+',.5,mul(G(s(2.4,hole+'z'),1),not(h))],['cut',h],['d',el(50,50,17,23).map(v=>.95*v)],['+',-1.6,f('M37 46C40 41 46 43 46 47C44 50 39 50 37 46z','M63 46C60 41 54 43 54 47C56 50 61 50 63 46z','M39 56C44 53 56 53 61 56C60 67 55 71 50 71C45 71 40 67 39 56z')],['+',1.9,f('M41 55.5L44 55L43 62zM46 54.6L49 54.4L47.7 63zM51 54.4L54 54.6L52.3 63zM56 55L59 55.5L57 62zM44 68.5L47 69.8L46 62.6zM49 70.4L52 70.4L50.4 63.8zM54 69.6L56.5 68L54.6 62.4z')]]},
 night:()=>[[1,f('M60 16A35 35 0 1 0 84 64A29 29 0 1 1 60 16z')],[.9,f(STAR(70,36,9),STAR(56,52,5))]],
 terror:()=>[['d',map(i=>{const q=Math.hypot(X[i]/.86*50,Y[i]/.86*50);return 1.05*Math.sqrt(cl(1-(q/34)**2))**.7})],['+',-2.2,f('M27 27C33 42 37 58 37 80C32 62 27 46 21 34z','M43 20C48 38 51 58 50 84C46 62 42 42 36 24z','M59 20C62 38 64 58 62 82C59 62 56 42 52 22z','M74 27C75 41 75 56 72 74C70 58 69 44 67 26z')]],
 podium:()=>[[.95,f(B(38,52,24,30))],[.75,f(B(15,62,23,20))],[.65,f(B(62,68,23,14))],['+',-1.2,text('1',50,68,19)],['+',-1.1,text('2',26.5,73,14)],['+',-1.1,text('3',73.5,76,11)],[1.15,f(STAR(50,31,17))],['+',.35,f(STAR(50,31,8))]]
};
function sign(name){let h=F32();for(const l of SIG[name]()){
 if(l[0]==='d'){h=h.map((v,i)=>Math.max(v,l[1][i]))}
 else if(l[0]==='cut'){const c=l[1];h=h.map((v,i)=>v*(1-cl(c[i]*1.25)))}  // a gap round what lies over it
 else if(l[0]==='+'){const b=G(l[2],1.3);h=h.map((v,i)=>v+l[1]*.5*b[i])}
 else{const b=G(dome(l[1],12),1.2);h=h.map((v,i)=>Math.max(v,l[0]*b[i]))}}
 return h.map(v=>cl(v,-.2,2))}
const ALB={1:[.50,.29,.17],2:[.50,.51,.53],3:[.66,.47,.19]},DIRT={1:[.05,.045,.035],2:[.035,.037,.04],3:[.06,.04,.02]};
function scratches(seed,n=46){const r=rnd(seed*31+7);return mask(g=>{g.setTransform(.5,0,0,.5,0,0);for(let i=0;i<n;i++){let x=r()*2*N,y=r()*2*N;const a=.6+.7*gauss(r),l=Math.abs(190*gauss(r))+30,c=.15*gauss(r);g.strokeStyle=`rgba(255,255,255,${(70+185*r())/255})`;g.lineWidth=[1,1,2,3][r()*4|0];g.beginPath();for(let t=0;t<=1.001;t+=1/11)g.lineTo(x+l*t*Math.cos(a+c*t),y+l*t*Math.sin(a+c*t));g.stroke()}},1)}
const normals=H=>{const nx=F32(),ny=F32(),nz=F32();for(let y=0;y<N;y++)for(let x=0;x<N;x++){const i=y*N+x,l=Math.max(0,x-1),r=Math.min(N-1,x+1),u=Math.max(0,y-1),d=Math.min(N-1,y+1),gx=(H[y*N+r]-H[y*N+l])/(r-l),gy=(H[d*N+x]-H[u*N+x])/(d-u),z=1/Math.sqrt(gx*gx+gy*gy+1);nx[i]=-gx*z;ny[i]=-gy*z;nz[i]=z}return[nx,ny,nz]};
const aa=m=>cl(m*N/3),ring=(r,r0,w,s=.015)=>ramp(r,r0-w,r0-w+s)*(1-ramp(r,r0-s,r0));
function molded(name,metal,seed){
 const sg=sign(name),wn=noise(seed+5,5,4),rim=map(i=>.965+.012*Math.sin(3*A[i]+seed)+.006*Math.sin(7*A[i]+seed*2)+.003*wn[i]),sil=map(i=>aa(rim[i]-R[i]));
 const h=map(i=>{const r=R[i];let v=ramp(rim[i]-r,0,.05)**.6*.75;v*=1-ramp(.84-r,0,.03)*.72;v+=.16*ring(r,.80,.022);
  if(metal===3){const t=Math.round(A[i]/(PI/20))*PI/20;v+=.32*cl(1-Math.hypot(X[i]-.895*Math.cos(t),Y[i]-.895*Math.sin(t))/.026)**.5}
  if(metal===2)v+=.12*(Math.sin(A[i]*60)>0?1:0)*ring(r,.945,.09,.02);return v+sg[i]*.72});
 // the metal
 const n1=noise(seed,3,7),n2=noise(seed+1,24,5,.7),n3=noise(seed+2,6,6),sc=scratches(seed+3),[nx,ny,nz]=normals(map(i=>h[i]*34+n1[i]*1.1+n2[i]*.22-sc[i]*1.1-ramp(n3[i],1.35,2.2)*3.2)),g16=G(h,16),g7=G(h,7),al=ALB[metal],di=DIRT[metal],col=new Float32Array(M*3),e2=v=>Math.exp(-v);
 for(let i=0;i<M;i++){const cav=g16[i]-h[i],ao=cl(1-ramp(cav,.02,.5)*.8),cave=ramp(cav+.05*n1[i],0,.27),rx=2*nz[i]*nx[i],ry=2*nz[i]*ny[i];
  let env=.10+.20*ramp(-ry,-.6,1)+1.5*e2(((rx+.45)/.30)**2+((ry+.52)/.26)**2)+.42*e2(((rx-.62)/.25)**2+((ry-.25)/.4)**2);env+=.16*e2(((ry+.12)/.10)**2);
  const dif=cl(-.50*nx[i]-.58*ny[i]+.64*nz[i]),up=ramp(sg[i],.12,.55),field=1-ramp(R[i],.80,.845);
  let rub=cl(ramp(h[i]-g7[i],.015,.12)+.25*ramp(n3[i],.2,1.6));rub=cl(rub+.62*up);const tar=cl(.86+.14*n1[i]+.10*n3[i]-.78*rub),green=metal===1?ramp(n3[i]*.5+cave*1.5,.75,1.9)*.55:0;
  for(let c=0;c<3;c++){const b=al[c]*(1-tar*.80)+[.075,.062,.05][c]*tar*.5;let v=b*(dif*.62+.10)+b*env*1.55*(1-tar*.62);v=v*(1-green)+[.17,.25,.20][c]*(dif*.8+.1)*green;v=v*(1-cave*.80)+di[c]*cave*.80;v*=1-.50*field*(1-up);v*=ao*(1-.30*ramp(X[i]*.6+Y[i]*.8,-.2,1.1));v=Math.max(0,v*1.75);v/=1+v*.35;col[i*3+c]=cl(v)**(1/2.2)}}
 // the mold over it
 const fz=noise(seed+20,5,7,.62),roots=[.5,1.15,2.0,2.9,3.6,4.9].map(v=>v+seed*.37),mod=(a,b)=>((a%b)+b)%b;
 const g=map(i=>{const r=R[i],q=fz[i];let t=0;for(const a of roots)t+=e2((((mod(A[i]-a+PI,2*PI)-PI)-.28*Math.sin(r*9+a*3)-.05*q)*r/(.055*(1.25-r*.2)*(.35+r)))**2)*ramp(r,.42+.12*Math.sin(a*5),.95);
  return cl(ramp(r+.10*q,.80,1.02)*ramp(Math.sin(A[i]-.9-seed)+.5*q,-.1,.7)+ramp(t+.12*q,.34,.7))});
 const g3=G(g,3),g9=G(g,9),m1=noise(seed+21,40,4,.75),m2=noise(seed+22,14,4),[mx,my,mz]=normals(map(i=>g3[i]*22+m1[i]*1.6*g[i]+Math.abs(m2[i])*3.5*g[i])),out=new Float32Array(M*4);
 for(let i=0;i<M;i++){const sp=e2(((2*mz[i]*mx[i]+.45)/.24)**2+((2*mz[i]*my[i]+.52)/.22)**2),d=cl(-.5*mx[i]-.58*my[i]+.64*mz[i]),sh=cl(g9[i]*1.1),a=cl(g[i]*1.3),alpha=Math.max(sil[i],cl(g[i]*1.5)*aa(1-R[i]));
  for(let c=0;c<3;c++){const mc=cl(([.040,.036,.034][c]*(d*1.5+.25)+sp*[.34,.35,.36][c])*.8)**(1/2.2);out[i*4+c]=cl(col[i*3+c]*(1-.6*sh*(1-g[i]))*(1-a)+mc*a)*alpha}out[i*4+3]=alpha}
 return out}
// [sign, metal 1 bronze 2 silver 3 gold, seed of its wear and mold]
const MORE=[['heart',1,211],['bag',2,222],['chain',3,233],['four',2,244],['shuffle',2,255],['bed',1,266],['dinner',1,277],['cake',1,288],['skull',3,299],['gasmask',2,310],['fist',2,321],['reel',3,332],['night',2,343],['terror',3,354],
 ['cards',1,343],['n21',2,354],['hand',3,365],['drop',1,376],['cup',3,387],['rabbit',2,398],['wall',2,409],['podium',2,420]];
function cell(i,size){const p=molded(...MORE[i]),k=N/size,o=new Uint8ClampedArray(size*size*4);  // every pixel: the middle of all under it
 for(let y=0;y<size;y++)for(let x=0;x<size;x++){const q=[0,0,0,0];let n=0;for(let v=Math.floor(y*k);v<Math.ceil((y+1)*k);v++)for(let u=Math.floor(x*k);u<Math.ceil((x+1)*k);u++){const w=(Math.min(u+1,(x+1)*k)-Math.max(u,x*k))*(Math.min(v+1,(y+1)*k)-Math.max(v,y*k));for(let c=0;c<4;c++)q[c]+=w*p[(v*N+u)*4+c];n+=w}
  const a=q[3]/n,j=(y*size+x)*4;for(let c=0;c<3;c++)o[j+c]=a>0?255*q[c]/n/a:0;o[j+3]=255*a}
 return new ImageData(o,size,size)}
