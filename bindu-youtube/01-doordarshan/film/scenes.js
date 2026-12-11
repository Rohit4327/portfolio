// Doordarshan ki aankh: captions, headers and scenes, cut to audio/vo.mp3 (273.8 s).
// ---------- captions: [start, end of speech, text]. *word* = the accent word ----------
const C=[
[0.10,1.79,"Tumhare bachpan ki pehli *screen*,"],[2.14,2.63,"*kisne* banayi?"],[3.18,4.49,"Kisi badi *agency* ne nahi."],[4.84,5.96,"Ek design *student* ne."],[6.38,6.83,"*Class* mein."],
[7.33,10.27,"Aur jise tum pachaas saal se *aankh* samajh rahe ho,"],[10.52,11.88,"shayad woh aankh hai hi *nahi*."],[12.48,13.06,"Wahan aayenge."],[13.50,14.80,"Pehle thoda *peeche* chalte hain."],
[15.47,16.59,"Unnees sau *unsath*."],[16.93,17.32,"Dilli."],[17.90,22.59,"All India Radio ke ek chhote se studio se India ka pehla *TV* prasaran hota hai."],
[23.05,23.95,"Hafte mein *do* din."],[24.16,24.79,"Ek ghanta."],[25.16,26.55,"Na serial, na *cricket*."],[26.89,29.12,"Bas school ke bachchon aur *kisaanon* ke liye programme."],
[29.63,31.61,"TV tab radio ka *chhota bhai* tha."],[31.98,32.80,"Na apna *naam*."],[33.00,33.77,"Na apna *chehra*."],
[34.14,37.62,"Aur jis ghar mein TV aa gaya, wahan ek naya *kaam* bhi aa gaya."],[38.02,39.34,"Koi ek insaan *chhat* pe."],[39.65,40.67,"*Antenna* ghumata hua."],
[41.02,41.45,"*Aaya?*"],[41.73,42.40,"*Nahi* aaya!"],[42.72,43.01,"Ab?"],[43.31,43.83,"Thoda *aur!*"],[44.12,45.20,"Bas bas bas, *hilna mat!*"],
[46.13,47.77,"Har ghar mein ek *aisa* insaan tha."],[48.12,48.90,"Use *yaad* rakhna."],[49.25,50.30,"Aakhir mein kaam aayega."],
[50.91,52.77,"Kahani unnees sau *chhihattar* ki hai."],[53.22,56.12,"Ek April ko TV, radio se *alag* hota hai."],[56.52,57.44,"Naya naam milta hai:"],[57.76,58.53,"*Doordarshan*."],[59.00,60.08,"Par *nishaan* nahi tha."],
[60.45,63.02,"Ye kaam milta hai *NID* Ahmedabad ko."],[63.35,64.58,"Aur unmein the ek student,"],[64.86,66.25,"*Devashis* Bhattacharyya."],
[66.62,67.56,"Par ek *problem* thi."],[68.00,71.11,"India mein har nishaan ka matlab har jagah *alag* hai."],[71.49,73.02,"Ek phool. Ek *rang*."],[73.23,73.81,"Ek akshar."],[74.15,74.72,"Kahin *shubh*,"],[74.97,75.59,"kahin kuch *aur*."],
[76.02,77.92,"Toh Devashis ne banaye *do curve*."],[78.30,79.50,"Ek *upar* se aata hua."],[79.78,80.52,"Ek *neeche* se."],[80.85,82.00,"Beech mein ek *bindu*."],[82.36,83.08,"Ek *aankh*."],
[83.45,86.52,"Jiska matlab dakshin se north-east tak *ek* hai."],[86.90,87.53,"TV kya hai?"],[87.88,88.28,"*Dekhna*."],[88.68,89.59,"Aur dekhta kaun hai?"],[90.01,90.44,"*Aankh*."],
[90.99,92.84,"Ab is nishaan ko *dhyaan* se dekho."],[93.23,93.73,"*Pehli* baat."],[94.03,95.62,"Isme ek bhi *akshar* nahi hai."],[95.95,97.27,"Na Hindi, na English."],[97.52,98.83,"Isliye ye *sabka* hai."],
[99.21,99.86,"*Doosri* baat."],[100.14,101.69,"Dono curve *ek jaise* hain."],[102.04,103.89,"Ek ko *ghumao*, doosra mil jaata hai."],
[104.35,104.98,"*Teesri* baat."],[105.29,108.28,"Kehte hain, NID se *chaudah* design Dilli gaye the."],[108.61,110.36,"Aur *Indira Gandhi* ne yahi chuna."],[110.69,112.19,"Ek student ka *classwork*."],[112.44,114.00,"Ab poore desh ka *chehra*."],
[114.36,116.28,"Par TV pe logo sirf dikhta nahi."],[116.59,117.17,"*Chalta* hai."],[117.53,119.78,"Aur chhihattar mein *computer graphics* hain hi nahi."],
[120.12,123.12,"Toh NID ke *R L Mistry* ne sketch ki copies banayi."],[123.45,124.53,"*Camera* ke neeche rakhi."],[124.77,126.25,"Aur *ghuma ghuma* ke shoot ki."],[126.65,128.78,"Frame, by frame, by *frame*."],
[129.24,131.07,"Dhun banayi Pandit *Ravi Shankar* ne."],[131.38,134.44,"Saath mein Ustad Ali Ahmed Hussain Khan ki *shehnai*."],
[134.92,136.87,"Ek April, unnees sau *chhihattar*."],[137.17,139.68,"Ye aankh pehli baar TV pe *ghoomti* hai."],[140.01,140.82,"Black and white."],
[141.40,142.43,"Unnees sau *bayaasi*."],[142.81,145.78,"Asian Games aate hain, aur aankh *rangeen* ho jaati hai."],[146.10,146.87,"Phir *Hum Log*."],[147.12,147.71,"*Chitrahaar*."],[147.99,149.19,"Sunday subah *Rangoli*."],
[149.59,152.59,"Aur jab Ramayan aati thi, sadkein *khaali* ho jaati thi."],[153.05,153.76,"Ek *screen*."],[153.97,154.49,"Ek *time*."],[154.82,156.47,"Poora *mohalla* ek kamre mein."],
[156.80,158.12,"Aur beech mein kabhi kabhi:"],[158.33,159.72,"*rukavat* ke liye khed hai."],
[160.18,161.29,"Phir *nabbe* ka dashak."],[161.53,162.22,"*Cable* aata hai."],[162.47,163.88,"Ek ke baad ek *channel*."],[164.42,166.96,"Aaj *nau sau* se zyada hain."],[167.56,168.81,"Aur DD ki aankh,"],[169.16,170.54,"*bheed* mein kho jaati hai."],
[171.06,171.50,"Phir bhi."],[171.99,174.69,"Aaj ye aankh dikhe, toh dil *khush* kyun ho jaata hai?"],
[175.18,178.44,"Psychology mein iska naam hai: *mere-exposure* effect."],[178.71,180.16,"Jo cheez *baar baar* dikhe,"],[180.37,182.00,"dimaag use *pasand* karne lagta hai."],
[182.33,183.79,"Jaise roz bajta *gaana*."],[184.11,184.94,"Pehle din *ajeeb*,"],[185.18,186.35,"dasve din *favourite*."],
[186.76,188.47,"Aur ye aankh tumne *kitni* baar dekhi?"],[188.82,189.47,"Har subah."],[189.76,191.75,"Har shaam. Har *programme* se pehle."],[192.00,192.91,"*Saalon* tak."],
[193.29,194.50,"Tumne ise *chuna* nahi tha."],[194.81,195.66,"Ye bas *wahan* thi."],[196.05,197.18,"Aur wahi *kaafi* tha."],
[197.55,199.76,"Ab woh baat, jo maine *shuru* mein kahi thi."],[200.15,202.66,"Devashis ke *teacher* the Vikas Satwalekar."],[202.96,205.79,"Aur unhe lagta hai, aankh banane ka *iraada* tha hi nahi."],[206.07,206.79,"*Do curve* the."],[207.12,208.44,"Bas aankh *jaise* dikh gaye."],
[208.81,209.19,"Socho."],[209.61,212.69,"Pachaas saal se poora desh jise *aankh* keh raha hai,"],[212.91,214.50,"woh shayad sirf do *lakeerein* thi."],[214.91,216.07,"Aankh *humne* banayi."],[216.45,217.44,"Apne *dimaag* mein."],
[217.84,219.35,"Aur yahin hai design ka *rule*."],[219.76,220.72,"Keep it *simple*."],[221.10,224.25,"Itna simple, ki dekhne wala apna *matlab* khud bhar le."],[224.61,227.16,"Itna simple, ki koi bhi *yaad* se bana le."],[227.49,228.18,"Jaise *smiley*."],
[228.50,229.13,"*Test* karna hai?"],[229.43,229.94,"Video *roko*."],[230.26,232.13,"*Paanch* second mein ye nishaan bana ke dekho."],[232.53,233.06,"*Ban gaya* na."],[233.36,235.32,"Ab apne *bank* ka logo banao."],[235.64,236.35,"Wahi *farak* hai."],
[236.74,238.66,"Tumhare *phone* pe bhi yahi rule chalta hai."],[238.97,243.03,"Jo app tum bina naam padhe dhoondh lete ho, uska *icon* bhi yahi karta hai."],[243.38,244.01,"Ek *shape*."],[244.31,245.03,"Ek *idea*."],
[245.40,246.13,"Toh yaad rakhna."],[246.44,249.88,"Tumhare bachpan ki pehli screen, ek *student* ka sketch hai."],[250.17,252.03,"Jo *pachaas saal* se ghoom raha hai."],
[252.43,255.12,"Aur woh insaan yaad hai? Chhat pe, *antenna* ke saath?"],[255.49,256.63,"Ye video *usi* ko bhejo."],[256.92,258.05,"Aur poocho: *aaya?*"],
[258.39,260.88,"Kahaani achhi lagi, toh bindu ko *subscribe* karo."],[261.09,262.19,"Aur *bell* icon daba dena."],[262.40,265.32,"Taaki agli kahaani ka *signal* seedha tum tak pahunche."],[265.55,266.62,"Bina *antenna* ghumaye."],
[266.98,268.04,"Aur jaate jaate."],[268.33,270.23,"*Papa* ke saath DD pe kya dekhte the?"],[270.55,272.65,"Ramayan, Chitrahaar, ya *cricket*?"],[272.97,273.60,"*Comment* karo."],
];
CAPS=C.map(([a,b,s],i)=>{const raw=s.split(' ');let acOn=false;const words=raw.map(w=>{let ac=acOn;if(w.startsWith('*')){ac=true;acOn=true}if(w.replace(/[.,?!:]+$/,'').endsWith('*'))acOn=false;return{s:w.replace(/\*/g,''),ac}});
 const tot=words.reduce((n,w)=>n+w.s.length+1.5,0);let acc=0;words.forEach(w=>{w.t=a+(b-a)*.92*acc/tot;acc+=w.s.length+1.5});
 return{in:a,out:Math.min(i+1<C.length?C[i+1][0]-.02:b+1,b+.9),words}});
