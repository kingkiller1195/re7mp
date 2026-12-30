// (13.147) What the surfaces are made of: noise, scratches, mold, paint. Used by surfaces.html, stickers.js and tape.js.
// ---- materials: a height for every pixel, lit from the top left
function rnd(s){return()=>{s|=0;s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296}}
const lat={};function noise(x,y,seed){const k=seed;if(!lat[k]){const r=rnd(seed*7919+3);lat[k]=Float32Array.from({length:65536},()=>r()*2-1)}const g=lat[k],xi=Math.floor(x),yi=Math.floor(y),u=x-xi,v=y-yi,s=u*u*(3-2*u),t=v*v*(3-2*v),q=(a,b)=>g[((b&255)<<8)|(a&255)];
 return (q(xi,yi)*(1-s)+q(xi+1,yi)*s)*(1-t)+(q(xi,yi+1)*(1-s)+q(xi+1,yi+1)*s)*t}
const fbm=(x,y,s,o=5,g=.5)=>{let a=1,r=0,n=0;for(let i=0;i<o;i++){r+=a*noise(x*2**i,y*2**i,s+i);n+=a;a*=g}return r/n*1.8};
const cl=(x,a=0,b=1)=>Math.min(b,Math.max(a,x)),sm=(x,a,b)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)};
const mix=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t),edge=(x,y,w,h)=>Math.min(x,y,w-x,h-y);
const scr=(x,y,s,ang=.25)=>{const u=x*Math.cos(ang)+y*Math.sin(ang),v=-x*Math.sin(ang)+y*Math.cos(ang);return Math.max(0,noise(v*1.7,u*.012,s)-.62)*2.6*sm(noise(u*.03,v*.05,s+9),-.1,.4)};
const mold=(x,y,w,h,s,r=26)=>{const e=edge(x,y,w,h),n=fbm(x*.035,y*.035,s,5,.6),v=1-Math.abs(fbm(x*.022+3,y*.022,s+20,3))*7;return cl(sm(n*r+r*.42-e,0,6)*sm(noise(x*.008+s,y*.013,s+31),.0,.45)+sm(v,.25,.9)*sm(r*1.9-e+n*14,0,20)*sm(noise(x*.009,y*.02+s,s+33),.05,.5))};
const wet=(r,m,x,y,s)=>{if(m<=0)return r;const g=fbm(x*.11,y*.11,s,5,.62),q=1-Math.abs(fbm(x*.07,y*.07,s+7,3))*3;r.h+=m*(3.2+g*3.6+Math.max(0,q)*1.6);r.c=mix(r.c,[.040+.018*g,.037+.016*g,.036+.014*g],cl(m*1.4));r.s=(r.s||0)*(1-m)+m*.34;r.g=(r.g||.08)*(1-m)+.045*m;return r};
const more=(x,y,w,h,s,r,n)=>{let m=0;for(let i=0;i<n;i++)m=Math.max(m,mold(x,y,w,h,s+i*400,r));return m};
const mp=(s,col,o={})=>(x,y,w,h)=>{const e=edge(x,y,w,h),n=fbm(x*.045,y*.06,s,6,.62),f=fbm(x*.35,y*.35,s+3,3,.7),k=scr(x,y,s+5)+scr(x,y,s+7,-.5),chip=sm(n*1.05+k*.7+(1-sm(e,0,o.wear||9))*.6+f*.14-.74,0,.09);let c=mix(col.map(v=>v*(.84+.22*fbm(x*.02,y*.03,s+9,4))),[.088,.084,.078],chip);c=mix(c,[.02,.018,.016],sm(fbm(x*.012,y*.02,s+25,5,.6),.1,.9)*.6);let m=o.mold?more(x,y,w,h,s+40,o.mold,o.n||1):0;if(o.calm)m*=sm(Math.abs(x-w/2),o.calm,o.calm+60);return wet({h:-3*(1-sm(e,0,3.5))+(1-chip)*1.5+f*.3-k*.4,c,s:.16,g:.09,a:o.rough?sm(e+n*9-1,0,2.5):1},m,x,y,s+60)};
const grime=(s,a=1)=>(x,y,w,h)=>{const e=edge(x,y,w,h),k=scr(x,y,s,1.45)*.9+scr(x,y,s+2,.2)*.6,st=sm(fbm(x*.012,y*.014,s+4,6,.62),.18,1.1)*.8+(1-sm(e+fbm(x*.05,y*.05,s+6,4)*14,0,16))*.75,d=sm(noise(x*.8,y*.8,s+8),.86,.95)*.55;const l=cl(k*.55+d);return l>st*.6?{h:0,c:[.78,.74,.66],a:l*.6*a}:{h:0,c:[.035,.026,.018],a:cl(st)*.85*a}};
