// Bindu long-form film engine: one canvas, one deterministic frame(t).
const W=1920,H=1080,FPS=30;
const BG='#0B0B0C',WH='#F4F1EA',GR='#8E8A82',DIM='#3A3836',AC='#E1251B';
const COL=['#2DB86C','#F08FCF','#6FA8F2','#F7DF45'];
const SC={x:960,y:560};
const cv=document.getElementById('c'),ctx=cv.getContext('2d');
const clamp=(u,a=0,b=1)=>Math.max(a,Math.min(b,u)),lerp=(a,b,u)=>a+(b-a)*u;
const prog=(t,a,d)=>clamp((t-a)/d);
const eo=u=>1-Math.pow(1-clamp(u),3),ei=u=>Math.pow(clamp(u),3),eio=u=>{u=clamp(u);return u<.5?4*u*u*u:1-Math.pow(-2*u+2,3)/2};
const back=u=>{u=clamp(u);const c1=1.25,c3=c1+1;return 1+c3*Math.pow(u-1,3)+c1*Math.pow(u-1,2)};
const pop=(t,a,d=.5)=>t<a?0:back(prog(t,a,d));
const twos=t=>Math.floor(t*15)/15;
const rnd=i=>{const x=Math.sin(i*127.1+311.7)*43758.5453;return x-Math.floor(x)};
const F=(w,s)=>`${w} ${s}px "Inter Display", Inter, sans-serif`;
const tw=(s,f)=>{ctx.font=f;return ctx.measureText(s).width};
function circle(x,y,r,c=WH,a=1){if(r<=0||a<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.fillStyle=c;ctx.beginPath();ctx.arc(x,y,r,0,7);ctx.fill();ctx.restore()}
function ring(x,y,r,c=WH,lw=4,a=1){if(r<=0||a<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.strokeStyle=c;ctx.lineWidth=lw;ctx.beginPath();ctx.arc(x,y,r,0,7);ctx.stroke();ctx.restore()}
function rr(x,y,w,h,r){ctx.beginPath();ctx.roundRect(x,y,w,h,r)}
function box(x,y,w,h,r,{fill=null,stroke=WH,lw=5,a=1,dash=null}={}){ctx.save();ctx.globalAlpha*=a;rr(x,y,w,h,r);if(fill){ctx.fillStyle=fill;ctx.fill()}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=lw;if(dash)ctx.setLineDash(dash);ctx.stroke()}ctx.restore()}
function line(x1,y1,x2,y2,c=WH,lw=5,a=1,dash=null){if(a<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.strokeStyle=c;ctx.lineWidth=lw;ctx.lineCap='round';if(dash)ctx.setLineDash(dash);ctx.beginPath();ctx.moveTo(x1,y1);ctx.lineTo(x2,y2);ctx.stroke();ctx.restore()}
function txt(s,x,y,size,{w=700,c=WH,align='left',a=1}={}){if(a<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.font=F(w,size);ctx.fillStyle=c;ctx.textAlign=align;ctx.textBaseline='alphabetic';ctx.fillText(s,x,y);ctx.restore()}
// text that rises from behind a mask, character by character. segs: string or [[text,colour,weight?],...]
function rise(segs,x,base,size,t,tin,tout,{weight=700,align='left'}={}){
 if(t<tin||t>=tout)return 0;if(typeof segs==='string')segs=[[segs,WH]];
 const q=eio(prog(t,tout-.3,.3));let wsum=0,nch=0;const ws=segs.map(s=>{const w=tw(s[0],F(s[2]||weight,size));wsum+=w;nch+=s[0].length;return w});
 let x0=align==='center'?x-wsum/2:align==='right'?x-wsum:x;const stag=Math.min(.03,.34/Math.max(1,nch));
 ctx.save();ctx.textBaseline='alphabetic';ctx.textAlign='left';ctx.beginPath();ctx.rect(x0-20,base-size*1.02,wsum+40,size*1.34);ctx.clip();
 let ci=0,sx=x0;segs.forEach((s,i)=>{ctx.font=F(s[2]||weight,size);ctx.fillStyle=s[1]||WH;for(let k=0;k<s[0].length;k++,ci++){const p=eo(prog(t,tin+ci*stag,.5));if(p<=0)continue;
   ctx.fillText(s[0][k],sx+ctx.measureText(s[0].slice(0,k)).width,base+(1-p)*size*1.15-q*size*1.15)}sx+=ws[i]});
 ctx.restore();return wsum}
// label line: bold name + grey note, centred on one fixed line above the captions
const LBY=900;
function label(bold,note,t,tin,tout,{accent=false,y=LBY,x=SC.x}={}){if(t<tin||t>=tout)return;const fb=F(700,44),fn=F(400,30);const wb=tw(bold,fb),wn=note?tw(note,fn)+44:0;const x0=x-(wb+wn)/2;
 rise([[bold,accent?AC:WH]],x0,y,44,t,tin,tout);if(note)rise([[note,GR,400]],x0+wb+44,y,30,t,tin+.1,tout,{weight:400})}
const labelStop=(bold,note='',{y=LBY,x=SC.x}={})=>{const wb=tw(bold,F(700,44)),wn=note?tw(note,F(400,30))+44:0;return{x:x-(wb+wn)/2+wb+20,y:y-9,r:9}};
function chip(s,x,y,t,tin,{mark=null,size=30,c=WH,fill=null,tc=null}={}){const k=pop(t,tin,.4);if(k<=0)return;const f=F(600,size),w=tw(s,f)+size*1.5+(mark?size*1.1:0),h=size*1.9;
 ctx.save();ctx.translate(x,y);ctx.scale(k,k);box(-w/2,-h/2,w,h,h/2,{stroke:c,lw:3,fill});txt(s,-w/2+size*.75,size*.36,size,{w:600,c:tc||c});
 if(mark){const mx=w/2-size*.95,u=prog(t,tin+.25,.25);ctx.strokeStyle=c;ctx.lineWidth=4;ctx.lineCap='round';ctx.beginPath();
  if(mark==='x'){ctx.moveTo(mx-9,-9);ctx.lineTo(mx-9+18*u,-9+18*u);if(u>.5){ctx.moveTo(mx+9,-9);ctx.lineTo(mx+9-18*(u-.5)*2,-9+18*(u-.5)*2)}}
  else{ctx.moveTo(mx-10,0);ctx.lineTo(mx-10+7*Math.min(1,u*2),7*Math.min(1,u*2));if(u>.5){ctx.lineTo(mx-3+14*(u-.5)*2,7-17*(u-.5)*2)}}ctx.stroke()}
 ctx.restore()}
// pawn figure: round head on a tapered body
function pawn(x,y,s=1,c=WH,a=1){if(a<=0||s<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.fillStyle=c;ctx.beginPath();ctx.arc(x,y-46*s,15*s,0,7);ctx.fill();ctx.beginPath();ctx.moveTo(x-9*s,y-28*s);ctx.lineTo(x+9*s,y-28*s);ctx.lineTo(x+19*s,y);ctx.lineTo(x-19*s,y);ctx.closePath();ctx.fill();ctx.restore()}
// television: outline body, screen, legs
function tv(x,y,w,{on=0,c=WH,legs=true,ant=false,lw=6}={}){const h=w*.74;box(x-w/2,y-h/2,w,h,w*.09,{stroke:c,lw});box(x-w*.4,y-h*.38,w*.62,h*.76,w*.06,{stroke:c,lw:lw*.6,fill:on>0?`rgba(244,241,234,${.10*on})`:null});
 circle(x+w*.36,y-h*.2,w*.035,c);circle(x+w*.36,y,w*.035,c);if(legs){line(x-w*.28,y+h/2,x-w*.36,y+h/2+w*.12,c,lw);line(x+w*.28,y+h/2,x+w*.36,y+h/2+w*.12,c,lw)}
 if(ant){line(x,y-h/2,x-w*.14,y-h/2-w*.17,c,lw*.7);line(x,y-h/2,x+w*.14,y-h/2-w*.17,c,lw*.7)}return{sx:x-w*.09,sy:y,sw:w*.62,sh:h*.76}}
// images: the supplied Doordarshan logo cut into its two curves and its disc, photos, and tinted copies
const IMG={},TINT={};
const loadImg=(k,src)=>new Promise(r=>{const im=new Image();im.onload=()=>{IMG[k]=im;r()};im.onerror=()=>r();im.src=src});
function tint(k,c){if(c===WH)return IMG[k];const id=k+c;if(!TINT[id]){const im=IMG[k],o=new OffscreenCanvas(im.width,im.height),x=o.getContext('2d');x.drawImage(im,0,0);x.globalCompositeOperation='source-in';x.fillStyle=c;x.fillRect(0,0,o.width,o.height);TINT[id]=o}return TINT[id]}
// the logo sits in a 1280 x 1030 box; its disc is centred at (647.5, 495.7) with radius 227. R = half the logo's width.
const LG={w:1280,h:1030,cx:647.5,cy:495.7},PUP=227/640;
// mark(x,y,R): p1,p2 = draw progress of each curve (wipe), sep = pull the curves apart, rot = spin,
// pupil = show the logo's own disc (otherwise the bindu sits there), rot2 = PI is the real logo, 0 lays curve 2 on curve 1
function mark(x,y,R,{p1=1,p2=1,sep=0,rot=0,c=WH,c2=null,a=1,pupil=false,pc=WH,sy=1,rot2=Math.PI}={}){if(a<=0||R<=0||!IMG.c1)return;const s=R/640;ctx.save();ctx.globalAlpha*=a;ctx.translate(x,y);ctx.scale(1,sy);ctx.rotate(rot);
 [[p1,'c1',-1,.88,c],[p2,'c2',1,1.88,c2||c]].forEach(([p,k,dir,a0,col],i)=>{if(p<=0)return;ctx.save();if(i)ctx.rotate(rot2-Math.PI);ctx.translate(0,dir*sep*R);
  if(p<1){ctx.beginPath();ctx.moveTo(0,0);ctx.arc(0,0,R*1.7,Math.PI*a0,Math.PI*a0+p*Math.PI*1.9);ctx.closePath();ctx.clip()}
  ctx.drawImage(tint(k,col),-LG.cx*s,-LG.cy*s,LG.w*s,LG.h*s);ctx.restore()});
 if(pupil)ctx.drawImage(tint('disc',pc),-LG.cx*s,-LG.cy*s,LG.w*s,LG.h*s);ctx.restore()}
// where the pen is while a curve is being drawn (i = 0 or 1, p = progress)
function penAt(x,y,R,i,p){const a=Math.PI*(i?1.88:.88)+p*Math.PI*1.9,f=p<.62?1:lerp(1,.42,(p-.62)/.38);return{x:x+Math.cos(a)*R*f,y:y+Math.sin(a)*R*.8*f}}
// a real photo on a card, with its credit underneath
function photo(k,cx,cy,w,h,t,tin,{credit='',tout=1e9}={}){const im=IMG[k];if(!im||t<tin||t>=tout)return;const q=pop(t,tin,.5)*(1-eio(prog(t,tout-.25,.25)));if(q<=0)return;ctx.save();ctx.translate(cx,cy);ctx.scale(q,q);ctx.save();rr(-w/2,-h/2,w,h,18);ctx.clip();
 const sc=Math.max(w/im.width,h/im.height),zoom=1+.04*prog(t,tin,6);ctx.drawImage(im,-im.width*sc*zoom/2,-im.height*sc*zoom/2,im.width*sc*zoom,im.height*sc*zoom);ctx.restore();box(-w/2,-h/2,w,h,18,{lw:4});
 if(credit)txt(credit,-w/2,h/2+34,20,{w:400,c:GR});ctx.restore()}
// India, from state outlines (lon/lat), with pins
const MAPC={lon:82.8,lat:22.6};
const proj=(lon,lat,m)=>({x:m.x+(lon-MAPC.lon)*.92*m.h/29.5,y:m.y-(lat-MAPC.lat)*m.h/29.5});
function india(m,t,tin,{a=1}={}){const u=eo(prog(t,tin,1.0));if(u<=0)return;ctx.save();ctx.globalAlpha*=a;ctx.strokeStyle=GR;ctx.lineWidth=2;ctx.lineJoin='round';ctx.fillStyle='rgba(244,241,234,.045)';
 INDIA.forEach((r,ri)=>{const n=Math.max(2,Math.floor(r.length*u));ctx.beginPath();for(let i=0;i<n;i++){const q=proj(r[i][0],r[i][1],m);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y)}if(u>=1){ctx.closePath();ctx.fill()}ctx.stroke()});ctx.restore()}
function pin(q,name,t,tin,{side=1,c=WH,size=28}={}){const k=pop(t,tin,.45);if(k<=0)return;ring(q.x,q.y,14*k,c,4);const p=((t-tin)*.7)%1;ring(q.x,q.y,14+p*40,c,2,(1-p)*.6);
 if(name){const w=tw(name,F(600,size));line(q.x+side*18,q.y,q.x+side*44,q.y,c,2,k);txt(name,q.x+side*54-(side<0?w:0),q.y+size*.35,size,{w:600,c,a:k})}}
// a dashed arc between two map points; arcPt returns the point at progress u
function arcPt(a,b,u,lift=.22){const mx=(a.x+b.x)/2,my=(a.y+b.y)/2,d=Math.hypot(b.x-a.x,b.y-a.y),nx=-(b.y-a.y)/d,ny=(b.x-a.x)/d,cx=mx+nx*d*lift,cy=my+ny*d*lift;return{x:(1-u)*(1-u)*a.x+2*(1-u)*u*cx+u*u*b.x,y:(1-u)*(1-u)*a.y+2*(1-u)*u*cy+u*u*b.y}}
function route(a,b,u,lift=.22){if(u<=0)return;ctx.save();ctx.strokeStyle=WH;ctx.lineWidth=3;ctx.setLineDash([3,12]);ctx.lineCap='round';ctx.beginPath();for(let i=0;i<=40*u;i++){const q=arcPt(a,b,i/40,lift);i?ctx.lineTo(q.x,q.y):ctx.moveTo(q.x,q.y)}ctx.stroke();ctx.restore()}
const CITY={delhi:[77.21,28.61],ahd:[72.57,23.02],south:[76.6,9.6],ne:[94.2,26.1]};
// faint drifting dot field: the ground is never fully still
function ground(t){ctx.fillStyle=BG;ctx.fillRect(0,0,W,H);ctx.fillStyle='rgba(244,241,234,.055)';const g=60,ox=(t*6)%g,oy=(t*3)%g;ctx.beginPath();for(let y=-g;y<H+g;y+=g)for(let x=-g;x<W+g;x+=g){ctx.moveTo(x+ox+2,y+oy);ctx.arc(x+ox,y+oy,2,0,7)}ctx.fill()}

// ---------- scenes ----------
const SCENES=[],CUES=[];
const cue=(t,type,gain=1)=>CUES.push([+t.toFixed(3),type,gain]);
// S(a,b,draw,dot): draw(t) paints the stage; dot(t) says where the bindu is.
const S=(a,b,draw,dot)=>SCENES.push({a,b,draw,dot});
const XF=.22; // scenes overlap by this much on each side of a cut
let HEAD=[],CAPS=[],DUR=0,START={x:SC.x,y:SC.y,r:58};
const HX=110;
function header(t){for(const h of HEAD){if(t<h.a||t>=h.b)continue;rise([[h.label,GR,400]],HX,128,28,t,h.a,h.b,{weight:400});rise(h.big,HX,206,74,t,h.a+.06,h.b);
 if(h.sub)rise(h.sub,HX,256,28,t,h.a+.25,h.b,{weight:400})}}
const CHAP=[[0,'Hook'],[15.47,'1959'],[34.14,'Chhat'],[50.91,'1976'],[90.99,'Teen baatein'],[114.36,'Ghoomti aankh'],[134.92,'Safar'],[171.06,'Psychology'],[197.55,'Twist'],[217.84,'Sabak'],[252.43,'Tum']];
function chapters(t){const x0=HX,x1=W-HX,y=1058;CHAP.forEach((c,i)=>{const a=c[0],b=i+1<CHAP.length?CHAP[i+1][0]:DUR,xa=lerp(x0,x1,a/DUR)+3,xb=lerp(x0,x1,b/DUR)-3;line(xa,y,xb,y,DIM,4);if(t>a)line(xa,y,lerp(xa,xb,clamp((t-a)/(b-a))),y,t<b?WH:GR,4)})}
function wordmark(t){txt('bindu',W-HX-18,128,34,{w:700,c:GR,align:'right'});circle(W-HX-8,123,5,GR)}
// captions: each word lands as it is spoken; one accent word per line
const CAPY=1002,CAPS_SIZE=46;
function captions(t){for(const p of CAPS){if(t<p.in||t>=p.out)continue;const pout=eio(prog(t,p.out-.18,.18));ctx.save();ctx.globalAlpha=1-pout;const f=F(600,CAPS_SIZE);const sp=tw(' ',f);
 let wsum=0;const ws=p.words.map(w=>{const x=tw(w.s,f);wsum+=x;return x});wsum+=sp*(p.words.length-1);let x=SC.x-wsum/2;
 p.words.forEach((w,i)=>{const u=eo(prog(t,w.t,.22));if(u>0)txt(w.s,x,CAPY+(1-u)*14,CAPS_SIZE,{w:600,c:w.ac?AC:WH,a:u});x+=ws[i]+sp});ctx.restore()}}
const TR=.6;
function dotAt(t){let i=SCENES.findIndex(s=>t>=s.a&&t<s.b);if(i<0)i=SCENES.length-1;const sc=SCENES[i];let p=sc.dot(t);
 if(i>0&&t<sc.a+TR){const q=SCENES[i-1].dot(sc.a-1e-3),u=eio((t-sc.a)/TR),d=Math.hypot(p.x-q.x,p.y-q.y),hop=Math.sin(u*Math.PI)*Math.min(90,d*.18);
  p={x:lerp(q.x,p.x,u),y:lerp(q.y,p.y,u)-hop,r:lerp(q.r,p.r,u)*(1+.18*Math.sin(u*Math.PI))}}
 else if(t<sc.a+TR+.3&&i>0){const u=(t-sc.a-TR)/.3;p={...p,r:p.r*(1+.22*Math.sin(u*Math.PI))}}
 return p}
function drawDot(t){const p=dotAt(t);const br=1+.035*Math.sin(t*3.2);circle(p.x,p.y,p.r*br,AC)}
function frame(t){ground(t);
 for(const sc of SCENES){if(t<sc.a-XF||t>=sc.b+XF)continue;const i=eo(prog(t,sc.a-XF,XF*2)),o=eio(prog(t,sc.b-XF,XF*2));const first=sc===SCENES[0],last=sc===SCENES[SCENES.length-1];
  const a=(first?1:i)*(last?1:1-o);if(a<=0)continue;const k=1-.05*(1-(first?1:i))+.05*(last?0:o);ctx.save();ctx.globalAlpha=a;ctx.translate(SC.x,SC.y);ctx.scale(k,k);ctx.translate(-SC.x,-SC.y);sc.draw(t);ctx.restore()}
 header(t);wordmark(t);chapters(t);drawDot(t);captions(t)}