DUR=277.5;

// ---------- headers: one per chapter ----------
HEAD=[
 {a:.05,b:12.3,label:'bachpan ki',big:[['pehli '],['screen',AC]]},
 {a:15.47,b:33.9,label:'15 Sept 1959 · Dilli',big:[['Pehla '],['TV',AC]]},
 {a:34.14,b:50.7,label:'har ghar mein',big:[['Chhat pe ek '],['insaan',AC]]},
 {a:50.91,b:60.3,label:'1 April 1976',big:[['Alag '],['pehchaan',AC]]},
 {a:60.45,b:66.4,label:'ye kaam mila',big:[['NID',AC],[' Ahmedabad']]},
 {a:66.62,b:75.9,label:'India mein',big:[['har '],['nishaan',AC]],sub:[['matlab har jagah alag',GR,400]]},
 {a:76.02,b:90.8,label:'toh banaye',big:[['do '],['curve',AC]],sub:[['Logo: Doordarshan (Prasar Bharati)',GR,400]]},
 {a:90.99,b:114.2,label:'dhyaan se dekho',big:[['Teen '],['baatein',AC]]},
 {a:114.36,b:134.7,label:'1976 · bina computer',big:[['Ghoomti '],['aankh',AC]]},
 {a:134.92,b:141.2,label:'on air',big:[['1 April '],['1976',AC]]},
 {a:141.4,b:160.0,label:'ek hi channel',big:[['1982',AC],[' se rangeen']]},
 {a:160.18,b:170.9,label:'phir aaya',big:[['cable ',],['TV',AC]]},
 {a:171.99,b:197.3,label:'psychology',big:[['mere-',],['exposure',AC]],sub:[['Robert Zajonc, 1968',GR,400]]},
 {a:197.55,b:217.6,label:'ab woh baat',big:[['Aankh thi hi '],['nahi?',AC]]},
 {a:217.84,b:236.5,label:'design ka rule',big:[['Keep it '],['simple',AC]]},
 {a:236.74,b:245.2,label:'tumhare phone pe',big:[['Ek shape. Ek '],['idea.',AC]]},
 {a:245.4,b:252.2,label:'yaad rakhna',big:[['ek student ka '],['sketch',AC]]},
 {a:252.43,b:258.2,label:'ye video',big:[['usi ko '],['bhejo',AC]]},
 {a:258.39,b:266.8,label:'bindu.stories',big:[['Subscribe + '],['bell',AC]]},
 {a:266.98,b:273.5,label:'jaate jaate',big:[['Comment '],['karo',AC]]},
];

// ---------- shared pieces ----------
const R0=230;START={x:SC.x,y:SC.y,r:R0*PUP};
const pupil=(x,y,R)=>({x,y,r:R*PUP});
function qmark(x,y,size,t,tin,c=WH){const k=pop(t,tin,.45);if(k<=0)return;ctx.save();ctx.translate(x,y);ctx.scale(k,k);txt('?',0,size*.35,size,{w:700,c,align:'center'});ctx.restore()}
function bubble(s,x,y,t,tin,tout,{size=46,side=1}={}){if(t<tin||t>=tout)return;const k=pop(t,tin,.3)*(1-eio(prog(t,tout-.15,.15)));if(k<=0)return;const f=F(700,size),w=tw(s,f)+56,h=size*1.9;
 ctx.save();ctx.translate(x,y);ctx.scale(k,k);box(-w/2,-h/2,w,h,h/2,{fill:WH,stroke:null});ctx.fillStyle=WH;ctx.beginPath();ctx.moveTo(-side*w*.22,h/2-4);ctx.lineTo(-side*w*.34,h/2+26);ctx.lineTo(-side*w*.06,h/2-4);ctx.fill();txt(s,0,size*.35,size,{c:BG,align:'center'});ctx.restore()}
// a house with a figure on the roof holding an antenna. lock = 0..1 (1 = antenna still, picture locked)
function house(x,y,s,t,{lock=0,tvOn=true,a=1}={}){ctx.save();ctx.globalAlpha*=a;ctx.translate(x,y);ctx.scale(s,s);
 box(-260,-40,520,300,10,{lw:6});ctx.strokeStyle=WH;ctx.lineWidth=6;ctx.lineJoin='round';ctx.beginPath();ctx.moveTo(-300,-40);ctx.lineTo(0,-190);ctx.lineTo(300,-40);ctx.stroke();
 box(120,110,90,150,8,{lw:5});
 const s2=tv(-90,120,210,{lw:5});if(tvOn){if(lock<1){const tt=twos(t);ctx.fillStyle=WH;for(let i=0;i<46;i++){const rx=rnd(i+tt*91),ry=rnd(i*3+tt*57);ctx.globalAlpha=a*(.25+.6*rnd(i+tt));ctx.fillRect(s2.sx-s2.sw*.45+rx*s2.sw*.9,s2.sy-s2.sh*.42+ry*s2.sh*.84,7,4)}ctx.globalAlpha=a}
  if(lock>0)mark(s2.sx,s2.sy,44*lock,{pupil:true})}
 pawn(60,-158,1.25);const wob=lock<1?Math.sin(twos(t)*9)*.32*(1-lock):0;ctx.save();ctx.translate(96,-190);ctx.rotate(wob);line(0,0,0,-170,WH,5);for(let i=0;i<4;i++){const w=54-i*9;line(-w,-70-i*30,w,-70-i*30,WH,5)}ctx.restore();
 ctx.restore();return{x:x+(96+Math.sin(wob)*178)*s,y:y+(-190-Math.cos(wob)*178)*s}}
function strike(x1,y,x2,t,tin,c=WH,lw=7){const u=eo(prog(t,tin,.3));if(u>0)line(x1,y,lerp(x1,x2,u),y,c,lw)}
// Akashvani Bhavan, New Delhi: tall central block with a mast, two long wings
function airBuilding(x,y,k,t){ctx.save();ctx.translate(x,y);ctx.scale(k,k);line(-330,150,330,150,WH,5);box(-80,-150,160,300,6,{lw:5});for(let i=0;i<5;i++)line(-52+i*26,-120,-52+i*26,60,GR,4);box(-30,90,60,60,4,{lw:4});
 [-1,1].forEach(d=>{box(d>0?80:-300,-20,220,170,6,{lw:5});for(let r=0;r<3;r++)for(let c=0;c<6;c++)box((d>0?100:-280)+c*32,2+r*46,18,28,2,{lw:2.5,stroke:GR})});
 line(0,-150,0,-300,WH,5);line(-26,-230,26,-230,WH,4);line(-18,-262,18,-262,WH,4);for(let i=0;i<3;i++){const p=((twos(t)*.55+i/3)%1);ring(0,-300,16+p*120,WH,3,(1-p)*.7)}ctx.restore()}
// NID Ahmedabad: a long modular block raised on columns beside the Sabarmati
function nidBuilding(x,y,k,t){ctx.save();ctx.translate(x,y);ctx.scale(k,k);line(-340,150,340,150,WH,5);box(-300,-70,600,130,4,{lw:5});for(let c=0;c<8;c++){line(-300+c*75,-70,-300+c*75,60,GR,3);box(-282+c*75,-46,40,40,2,{lw:2.5,stroke:GR});box(-282+c*75,6,40,30,2,{lw:2.5,stroke:GR})}
 for(let c=0;c<9;c++)line(-300+c*75,60,-300+c*75,150,WH,5);box(-300,-104,600,34,4,{lw:4});[-380,390].forEach((tx,i)=>{line(tx,150,tx,70,WH,4);circle(tx,40,44,BG);ring(tx,40,44,WH,4);ring(tx+14,30,18,GR,2)});
 ctx.strokeStyle=GR;ctx.lineWidth=3;ctx.beginPath();for(let i=0;i<=40;i++){const wx=-420+i*21,wy=196+Math.sin(i*.9+t*2)*6;i?ctx.lineTo(wx,wy):ctx.moveTo(wx,wy)}ctx.stroke();ctx.restore()}
const MAPL={x:520,y:585,h:520};
const auto=()=>SCENES.forEach((s,i)=>{if(i)cue(s.a-.12,'whoosh',.5)});

// ================= 0 · HOOK =================
S(0,3.18,t=>{mark(SC.x,SC.y,R0,{sep:.012*Math.sin(t*2.4)});qmark(1330,SC.y-40,300,t,2.14,GR)},t=>START);
cue(0.02,'hum',1);cue(2.14,'pop');
S(3.18,4.84,t=>{const x=SC.x-150,y=330,k=pop(t,3.2,.5);ctx.save();ctx.translate(SC.x,830);ctx.scale(1,k);ctx.translate(-SC.x,-830);box(x,y,300,500,8,{lw:6});
 for(let r=0;r<7;r++)for(let c=0;c<4;c++){const on=rnd(r*4+c+twos(t)*.5)>.45;circle(x+48+c*68,y+52+r*66,11,on?WH:DIM)}ctx.restore();
 const u=eo(prog(t,3.95,.3));if(u>0){line(SC.x-230,300,SC.x-230+460*u,300+560*u,GR,12)}},
 t=>({x:SC.x-260,y:800,r:20}));
cue(3.95,'swipe');
S(4.84,7.33,t=>{line(620,720,1300,720,WH,6);pawn(800,716,3.1);const k=pop(t,5.2,.45);ctx.save();ctx.translate(1080,640);ctx.rotate(-.09);ctx.scale(k,k);box(-130,-90,260,180,6,{lw:5,fill:'rgba(244,241,234,.08)'});const m=pop(t,6.38,.5);mark(0,0,56*m,{pupil:true});ctx.restore()},
 t=>t<6.3?{x:1215,y:540,r:13}:{x:1232,y:520,r:13});
cue(5.2,'paper');cue(6.38,'pop');
S(7.33,12.48,t=>{const sep=.5*eio(prog(t,10.52,.9));mark(SC.x,SC.y,210,{sep});chip('aankh',1370,SC.y-30,t,8.7,{size:38});const u=eo(prog(t,10.9,.3));if(u>0)line(1295,SC.y-30,1295+150*u,SC.y-30,WH,6);qmark(1370,SC.y+90,110,t,11.1,GR)},
 t=>pupil(SC.x,SC.y,210));
cue(8.7,'pop');cue(10.52,'split');cue(10.9,'swipe');
S(12.48,15.47,t=>{const u=eio(prog(t,13.3,1.7)),yr=Math.round(lerp(2026,1959,u));txt(String(yr),SC.x,SC.y+85,250,{align:'center'});
 for(let i=0;i<3;i++){const p=((twos(t)*1.6+i/3)%1);ctx.save();ctx.globalAlpha*=(1-p)*(u<1?1:0);ctx.fillStyle=GR;ctx.beginPath();const x=520-p*160-i*10,y=SC.y;ctx.moveTo(x,y);ctx.lineTo(x+46,y-40);ctx.lineTo(x+46,y+40);ctx.fill();ctx.restore()}},
 t=>({x:SC.x+tw('2026',F(700,250))/2+34,y:SC.y+62,r:22}));
for(let i=0;i<14;i++)cue(13.3+i*.12,'tick',.6);cue(15.0,'thud');

// ================= 1 · WORLD BEFORE =================
S(15.47,23.05,t=>{india(MAPL,t,15.5);const dl=proj(...CITY.delhi,MAPL);pin(dl,'Dilli',t,16.93);
 const bx=1270,by=600;const k=pop(t,17.9,.6);if(k>0){if(IMG.air)photo('air',bx,by-20,560,400,t,17.9,{credit:'Akashvani Bhavan, New Delhi · Wikimedia Commons, CC BY-SA'});else{airBuilding(bx,by,.95*k,t);txt('Akashvani Bhavan · All India Radio',bx,by+215,28,{w:600,c:GR,align:'center',a:k})}}
 const u=eo(prog(t,18.3,.6));if(u>0)line(dl.x+18,dl.y,lerp(dl.x+18,bx-330,u),lerp(dl.y,by+60,u),GR,2,1,[4,12]);
 const k2=pop(t,20.6,.5);if(k2>0){ctx.save();ctx.translate(1660,760);ctx.scale(k2,k2);tv(0,0,170,{on:prog(t,21.2,.4),ant:true});ctx.restore()}},
 t=>{const dl=proj(...CITY.delhi,MAPL);if(t<16.93)return{x:dl.x,y:dl.y-150,r:14};if(t<18.6)return{x:dl.x,y:dl.y,r:10};return IMG.air?{x:1270-300,y:600-240,r:13}:{x:1270,y:600-300*.95,r:13}});
cue(15.5,'draw');cue(16.93,'ping');cue(17.9,'pop');cue(18.6,'radio');cue(20.6,'pop');cue(21.2,'tvon');
S(23.05,29.63,t=>{const x0=600,dx=120,y=440;'SMTWTFS'.split('').forEach((d,i)=>{const k=pop(t,23.05+i*.03,.35);const lit=(i===2&&t>23.5)||(i===5&&t>23.9);if(lit)circle(x0+i*dx,y,30*k,WH);else ring(x0+i*dx,y,30*k,GR,4);txt(d,x0+i*dx,y+78,26,{w:600,c:GR,align:'center',a:k})});
 chip('1 ghanta',SC.x,610,t,24.16,{size:36});
 if(t<26.8){chip('serial',800,730,t,25.16,{mark:'x',size:34,c:GR});chip('cricket',1120,730,t,25.8,{mark:'x',size:34,c:GR})}
 else{chip('school',790,730,t,26.89,{mark:'v',size:34});chip('kisaan',1130,730,t,27.9,{mark:'v',size:34})}},
 t=>t<23.9?{x:600+2*120,y:440,r:t>23.45?30:16}:t<24.16?{x:600+5*120,y:440,r:30}:{x:SC.x-150,y:610,r:14});
cue(23.5,'ping');cue(23.9,'ping',1.1);cue(24.16,'pop');cue(25.3,'swipe',.7);cue(25.95,'swipe',.7);cue(26.89,'pop');cue(27.9,'pop');
S(29.63,34.14,t=>{const k=pop(t,29.65,.5);ctx.save();ctx.translate(760,590);ctx.scale(k,k);box(-230,-150,460,300,20,{lw:6});ring(-90,10,90,WH,5);for(let i=0;i<5;i++)ring(-90,10,14+i*16,GR,2);line(60,-80,190,-80,WH,5);const d=60+65+60*Math.sin(twos(t)*1.3);line(d,-100,d,-60,WH,6);circle(90,60,22,WH);circle(160,60,22,GR);line(150,-150,230,-290,WH,5);ctx.restore();
 const k2=pop(t,30.3,.5);ctx.save();ctx.translate(1230,672);ctx.scale(k2,k2);tv(0,0,190);ctx.restore();chip('naam ?',1500,610,t,31.98,{size:34});chip('chehra ?',1500,700,t,33.0,{size:34})},
 t=>({x:1230,y:570,r:14}));
cue(29.65,'thud',.7);cue(30.3,'pop');cue(31.98,'pop');cue(33.0,'pop');

// ================= 3 · HUMAN MOMENT (forward trigger) =================
let TIP={x:0,y:0};
S(34.14,46.13,t=>{const lock=eo(prog(t,44.9,.35));const g=pop(t,34.2,.6);ctx.save();ctx.translate(SC.x,860);ctx.scale(g,g);ctx.translate(-SC.x,-860);TIP=house(SC.x,600,1,t,{lock,tvOn:t>35.6});ctx.restore();
 bubble('Aaya?',1330,400,t,41.02,41.7,{side:1});bubble('Nahi aaya!',560,520,t,41.73,42.7,{side:-1});bubble('Ab?',1330,400,t,42.72,43.28,{side:1});bubble('Thoda aur!',560,520,t,43.31,44.1,{side:-1});bubble('Bas bas bas!',560,520,t,44.12,45.0,{side:-1});bubble('Hilna mat!',560,520,t,45.0,46.0,{side:-1})},
 t=>({x:TIP.x||1056,y:(TIP.y||232)-22,r:13}));
cue(34.2,'thud',.6);cue(35.6,'static',1);cue(39.65,'creak');cue(41.02,'blip');cue(41.73,'blip',.9);cue(42.72,'blip');cue(43.31,'blip',.9);cue(44.12,'blip');cue(44.9,'lock');
S(46.13,50.91,t=>{for(let i=0;i<5;i++){const k=pop(t,46.15+i*.12,.45);if(k<=0)continue;ctx.save();ctx.translate(360+i*300,690);ctx.scale(k,k);house(0,0,.42,t+i*.37,{lock:0});ctx.restore()}chip('yaad rakhna',SC.x,370,t,48.12,{size:38})},
 t=>({x:SC.x-170,y:370,r:14}));
for(let i=0;i<5;i++)cue(46.15+i*.12,'pop',.6);cue(48.12,'ping');

// ================= 2 · ORIGIN =================
S(50.91,53.22,t=>{rise('1976',SC.x,SC.y+95,280,t,50.95,53.3,{align:'center'})},t=>({x:SC.x+tw('1976',F(700,280))/2+36,y:SC.y+70,r:24}));
cue(50.95,'thud');
S(53.22,56.52,t=>{const u=eio(prog(t,54.3,1.0)),d=lerp(60,330,u);ctx.save();ctx.translate(SC.x-d-120,590);ctx.scale(.62,.62);box(-230,-150,460,300,20,{lw:8});ring(-90,10,90,WH,7);line(60,-80,190,-80,WH,7);circle(90,60,22,WH);ctx.restore();ctx.save();ctx.translate(SC.x+d+90,600);tv(0,0,250,{ant:true});ctx.restore();
 line(SC.x,330,SC.x,850,GR,4,u,[6,16]);txt('radio',SC.x-d-120,760,30,{w:600,c:GR,align:'center'});txt('TV',SC.x+d+90,760,30,{w:600,c:GR,align:'center'})},
 t=>({x:SC.x,y:316,r:15}));
cue(54.3,'split');
S(56.52,59.0,t=>{rise([['Door',WH],['darshan',WH]],SC.x,SC.y+50,170,t,57.7,59.1,{align:'center'});txt('door = far  ·  darshan = dekhna',SC.x,SC.y+150,32,{w:400,c:GR,align:'center',a:eo(prog(t,58.0,.4))});txt('naya naam',SC.x,SC.y-140,34,{w:500,c:GR,align:'center',a:eo(prog(t,56.55,.3))})},
 t=>({x:SC.x+tw('Doordarshan',F(700,170))/2+30,y:SC.y+34,r:18}));
cue(57.76,'thud');
S(59.0,60.45,t=>{const k=pop(t,59.02,.4);box(SC.x-150*k,SC.y-150*k,300*k,300*k,24,{stroke:GR,lw:5,dash:[14,16]});txt('nishaan?',SC.x,SC.y+215,34,{w:500,c:GR,align:'center',a:k})},
 t=>({x:SC.x,y:SC.y+12*Math.abs(Math.sin(t*5)),r:22}));
cue(59.02,'knock');
const G11=(()=>{const a=[];for(let r=0;r<3;r++)for(let c=0;c<7;c++)a.push({x:SC.x+(c-3)*140,y:480+r*150});return a})(),ME=10;
S(60.45,63.2,t=>{india(MAPL,t,60.2);const dl=proj(...CITY.delhi,MAPL),ah=proj(...CITY.ahd,MAPL);pin(dl,'Dilli',t,60.45,{c:GR});const u=eio(prog(t,60.7,1.2));route(dl,ah,u);pin(ah,'Ahmedabad',t,61.9,{side:-1});
 const k=pop(t,61.9,.6);if(k>0){nidBuilding(1280,590,.9*k,t);txt('National Institute of Design · Ahmedabad',1280,590+230,28,{w:600,c:GR,align:'center',a:k})}},
 t=>{const dl=proj(...CITY.delhi,MAPL),ah=proj(...CITY.ahd,MAPL),u=eio(prog(t,60.7,1.2));const q=arcPt(dl,ah,u);return{x:q.x,y:q.y,r:10}});
cue(60.7,'send');cue(61.9,'ping');cue(61.95,'pop');
S(63.2,66.62,t=>{const dim=1-.75*eio(prog(t,64.5,.5));G11.forEach((g,i)=>{const k=pop(t,63.25+i*.03,.4);pawn(g.x,g.y+46,1.5*k,WH,i===ME?1:dim)});
 label('Devashis Bhattacharyya','student, NID',t,64.86,66.7)},
 t=>t<64.86?{x:G11[ME].x,y:G11[ME].y-70,r:12}:labelStop('Devashis Bhattacharyya','student, NID'));
for(let i=0;i<8;i++)cue(63.25+i*.08,'pop',.4);cue(64.86,'ping');
S(66.62,68.0,t=>{rise('problem',SC.x,SC.y+70,220,t,66.66,68.1,{align:'center'})},t=>({x:SC.x+tw('problem',F(700,220))/2+30,y:SC.y+50,r:20}));
cue(66.66,'thud');
const TX=[620,960,1300];
S(68.0,76.02,t=>{const tin=[71.49,72.3,73.23];TX.forEach((x,i)=>{const k=pop(t,tin[i],.45);if(k<=0)return;ctx.save();ctx.translate(x,540);ctx.scale(k,k);box(-120,-120,240,240,22,{lw:5});
  if(i===0){for(let p=0;p<6;p++){const a=p/6*6.283+twos(t)*.3;circle(Math.cos(a)*46,Math.sin(a)*46,26,WH)}circle(0,0,22,BG);circle(0,0,14,WH)}
  if(i===1){box(-62,-62,124,124,18,{fill:WH,stroke:null});box(-62,-62,62,124,0,{fill:GR,stroke:null})}
  if(i===2)txt('A',0,58,170,{align:'center'});ctx.restore()});
 if(t<71.3){const n=5;for(let i=0;i<n;i++){const k=pop(t,68.1+i*.22,.4),x=SC.x+(i-2)*230;ring(x,540,70*k,GR,4);txt(['+','?','!','×','='][i],x,572,90,{align:'center',c:i%2?WH:GR,a:k*(1-eio(prog(t,71.0,.3)))})}}
 TX.forEach((x,i)=>{chip('shubh',x,740,t,74.15+i*.08,{mark:'v',size:28});chip('kuch aur',x,812,t,74.97+i*.08,{mark:'x',size:28,c:GR})})},
 t=>t<71.49?{x:SC.x,y:400,r:14}:t<72.3?{x:TX[0],y:384,r:14}:t<73.23?{x:TX[1],y:384,r:14}:{x:TX[2],y:384,r:14});
cue(71.49,'pop');cue(72.3,'pop');cue(73.23,'pop');cue(74.15,'ping');cue(74.97,'swipe');
// the drawing: the bindu is the pen, then the pupil
const M13=t=>{const a=eio(prog(t,83.3,.7)),b=eio(prog(t,86.7,.7));return{x:lerp(lerp(SC.x,560,a),SC.x-58,b),y:lerp(lerp(SC.y,575,a),SC.y+10,b),R:lerp(lerp(250,190,a),150,b)}};
const MAPR={x:1270,y:585,h:500};
S(76.02,90.99,t=>{const m=M13(t),p1=eio(prog(t,78.3,1.2)),p2=eio(prog(t,79.78,1.0)),bl=t>82.36&&t<82.8?Math.abs(Math.cos((t-82.36)/.44*Math.PI)):1,away=t>83.9&&t<86.75;
 if(t<78.3)txt('do curve',SC.x,SC.y+30,90,{w:300,c:DIM,align:'center',a:1-prog(t,78.0,.3)});
 mark(m.x,m.y,m.R,{p1,p2,sy:.12+.88*bl,pupil:away});
 if(t>83.3&&t<86.9){const o=1-eio(prog(t,86.6,.3));ctx.save();ctx.globalAlpha*=o;india(MAPR,t,83.35);const so=proj(...CITY.south,MAPR),ne=proj(...CITY.ne,MAPR);pin(so,'dakshin',t,84.2,{side:-1});pin(ne,'north-east',t,85.3,{side:-1});route(so,ne,eio(prog(t,84.5,.8)),-.12);
  mark(so.x+70,so.y+8,40*pop(t,84.3,.4),{pupil:true});mark(ne.x+70,ne.y-36,40*pop(t,85.4,.4),{pupil:true});txt('ek hi matlab',MAPR.x,MAPR.y+290,32,{w:500,c:GR,align:'center',a:eo(prog(t,85.9,.3))});ctx.restore()}
 if(t>86.7){const k=eo(prog(t,86.7,.6));ctx.save();ctx.globalAlpha*=k;tv(SC.x,SC.y+10,640,{ant:true});ctx.restore();chip('dekhna',1480,470,t,87.88,{size:36});chip('aankh',1480,570,t,90.01,{size:36})}},
 t=>{const m=M13(t);if(t<78.3){const q=penAt(m.x,m.y,m.R,0,0);return{x:q.x,y:q.y,r:13}}
  if(t<79.6){const q=penAt(m.x,m.y,m.R,0,eio(prog(t,78.3,1.2)));return{x:q.x,y:q.y,r:13}}
  if(t<80.85){const q=penAt(m.x,m.y,m.R,1,eio(prog(t,79.78,1.0)));return{x:q.x,y:q.y,r:13}}
  if(t>83.9&&t<86.75){const so=proj(...CITY.south,MAPR),ne=proj(...CITY.ne,MAPR);if(t<84.5)return{x:so.x,y:so.y,r:10};const q=arcPt(so,ne,eio(prog(t,84.5,.8)),-.12);return{x:q.x,y:q.y,r:10}}
  return pupil(m.x,m.y,m.R)});
cue(78.3,'draw');cue(79.78,'draw');cue(80.85,'thud',.8);cue(82.36,'blink');cue(83.35,'draw',.6);cue(84.2,'ping');cue(84.5,'send',.7);cue(85.3,'ping');cue(86.7,'whoosh');cue(87.88,'pop');cue(90.01,'ping');

// ================= STACKED REVEALS =================
const ML={x:560,y:575,R:220},RX=1290,MAP3={x:1290,y:690,h:370};const AWAY=t=>t>105.2&&t<110.69;
const big=(s,t,tin,tout,y=430)=>rise(s,RX,y,64,t,tin,tout,{align:'center'});
const GLY=(i,x,y,s)=>{const k=i%7;ctx.save();ctx.translate(x,y);ctx.strokeStyle=GR;ctx.fillStyle=GR;ctx.lineWidth=3;ctx.beginPath();
 if(k===0)ctx.arc(0,0,s,0,7);else if(k===1)ctx.rect(-s,-s,2*s,2*s);else if(k===2){ctx.moveTo(0,-s);ctx.lineTo(s,s);ctx.lineTo(-s,s);ctx.closePath()}else if(k===3){ctx.moveTo(-s,-s);ctx.lineTo(s,s);ctx.moveTo(s,-s);ctx.lineTo(-s,s)}else if(k===4){ctx.arc(0,0,s,0,3.14);ctx.moveTo(-s,-s*.6);ctx.lineTo(s,-s*.6)}else if(k===5){for(let j=-1;j<2;j++){ctx.moveTo(-s,j*s*.7);ctx.lineTo(s,j*s*.7)}}else{ctx.arc(-s*.4,0,s*.6,0,7);ctx.moveTo(s,0);ctx.arc(s*.4,0,s*.6,0,7)}ctx.stroke();ctx.restore()};
S(90.99,114.36,t=>{const rot2=t>102.04&&t<104.2?Math.PI*(1-eio(prog(t,102.1,.9))+eio(prog(t,103.5,.6))):Math.PI;
 mark(ML.x,ML.y,ML.R,{rot2,pupil:AWAY(t)});if(t>100.14&&t<104.2){ctx.save();ctx.globalAlpha*=.0;ctx.restore();ring(ML.x,ML.y,ML.R+30,GR,3,.6*eo(prog(t,100.2,.4))*(1-prog(t,103.9,.3)))}
 // 1
 if(t>=93.23&&t<99.1){txt('1',RX-250,455,150,{w:700,c:DIM,align:'center',a:eo(prog(t,93.23,.3))});big([['0 ',WH],['akshar',WH]],t,94.03,99.1);chip('Hindi',RX-110,560,t,95.95,{mark:'x',size:32,c:GR});chip('English',RX+120,560,t,96.5,{mark:'x',size:32,c:GR});chip('sabka',RX,660,t,97.52,{mark:'v',size:38})}
 // 2
 if(t>=99.21&&t<104.25){txt('2',RX-250,455,150,{w:700,c:DIM,align:'center',a:eo(prog(t,99.21,.3))});big('ek hi curve',t,100.14,104.25);txt('do baar',RX,520,44,{w:300,c:GR,align:'center',a:eo(prog(t,100.9,.3))});
  const u=eio(prog(t,102.1,.9))-eio(prog(t,103.5,.6));ctx.save();ctx.translate(RX,690);ctx.strokeStyle=WH;ctx.lineWidth=5;ctx.lineCap='round';ctx.beginPath();ctx.arc(0,0,70,-Math.PI*.9,-Math.PI*.9+u*Math.PI);ctx.stroke();ctx.restore();txt('180°',RX,704,36,{w:600,align:'center',c:GR})}
 // 3
 if(t>=104.35&&t<110.6){txt('3',RX-250,455,150,{w:700,c:DIM,align:'center',a:eo(prog(t,104.35,.3))});big([['14 ',WH],['design',WH]],t,105.29,110.6);
  if(t<108.5){const o=1-eio(prog(t,108.2,.3));ctx.save();ctx.globalAlpha*=o;india(MAP3,t,105.0);const ah=proj(...CITY.ahd,MAP3),dl=proj(...CITY.delhi,MAP3);pin(ah,'NID',t,105.3,{side:-1,size:24});pin(dl,'Dilli',t,107.6,{size:24});route(ah,dl,eio(prog(t,105.7,1.6)),-.3);
   for(let i=0;i<14;i++){const u=eio(prog(t,105.7+i*.07,1.5));if(u<=0)continue;const q=u<1?arcPt(ah,dl,u,-.3):{x:dl.x+60+(i%7)*26,y:dl.y-70+Math.floor(i/7)*26};box(q.x-9,q.y-9,18,18,3,{fill:i===9?WH:GR,stroke:null})}ctx.restore()}
  else{photo('indira',RX-150,655,272,340,t,108.61,{credit:'Photo: Wikimedia Commons, CC0',tout:110.62});const k=pop(t,109.0,.45);ctx.save();ctx.translate(RX+170,655);ctx.scale(k,k);box(-110,-110,220,220,20,{lw:4});mark(0,0,84,{pupil:true});ctx.restore()}
  label('Indira Gandhi','ne chuna (kehte hain)',t,108.75,110.6,{x:RX,y:912})}
 // 4
 if(t>=110.69){big([['poore desh ka ',WH],['chehra',WH]],t,112.44,114.5,410);const k=pop(t,110.7,.5);ctx.save();ctx.translate(RX,690);ctx.scale(k,k);const s=tv(0,0,360,{ant:true});mark(s.sx,s.sy,70*pop(t,112.44,.5),{pupil:true});ctx.restore()}},
 t=>{if(!AWAY(t))return pupil(ML.x,ML.y,ML.R);const ah=proj(...CITY.ahd,MAP3),dl=proj(...CITY.delhi,MAP3);if(t<108.6){const q=arcPt(ah,dl,eio(prog(t,105.7,1.5)),-.3);return{x:q.x,y:q.y,r:9}}return labelStop('Indira Gandhi','ne chuna (kehte hain)',{x:RX,y:912})});
cue(105.7,'send');cue(107.6,'ping');cue(108.61,'paper');cue(93.23,'ping');cue(94.03,'thud',.6);cue(95.95,'swipe',.7);cue(96.5,'swipe',.7);cue(97.52,'pop');cue(99.21,'ping');cue(100.14,'thud',.6);cue(102.1,'turn');cue(103.5,'turn',.7);cue(104.35,'ping');cue(105.29,'thud',.6);
for(let i=0;i<14;i++)cue(107.2+i*.07,'tick',.5);cue(108.61,'stamp');cue(110.7,'pop');cue(112.44,'stamp');

// ================= ORIGIN 2 · it learns to move =================
S(114.36,120.12,t=>{const s=tv(SC.x,SC.y+10,640,{ant:true});const rot=t>116.59?(t-116.59)*2.4:0;mark(s.sx,s.sy,120,{rot});chip('computer graphics: 0',1500,430,t,117.9,{size:30,c:GR})},
 t=>pupil(SC.x-58,SC.y+10,120));
cue(116.59,'spin');cue(117.9,'pop');
const STEP=t=>Math.max(0,Math.floor((t-124.77)*5));
S(120.12,129.24,t=>{const cx=820;const k=pop(t,120.2,.5);ctx.save();ctx.translate(cx,360);ctx.scale(k,k);box(-120,-70,240,140,16,{lw:6});circle(0,96,36,BG);ring(0,96,36,WH,6);ring(0,96,18,GR,3);line(-190,-110,-190,470,GR,5);line(190,-110,190,470,GR,5);line(-190,-110,190,-110,GR,5);ctx.restore();
 const n=STEP(t),fl=t>124.77?1-prog(t,124.77+n/5,.12):0;if(fl>0)ring(cx,456,46+fl*10,WH,5,fl);
 const sk=pop(t,121.6,.5);ctx.save();ctx.translate(cx,700);ctx.scale(sk,sk);for(let i=2;i>=0;i--)box(-170+i*8,-110+i*8,340,220,8,{lw:4,stroke:i?GR:WH,fill:BG});mark(0,0,78,{rot:-n*.26});ctx.restore();
 const fx=1300;for(let i=0;i<6;i++){const y=350+i*84;box(fx-70,y-36,140,72,6,{lw:3,stroke:GR});circle(fx-58,y-24,4,GR);circle(fx-58,y+24,4,GR);circle(fx+58,y-24,4,GR);circle(fx+58,y+24,4,GR);if(n>i){const kk=pop(t,124.77+(i+.0)/5,.2);mark(fx,y,24*kk,{rot:-(i+1)*.26,pupil:true})}}
 if(t>124.77)txt('frame '+String(Math.min(n+1,24)).padStart(2,'0'),fx+110,SC.y+12,40,{w:600,c:GR});
 label('R L Mistry','NID',t,120.3,124.6)},
 t=>t<124.7&&t>120.3?labelStop('R L Mistry','NID'):pupil(820,700,78));
cue(120.2,'pop');cue(121.6,'paper');for(let i=0;i<21;i++)cue(124.77+i/5,'shutter',.8);
const WAVE=(x,t)=>Math.sin(x*.016+t*3)*50*Math.sin(x*.004+t*.7)+Math.sin(x*.045-t*5)*16;
S(129.24,134.92,t=>{photo('ravi',520,570,340,425,t,129.3,{credit:'Photo: Markgoff2972, CC BY-SA 4.0'});for(let i=0;i<42;i++){const x=780+i*20,h=Math.abs(WAVE(x,twos(t)))+8,k=eo(prog(t,129.5+i*.01,.3));line(x,SC.y-h*k,x,SC.y+h*k,i%2?WH:GR,6)}
 if(t<131.3)label('Pandit Ravi Shankar','dhun',t,129.5,131.3,{x:1190});else label('Ustad Ali Ahmed Hussain Khan','shehnai',t,131.4,135,{x:1190})},
 t=>{const x=lerp(790,1590,prog(t,129.5,5.4));return{x,y:SC.y-Math.abs(WAVE(x,twos(t)))-34,r:14}});
cue(129.3,'paper');cue(129.5,'drone',1);

// ================= 4 · JOURNEY =================
S(134.92,141.4,t=>{const s=tv(SC.x,SC.y+10,660,{ant:true,on:1});const u=eio(prog(t,137.2,2.2));mark(s.sx,s.sy,125,{rot:(1-u)*7,sep:(1-u)*.5,a:eo(prog(t,135.0,.5))});chip('on air',1510,420,t,137.17,{size:34});chip('black & white',1530,510,t,140.01,{size:30,c:GR})},
 t=>pupil(SC.x-59,SC.y+10,125));
cue(135.0,'tvon');cue(137.2,'spin',1.2);cue(139.4,'lock');cue(140.01,'pop');
const CONF=Array.from({length:70},(_, i)=>({a:rnd(i)*6.283,v:190+rnd(i+9)*300,s:6+rnd(i+5)*12,c:COL[i%4]}));
S(141.4,146.1,t=>{const s=tv(SC.x,SC.y+10,660,{ant:true,on:1});const k=eo(prog(t,144.0,.5));
 if(k<1)mark(s.sx,s.sy,125,{rot:Math.sin(t)*.05});
 if(k>0){mark(s.sx,s.sy,125,{rot:Math.sin(t)*.05,c:COL[3],c2:COL[2],a:k});
  CONF.forEach(c=>{const p=prog(t,144.0,1.8);if(p<=0||p>=1)return;const d=c.v*eo(p);circle(s.sx+Math.cos(c.a)*d,s.sy+Math.sin(c.a)*d*.62,c.s*(1-p),c.c)})}
 chip('1982 · Asian Games',1500,420,t,142.81,{size:30})},
 t=>pupil(SC.x-59,SC.y+10,125));
cue(141.45,'thud',.7);cue(144.0,'bloom');
const cmark=(x,y,R,rot=0)=>mark(x,y,R,{rot,c:COL[3],c2:COL[2]});
S(146.1,149.59,t=>{const s=tv(600,SC.y+20,440,{ant:true,on:1});cmark(s.sx,s.sy,84,Math.sin(t)*.05);rise('Hum Log',900,470,84,t,146.1,149.7);rise('Chitrahaar',900,600,84,t,147.12,149.7);rise('Rangoli',900,730,84,t,147.99,149.7);txt('Sunday subah',900+tw('Rangoli',F(700,84))+26,726,32,{w:400,c:GR,a:eo(prog(t,148.4,.3))})},
 t=>pupil(600-40,SC.y+20,84));
cue(146.1,'thud',.7);cue(147.12,'thud',.7);cue(147.99,'thud',.7);
const PEEP=Array.from({length:34},(_,i)=>({x:230+rnd(i)*1000,d:rnd(i+3)*.9,c:WH}));
S(149.59,153.05,t=>{line(160,800,1760,800,WH,5);for(let i=0;i<9;i++)line(220+i*130,830,290+i*130,830,GR,4);
 box(1400,560,300,240,8,{lw:6});ctx.strokeStyle=WH;ctx.lineWidth=6;ctx.beginPath();ctx.moveTo(1370,560);ctx.lineTo(1550,450);ctx.lineTo(1730,560);ctx.stroke();box(1440,610,120,90,8,{lw:4,fill:`rgba(244,241,234,${.25+.15*Math.sin(twos(t)*20)})`});box(1610,660,60,140,6,{lw:4});
 PEEP.forEach(p=>{const u=eio(prog(t,150.3+p.d,1.3)),x=lerp(p.x,1640,u);pawn(x,798,1.15*(1-.6*u),WH,1-ei(u))});
 txt('sadkein khaali',700,640,54,{w:300,c:GR,align:'center',a:eo(prog(t,152.0,.4))})},
 t=>({x:1500,y:655,r:12}));
cue(150.3,'steps',1);cue(152.2,'door');
S(153.05,156.8,t=>{box(SC.x-470,330,940,500,16,{lw:6});const s=tv(SC.x-320,560,220,{on:1,lw:5});cmark(s.sx,s.sy,44);
 for(let i=0;i<32;i++){const c=i%8,r=Math.floor(i/8),k=pop(t,153.1+i*.075,.35);pawn(SC.x-110+c*68+(r%2)*20,560+r*72,1.2*k,i%5===2?GR:WH)}
 chip('1 screen',SC.x+40,400,t,153.05,{size:30});chip('1 time',SC.x+250,400,t,153.97,{size:30})},
 t=>pupil(SC.x-320-20,560,44));
for(let i=0;i<32;i+=2)cue(153.1+i*.075,'pop',.35);
S(156.8,160.18,t=>{const j=t>158.3?Math.round(Math.sin(twos(t)*40))*3:0;const x=SC.x-400+j,y=320;box(x,y,800,480,22,{lw:6});const bars=[WH,COL[3],COL[2],COL[0],COL[1],GR,DIM];
 bars.forEach((c,i)=>{const k=eo(prog(t,156.85+i*.05,.3));ctx.fillStyle=c;for(let r=0;r<Math.floor(15*k);r++)for(let q=0;q<4;q++){ctx.beginPath();ctx.arc(x+62+i*106+q*24,y+50+r*27,8,0,7);ctx.fill()}});
 const k=pop(t,158.33,.3);if(k>0){ctx.save();ctx.translate(SC.x+j,SC.y);ctx.scale(k,k);box(-330,-52,660,104,10,{fill:BG,stroke:WH,lw:4});txt('RUKAVAT KE LIYE KHED HAI',0,15,40,{w:700,align:'center'});ctx.restore()}},
 t=>({x:SC.x+440,y:830,r:14}));
cue(156.85,'static',.8);cue(158.33,'tone',1);
// cable: the grid doubles, then turns into a crowd
const GC={cols:45,rows:20,cell:27},GX=SC.x-GC.cols*GC.cell/2,GY=300;
const cellXY=i=>({x:GX+(i%GC.cols+.5)*GC.cell,y:GY+(Math.floor(i/GC.cols)+.5)*GC.cell});
const ORD=Array.from({length:900},(_,i)=>i).sort((a,b)=>rnd(a+1)-rnd(b+1));ORD.splice(ORD.indexOf(0),1);ORD.unshift(0);
const GT=n=>161.53+n*.3,EYE=cellXY(500);
S(160.18,171.06,t=>{let n=0;while(n<10&&t>=GT(n+1))n++;let cnt=t<161.53?1:Math.min(900,2**(n+1));if(t>=164.42)cnt=900;const B=t>166.4,noise=eo(prog(t,166.4,.6));
 for(let j=1;j<cnt;j++){const i=ORD[j],p=cellXY(i);if(B&&i===500)continue;if(!B){ctx.fillStyle=WH;ctx.beginPath();ctx.arc(p.x,p.y,8,0,7);ctx.fill();continue}
  const tt=twos(t),f=rnd(i+tt*13),s=7+6*rnd(i*2+tt),c=f>.72?COL[i%4]:f>.3?WH:GR;ctx.fillStyle=c;const jx=(rnd(i+tt*7)-.5)*10*noise,jy=(rnd(i*5+tt*3)-.5)*10*noise;ctx.beginPath();
  if(i%3===0)ctx.rect(p.x-s+jx,p.y-s+jy,2*s,2*s);else if(i%3===1){ctx.moveTo(p.x+jx,p.y-s+jy);ctx.lineTo(p.x+s+jx,p.y+s+jy);ctx.lineTo(p.x-s+jx,p.y+s+jy)}else ctx.arc(p.x+jx,p.y+jy,s,0,7);ctx.fill()}
 if(!B){ctx.fillStyle=BG;rr(SC.x-170,SC.y-70,340,140,16);ctx.fill();txt(t>=164.42?'900+':String(cnt),SC.x,SC.y+30,84,{align:'center'})}
 else{const lost=eio(prog(t,169.16,1.2));circle(EYE.x,EYE.y,lerp(64,0,lost),BG);mark(EYE.x,EYE.y,lerp(46,15,lost),{a:1-.55*lost});if(lost<.2)ring(EYE.x,EYE.y,70,WH,3,eo(prog(t,167.56,.3))*(1-lost*5))}},
 t=>{if(t<166.4){const p=cellXY(0);return{x:p.x,y:p.y,r:9}}const lost=eio(prog(t,169.16,1.2));return{x:EYE.x,y:EYE.y,r:lerp(46,15,lost)*PUP}});
for(let n=1;n<=10;n++)cue(GT(n),'click',.5+n*.05);cue(164.42,'thud');cue(166.4,'static',1.2);cue(169.16,'fall');

// ================= 5 · WHY IT WORKS =================
const beat=t=>{const p=(t*1.15)%1;return 1+.06*Math.max(0,Math.sin(p*Math.PI*2)*Math.exp(-p*3))+.04*Math.max(0,Math.sin((p-.28)*Math.PI*2)*Math.exp(-(p-.28)*4)*(p>.28))};
S(171.06,175.18,t=>{const R=lerp(15,200,eo(prog(t,171.1,.9)))*beat(t);mark(SC.x,SC.y,R);for(let i=0;i<2;i++){const p=((t*1.15+i*.5)%1);ring(SC.x,SC.y,R*1.2+p*160,WH,3,(1-p)*.35*prog(t,172,.5))}},
 t=>pupil(SC.x,SC.y,lerp(15,200,eo(prog(t,171.1,.9)))*beat(t)));
cue(171.1,'rise');for(let i=0;i<4;i++)cue(172+i*.87,'heart',.9);
S(175.18,182.33,t=>{mark(520,580,150);for(let i=0;i<10;i++){const k=pop(t,178.71+i*.3,.35),x=860+(i%5)*150,y=470+Math.floor(i/5)*130;mark(x,y,44*k,{pupil:true,a:.35+.065*i})}
 const u=eo(prog(t,178.71,3.3));box(860-44,740,690,26,13,{stroke:GR,lw:3});box(860-44,740,690*u,26,13,{fill:WH,stroke:null,a:u>0?1:0});txt('pasand',860-44,815,30,{w:600,c:GR});txt(Math.round(u*100)+'%',860-44+690,815,30,{w:600,align:'right'})},
 t=>pupil(520,580,150));
for(let i=0;i<10;i++)cue(178.71+i*.3,'blip',.5+i*.04);
function face(x,y,r,m){ring(x,y,r,WH,6);circle(x-r*.34,y-r*.2,r*.09,WH);circle(x+r*.34,y-r*.2,r*.09,WH);ctx.strokeStyle=WH;ctx.lineWidth=6;ctx.lineCap='round';ctx.beginPath();ctx.moveTo(x-r*.42,y+r*.32);ctx.quadraticCurveTo(x,y+r*.32+m*r*.5,x+r*.42,y+r*.32);ctx.stroke()}
S(182.33,186.76,t=>{const u=eio(prog(t,185.0,.7)),day=Math.round(lerp(1,10,u));face(SC.x-210,SC.y+10,150,lerp(-.35,1,u));txt('din',SC.x+110,SC.y-20,50,{w:300,c:GR});txt(String(day),SC.x+110,SC.y+150,190,{});
 for(let i=0;i<3;i++){const p=((t*.6+i/3)%1),x=SC.x+520+Math.sin(p*6+i)*24,y=SC.y+150-p*330;ctx.save();ctx.globalAlpha*=(1-p);circle(x,y,15,WH);line(x+13,y,x+13,y-58,WH,5);line(x+13,y-58,x+40,y-46,WH,5);ctx.restore()}},
 t=>({x:SC.x-210,y:SC.y-190,r:14}));
cue(182.4,'note');cue(184.11,'note',.8);cue(185.18,'ping');
S(186.76,193.29,t=>{const u=ei(prog(t,188.6,4.2)),n=Math.round(lerp(1,3650,u)),tt=twos(t),flip=Math.floor(tt*lerp(2,7.5,prog(t,188.6,3.5)))%2;
 if(flip)circle(SC.x-330,SC.y,150,WH);else ring(SC.x-330,SC.y,150,WH,6);mark(SC.x-330,SC.y,80,{c:flip?BG:WH,pupil:false});
 txt(t<188.6?'kitni baar?':(flip?'subah':'shaam'),SC.x+60,SC.y-70,50,{w:300,c:GR});txt(n.toLocaleString('en-IN')+(u>=1?'+':''),SC.x+60,SC.y+110,170,{});txt('baar',SC.x+60,SC.y+180,44,{w:300,c:GR,a:prog(t,188.6,.3)})},
 t=>pupil(SC.x-330,SC.y,80));
for(let i=0;i<26;i++)cue(188.82+i*.16,'tick',.45);
S(193.29,197.55,t=>{mark(SC.x,SC.y,180,{rot:Math.sin(t*.8)*.04});chip('bas wahan thi',SC.x,860,t,194.81,{size:34})},t=>pupil(SC.x,SC.y,180));
cue(194.81,'ping');

// ================= 6 · RE-HOOK + TWIST =================
S(197.55,200.15,t=>{mark(SC.x,SC.y,R0,{sep:.012*Math.sin(t*2.4)});qmark(1330,SC.y-40,300,t,197.7,GR);const y=lerp(300,830,(t*.5)%1);line(SC.x-300,y,SC.x+300,y,GR,2,.5)},t=>START);
cue(197.6,'rise');cue(197.7,'pop');
S(200.15,206.07,t=>{mark(SC.x,SC.y-20,190);chip('aankh',1380,SC.y-20,t,202.96,{size:40});strike(1300,SC.y-20,1460,t,204.6);label('Vikas Satwalekar','teacher, NID',t,200.3,206.1)},
 t=>t<202.8?labelStop('Vikas Satwalekar','teacher, NID'):pupil(SC.x,SC.y-20,190));
cue(200.3,'ping');cue(202.96,'pop');cue(204.6,'swipe');
S(206.07,212.91,t=>{const sep=.55*eio(prog(t,206.1,.9));mark(SC.x,SC.y,190,{sep});chip('curve 1',SC.x-470,SC.y-150,t,206.6,{size:30,c:GR});chip('curve 2',SC.x+470,SC.y+150,t,206.9,{size:30,c:GR})},
 t=>pupil(SC.x,SC.y,190));
cue(206.1,'split');
S(212.91,217.84,t=>{mark(SC.x+140,SC.y-30,160,{sep:.55});const u=eio(prog(t,214.91,1.0));ctx.save();ctx.globalAlpha*=u;ctx.strokeStyle=WH;ctx.lineWidth=5;ctx.setLineDash([12,14]);ctx.lineCap='round';const cx=SC.x+140,cy=SC.y-30,k=.9+.1*u;ctx.beginPath();ctx.moveTo(cx-380*k,cy);ctx.quadraticCurveTo(cx,cy-330*k,cx+380*k,cy);ctx.quadraticCurveTo(cx,cy+330*k,cx-380*k,cy);ctx.stroke();ctx.restore();
 pawn(500,820,3.2);for(let i=0;i<3;i++)circle(560+i*46,610-i*52,8+i*5,WH,pop(t,216.45+i*.12,.3))},
 t=>pupil(SC.x+140,SC.y-30,160));
cue(214.91,'draw');for(let i=0;i<3;i++)cue(216.45+i*.12,'pop',.5);

// ================= 7 · LESSON =================
S(217.84,221.1,t=>{rise('Keep it',SC.x,SC.y-10,190,t,219.76,221.2,{align:'center'});rise([['simple',AC]],SC.x,SC.y+190,190,t,220.1,221.2,{align:'center'});txt('design ka rule',SC.x,SC.y-10,56,{w:300,c:GR,align:'center',a:eo(prog(t,217.9,.3))*(1-prog(t,219.5,.25))})},
 t=>t<220.1?{x:SC.x,y:330,r:16}:{x:SC.x+tw('simple',F(700,190))/2+30,y:SC.y+172,r:19});
cue(219.76,'thud');cue(220.1,'thud',1.1);
S(221.1,224.61,t=>{mark(620,SC.y+10,180);['aankh','lehrein','duniya'].forEach((s,i)=>chip(s,1270,440+i*110,t,221.9+i*.5,{size:38}));txt('apna matlab',1270,810,36,{w:300,c:GR,align:'center',a:eo(prog(t,223.4,.3))})},t=>pupil(620,SC.y+10,180));
for(let i=0;i<3;i++)cue(221.9+i*.5,'pop');
S(224.61,228.5,t=>{mark(640,SC.y+10,170);const u=eio(prog(t,227.3,.8)),x=1280,y=SC.y+10,r=170;ctx.save();ctx.strokeStyle=WH;ctx.lineWidth=8;ctx.lineCap='round';ctx.beginPath();ctx.arc(x,y,r,-1.6,-1.6+u*6.283);ctx.stroke();ctx.restore();
 if(u>.6){circle(x-58,y-40,16,WH);circle(x+58,y-40,16,WH)}if(u>.8){ctx.strokeStyle=WH;ctx.lineWidth=8;ctx.beginPath();ctx.arc(x,y+10,92,.5,Math.PI-.5);ctx.stroke()}
 txt('yaad se',SC.x,860,40,{w:300,c:GR,align:'center',a:eo(prog(t,225.9,.3))})},t=>pupil(640,SC.y+10,170));
cue(227.3,'draw');
S(228.5,232.53,t=>{const pk=pop(t,229.43,.35);ctx.save();ctx.translate(560,SC.y);ctx.scale(pk,pk);ring(0,0,130,WH,6);box(-52,-62,36,124,6,{fill:WH,stroke:null});box(16,-62,36,124,6,{fill:WH,stroke:null});ctx.restore();
 const u=prog(t,230.26,2.1),n=Math.max(1,5-Math.floor(u*5));if(t>230.2){const x=1260,y=SC.y,k=pop(t,230.26,.35);ring(x,y,210*k,DIM,10);ctx.save();ctx.strokeStyle=WH;ctx.lineWidth=10;ctx.lineCap='round';ctx.beginPath();ctx.arc(x,y,210,-1.5708,-1.5708+u*6.283);ctx.stroke();ctx.restore();
  mark(x,y,120,{p1:eio(prog(u,.05,.4)),p2:eio(prog(u,.45,.4))});txt(String(n),x+290,y+50,150,{c:GR,align:'center'})}},
 t=>({x:560,y:SC.y-180,r:14}));
cue(228.5,'ping');cue(229.43,'pause');for(let i=0;i<5;i++)cue(230.26+i*.42,'tick',1);
const SCRIB=Array.from({length:46},(_,i)=>({x:(rnd(i*3)-.5)*330,y:(rnd(i*7+1)-.5)*300}));
S(232.53,236.74,t=>{mark(600,SC.y,150,{pupil:true});chip('ban gaya',600,800,t,232.53,{mark:'v',size:34});const u=prog(t,233.5,2.0);ctx.save();ctx.translate(1300,SC.y);ctx.strokeStyle=WH;ctx.lineWidth=5;ctx.lineJoin='round';ctx.beginPath();const m=Math.floor(u*SCRIB.length);
 SCRIB.slice(0,m).forEach((p,i)=>i?ctx.lineTo(p.x,p.y):ctx.moveTo(p.x,p.y));ctx.stroke();ctx.restore();chip('bank ka logo ?',1300,800,t,235.0,{size:34,c:GR});txt('vs',SC.x-10,SC.y+16,50,{w:300,c:GR,align:'center',a:eo(prog(t,233.4,.3))})},
 t=>({x:600-250,y:SC.y,r:14}));
cue(232.53,'ping');cue(233.5,'scribble');cue(235.64,'thud',.7);
// phone
S(236.74,245.4,t=>{const px=SC.x-170,py=290,k=pop(t,236.8,.55);ctx.save();ctx.translate(SC.x,860);ctx.scale(k,k);ctx.translate(-SC.x,-860);box(px,py,340,570,54,{lw:7});box(px+14,py+14,312,542,42,{lw:2,stroke:GR});box(SC.x-46,py+28,92,26,13,{fill:WH,stroke:null});
 const la=1-eio(prog(t,240.3,.6));for(let r=0;r<5;r++)for(let c=0;c<4;c++){const i=r*4+c,x=px+62+c*72,y=py+110+r*88,hit=i===9,up=hit?eo(prog(t,242.0,.3)):0,s=27*(1+.22*up);box(x-s,y-s-up*8,2*s,2*s,12,{lw:3,stroke:hit&&up?WH:GR,fill:hit&&up?WH:null});
   ctx.save();ctx.translate(x,y-up*8);ctx.fillStyle=hit&&up?BG:WH;ctx.strokeStyle=hit&&up?BG:WH;ctx.lineWidth=3.5;ctx.beginPath();const q=i%6;if(q===0)ctx.arc(0,0,12,0,7);else if(q===1){ctx.moveTo(0,-13);ctx.lineTo(13,11);ctx.lineTo(-13,11);ctx.closePath()}else if(q===2)ctx.rect(-11,-11,22,22);else if(q===3){ctx.arc(0,0,12,0,7);ctx.stroke();ctx.beginPath();ctx.arc(0,0,4,0,7)}else if(q===4){ctx.rect(-12,-10,6,20);ctx.rect(-3,-4,6,14);ctx.rect(6,-12,6,22)}else{ctx.moveTo(-12,0);ctx.lineTo(0,-12);ctx.lineTo(12,0);ctx.lineTo(0,12);ctx.closePath()}ctx.fill();ctx.restore();
   box(x-20,y+35,40,7,3,{fill:GR,stroke:null,a:la})}
 ctx.restore();const hp={x:px+62+72,y:py+110+2*88};const rp=prog(t,242.0,.6);if(rp>0&&rp<1)ring(hp.x,hp.y-8,34+rp*50,WH,3,1-rp);
 rise('bina naam padhe',1230,470,50,t,240.3,243.2,{weight:300});rise('Ek shape.',1230,560,84,t,243.38,245.5);rise('Ek idea.',1230,670,84,t,244.31,245.5)},
 t=>t<241.7?{x:SC.x-230,y:540,r:14}:{x:SC.x-200,y:290+110+2*88-8,r:14});
cue(236.8,'pop');cue(240.3,'swipe',.6);cue(242.0,'tap');cue(243.38,'thud',.7);cue(244.31,'thud',.7);
// callback to frame 0
S(245.4,252.43,t=>{const rot=t>250.17?-STEP(t-125.4)*.26:0;mark(SC.x,SC.y,R0,{rot:t>250.17?twos(t-250.17)*1.6:0});const u=eio(prog(t,250.2,1.4));if(t>250.17){txt(String(Math.round(lerp(1976,2026,u))),1420,SC.y+10,110,{});chip('50 saal',1520,SC.y+110,t,251.2,{size:36})}
 if(t>247.9&&t<250.1)chip('ek student ka sketch',1500,SC.y,t,248.2,{size:34})},t=>START);
cue(245.45,'rise');cue(248.2,'pop');cue(250.17,'spin');for(let i=0;i<10;i++)cue(250.2+i*.13,'tick',.5);cue(251.6,'thud',.8);

// ================= 8 · FORWARD + FOLLOW + COMMENT =================
S(252.43,258.39,t=>{const g=pop(t,252.5,.6);ctx.save();ctx.translate(SC.x-160,860);ctx.scale(g,g);ctx.translate(-(SC.x-160),-860);TIP=house(SC.x-160,610,.95,t,{lock:0});ctx.restore();
 const u=eio(prog(t,255.6,1.0));if(u>0){const x=lerp(1700,1120,u),y=lerp(330,430,u)-Math.sin(u*3.14)*70;ctx.save();ctx.translate(x,y);ctx.rotate(-2.9+.3*u);ctx.fillStyle=WH;ctx.beginPath();ctx.moveTo(46,0);ctx.lineTo(-34,-30);ctx.lineTo(-16,0);ctx.lineTo(-34,30);ctx.closePath();ctx.fill();ctx.restore();line(1700,330,x+40,y-8,GR,3,.6,[4,14])}
 bubble('Aaya?',1330,560,t,257.74,258.6,{side:1,size:56})},
 t=>({x:TIP.x||900,y:(TIP.y||260)-22,r:13}));
cue(252.5,'thud',.6);cue(252.9,'creak');cue(255.6,'send');cue(257.74,'blip',1.2);
S(258.39,266.98,t=>{const k=pop(t,259.3,.45),press=t>260.3&&t<260.6?.93:1;ctx.save();ctx.translate(700,SC.y);ctx.scale(k*press,k*press);const sub=t>260.45;box(-230,-62,460,124,62,{fill:sub?null:WH,stroke:WH,lw:5});txt(sub?'SUBSCRIBED':'SUBSCRIBE',0,18,50,{w:700,c:sub?WH:BG,align:'center'});ctx.restore();
 const bk=pop(t,261.09,.45),sw=t>261.3?Math.sin((t-261.3)*16)*.3*Math.exp(-(t-261.3)*1.1)*(1)+ (t>262.4?Math.sin((t-262.4)*16)*.22*Math.exp(-(t-262.4)*1.2):0):0;ctx.save();ctx.translate(1230,SC.y-70);ctx.rotate(sw);ctx.scale(bk,bk);ctx.fillStyle=WH;ctx.beginPath();ctx.moveTo(-80,120);ctx.quadraticCurveTo(-64,90,-62,30);ctx.quadraticCurveTo(-60,-60,0,-64);ctx.quadraticCurveTo(60,-60,62,30);ctx.quadraticCurveTo(64,90,80,120);ctx.closePath();ctx.fill();circle(0,-70,12,WH);ctx.restore();
 if(t>262.4)for(let i=0;i<3;i++){const p=((t-262.4)*.7+i/3)%1;ctx.save();ctx.globalAlpha*=(1-p)*.8;ctx.strokeStyle=WH;ctx.lineWidth=4;ctx.beginPath();ctx.arc(1230,SC.y-10,130+p*200,-.6,.6);ctx.stroke();ctx.beginPath();ctx.arc(1230,SC.y-10,130+p*200,Math.PI-.6,Math.PI+.6);ctx.stroke();ctx.restore()}
 chip('antenna',1230,840,t,265.55,{mark:'x',size:32,c:GR})},
 t=>{const sw=t>261.3?Math.sin((t-261.3)*16)*.3*Math.exp(-(t-261.3)*1.1)+(t>262.4?Math.sin((t-262.4)*16)*.22*Math.exp(-(t-262.4)*1.2):0):0;return t<261.09?{x:700+270,y:SC.y,r:14}:{x:1230-Math.sin(sw)*200,y:SC.y-70+Math.cos(sw)*142,r:17}});
cue(259.3,'pop');cue(260.3,'tap');cue(261.2,'bell');cue(262.4,'bell',.8);cue(265.55,'swipe',.7);
const CH=['Ramayan','Chitrahaar','Cricket'],CHX=[620,960,1300];
S(266.98,273.6,t=>{rise('Papa ke saath DD pe',SC.x,470,76,t,268.33,273.7,{align:'center'});rise('kya dekhte the?',SC.x,560,76,t,268.9,273.7,{align:'center',weight:300});
 CH.forEach((s,i)=>chip(s,CHX[i],700,t,270.55+i*.55,{size:40}));txt('comment karo',SC.x,850,40,{w:600,c:GR,align:'center',a:eo(prog(t,272.97,.3))})},
 t=>{const i=t<271.1?0:t<271.65?1:2;return t<270.55?{x:SC.x,y:370,r:15}:{x:CHX[i],y:630,r:13}});
cue(268.33,'thud',.7);for(let i=0;i<3;i++)cue(270.55+i*.55,'pop');cue(272.97,'ping');
// end card: the dot is back where frame 0 had it, so the film loops
S(273.6,DUR,t=>{const u=eo(prog(t,273.9,.9));mark(SC.x,SC.y,R0,{p1:u,p2:eo(prog(t,274.3,.9))});txt('bindu.stories',SC.x,930,44,{w:700,c:GR,align:'center',a:eo(prog(t,275.0,.5))})},t=>START);
cue(273.9,'draw');cue(274.3,'draw');cue(275.2,'end');
auto();
