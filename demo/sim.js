{
// Nachbau der Firmware-Logik im Browser (nur für die Demo-Seite)
const F=__FONT__,W=32,H=8,TRANS=450,HOLD=1200;
const st={b:40,t:'Willkommen zu Hause!',tc:'FFB02E',cc:'F2F2F0',tx:1,msg:null,x:W,passes:0,start:0,last:0,hold:0,clockSince:Date.now(),au:true,os:'',nt:true,ns:1320,ne:420,nb:10,nm:'Pixel-Uhr',wo:true,wn:'Köln',wt:3.4,wShown:0,board:'{"r":{"Ava":23,"Julian":17},"p":{"Ava":2,"Uhr":1}}',wasMsg:false,trans:0,tStart:0};
let fb=new Array(W*H).fill(0),shown=fb.slice(),prev=fb.slice();
const hex=h=>parseInt(h,16);
const glyph=c=>{c=c.toUpperCase();return F[c]||F['?']};
const tw=s=>{let w=0;for(const c of s)w+=glyph(c)[0]+1;return w?w-1:0};
const px=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=c};
function text(s,x,y,c){c=hex(c);for(const ch of s){const[g,b]=glyph(ch);for(let r=0;r<5;r++)for(let k=0;k<g;k++)if(b[r*g+k]=='1')px(x+k,y+r,c);x+=g+1}}
function setMsg(t,c,p){st.msg={t,c};st.x=W;st.passes=p;st.start=Date.now();st.hold=0;if(st.tx){st.x=0;st.hold=Date.now()+TRANS+HOLD}}
function blend(a,b,t){let o=0;for(const s of[0,8,16]){const ca=a>>s&255,cb=b>>s&255;o|=((ca*(256-t)+cb*t)>>8)<<s}return o}

// Spiel "Pixel-Läufer" (gleiche Regeln wie in game.h)
const G={s:0,y:0,v:0,sp:0,sc:0,score:0,high:0,nh:false,since:0,last:0,obs:[],gap:0};
const GR=0.05,JU=0.62,PX=4;
function gReset(){Object.assign(G,{y:0,v:0,sp:0.28,sc:0,score:0,nh:false,obs:[],gap:14})}
function gGap(){return Math.floor(2*JU/GR*G.sp)+4+Math.floor(Math.random()*12)}
function gStep(){
 if(G.y>0||G.v>0){G.y+=G.v;G.v-=GR;if(G.y<=0){G.y=0;G.v=0}}
 G.sc+=G.sp;
 while(G.sc>=1){G.sc-=1;G.obs.forEach(o=>o.x--);if(G.obs.length&&G.obs[0].x+G.obs[0].w<0)G.obs.shift();
  if(--G.gap<=0){if(G.obs.length<6)G.obs.push({x:W,w:Math.random()<0.6?1:2,h:1+Math.floor(Math.random()*(G.score<5?2:3)),c:false});G.gap=gGap()}}
 for(const o of G.obs)if(!o.c&&o.x+o.w<=PX){o.c=true;G.score++;G.sp=Math.min(0.75,G.sp+0.012)}
 const pb=6-Math.round(G.y);
 for(const o of G.obs){if(o.x<=PX+1&&o.x+o.w-1>=PX&&pb>=7-o.h){G.s=3;G.since=Date.now();if(G.score>G.high){G.high=G.score;G.nh=true}return}}}
function gScene(hit){for(let x=0;x<W;x++)px(x,7,0x2A3A1A);
 for(const o of G.obs)for(let k=0;k<o.w;k++)for(let h=1;h<=o.h;h++)px(o.x+k,7-h,0x4ADE80);
 const b=6-Math.round(G.y),c=hit?(Math.floor(Date.now()/150)%2?0xFF5A5A:0x400000):0xFFB02E;
 px(PX,b-2,c);px(PX+1,b-2,c);px(PX,b-1,c);px(PX+1,b-1,c);
 if(G.y>0){px(PX,b,c);px(PX+1,b,c)}else px(Math.floor(Date.now()/120)%2?PX:PX+1,b,c)}
function gFrame(){const now=Date.now();
 if(G.s==1){gScene(false);if(Math.floor(now/500)%2)text('TIPP',14,1,'7CC4FF');if(now-G.last>15000)G.s=0}
 else if(G.s==2){gStep();gScene(false)}
 else if(G.s==3){if(now-G.since<1200)gScene(true);else{const sh=Math.floor((now-G.since-1200)/2000)%2,t=!sh?'ENDE '+G.score:(G.nh?'NEU! ':'TOP ')+G.high;text(t,(W-tw(t))>>1,1,sh?'FFE14D':'F2F2F0');if(now-G.since>15000)G.s=0}}}
function gTap(){G.last=Date.now();
 if(G.s==0){gReset();G.s=1}else if(G.s==1){gReset();G.s=2;G.v=JU;G.y=0.01}
 else if(G.s==2){if(G.y==0){G.v=JU;G.y=0.01}}else if(G.s==3&&Date.now()-G.since>800){gReset();G.s=2}}

// Ping Pong (gleiche Regeln wie pong.h)
const P={s:0,pad:[2.5,2.5],dir:[0,0],bx:0,by:0,vx:0,vy:0,sc:[0,0],lw:0,since:0,last:0,hr:0};
const rnd=n=>Math.floor(Math.random()*n);
function pServe(t){P.bx=W/2-0.5;P.by=1+rnd(6);P.vx=t?0.32:-0.32;P.vy=(rnd(2)?1:-1)*(0.12+rnd(10)/60);P.s=1;P.since=Date.now()}
function pStart(){P.sc=[0,0];P.pad=[2.5,2.5];P.dir=[0,0];pServe(rnd(2))}
const pHuman=()=>P.hr&&Date.now()-P.hr<15000;
function pPads(){for(let i=0;i<2;i++){if(i==1&&!pHuman()){const t=P.by-1,sp=P.vx>0?0.16:0.06;if(P.pad[1]<t-0.4)P.pad[1]+=sp;else if(P.pad[1]>t+0.4)P.pad[1]-=sp}else P.pad[i]+=P.dir[i]*0.3;P.pad[i]=Math.max(0,Math.min(H-3,P.pad[i]))}}
function pHit(sd){const top=P.pad[sd];if(P.by+0.5<top||P.by-0.5>top+3)return false;const rel=(P.by-(top+1.5))/1.5,sp=Math.min(0.8,Math.abs(P.vx)*1.07);
 P.vx=sd==0?sp:-sp;P.vy=Math.max(-0.45,Math.min(0.45,P.vy+rel*0.18));if(Math.abs(P.vy)<0.05)P.vy=0.08;return true}
function pStep(){pPads();if(P.s!=2)return;P.bx+=P.vx;P.by+=P.vy;
 if(P.by<0){P.by=-P.by;P.vy=-P.vy}if(P.by>H-1){P.by=2*(H-1)-P.by;P.vy=-P.vy}
 if(P.vx<0&&P.bx<=1){if(pHit(0))P.bx=1;else if(P.bx<-0.5){P.sc[1]++;P.lw=1;P.s=3;P.since=Date.now()}}
 else if(P.vx>0&&P.bx>=W-2){if(pHit(1))P.bx=W-2;else if(P.bx>W-0.5){P.sc[0]++;P.lw=0;P.s=3;P.since=Date.now()}}}
function pField(){for(let y=0;y<H;y+=2)px(W/2,y,0x202020);for(let k=0;k<3;k++){px(0,Math.round(P.pad[0])+k,0x7CC4FF);px(W-1,Math.round(P.pad[1])+k,pHuman()?0xFF7EB6:0xFFB02E)}}
function pFrame(){const now=Date.now();if(P.dir[0]||P.dir[1])P.last=now;if(now-P.last>20000){P.s=0;return}if(P.jm&&P.jm>now){text('DUELL!',(W-tw('DUELL!'))>>1,1,'FF7EB6');return}
 if(P.s==1){pPads();pField();if(Math.floor(now/200)%2)px(Math.round(P.bx),Math.round(P.by),0xF2F2F0);if(now-P.since>1000)P.s=2}
 else if(P.s==2){pStep();pField();px(Math.round(P.bx),Math.round(P.by),0xF2F2F0)}
 else if(P.s==3){const t=P.sc[0]+':'+P.sc[1];text(t,(W-tw(t))>>1,1,P.lw?'FF7EB6':'7CC4FF');if(now-P.since>1500){if(P.sc[0]>=5||P.sc[1]>=5){P.s=4;P.since=now}else pServe(P.lw==0?1:0)}}
 else if(P.s==4){const lw=P.sc[0]>P.sc[1];let t=pHuman()?(lw?'LINKS!':'RECHTS!'):(lw?'GEWONNEN':'VERLOREN');if(Math.floor((now-P.since)/1500)%2)t=P.sc[0]+':'+P.sc[1];text(t,(W-tw(t))>>1,1,lw?'7CC4FF':'FF7EB6');if(now-P.since>12000)P.s=0}}
const T={m:0,swS:0,swA:0,swR:0,tmE:0,tmL:0,tmR:0,tmD:0};
const swN=()=>T.swA+(T.swR?Date.now()-T.swS:0),tmN=()=>T.tmR?Math.max(0,T.tmE-Date.now()):T.tmL;
function fmtT(ms,t){const s=Math.floor(ms/1000),h=Math.floor(s/3600),m=Math.floor(s/60)%60,x=s%60,p=n=>String(n).padStart(2,'0');return h?h+':'+p(m)+':'+p(x):p(m)+':'+p(x)+(t?'.'+Math.floor(ms/100)%10:'')}
function ctr(t,c){text(t,(W-tw(t))>>1,1,c)}
function tFrame(){const now=Date.now();if(T.m==1){ctr(fmtT(swN(),1),T.swR?'4ADE80':'F2F2F0');return true}
 if(T.tmR&&tmN()==0){T.tmR=0;T.tmL=0;T.tmD=now}
 if(T.tmD){if(Math.floor(now/400)%2)ctr('ZEIT!','FF5A5A');if(now-T.tmD>30000){T.tmD=0;T.m=0;return false}return true}
 const l=tmN();ctr(fmtT(l+999,0),T.tmR?(l<10000?'FFB02E':'7CC4FF'):'F2F2F0');return true}
function tAct(a){const now=Date.now(),c=a.a;if(/^(sw|tm)/.test(c)){G.s=0;P.s=0}
 if(c=='sw_go'){T.m=1;if(!T.swR){T.swR=1;T.swS=now}}else if(c=='sw_pause'){if(T.swR){T.swA+=now-T.swS;T.swR=0}}else if(c=='sw_reset'){T.swR=0;T.swA=0;T.m=1}
 else if(c=='tm_go'){const x=Math.min(86400,+a.s||0);T.m=2;T.tmD=0;if(x)T.tmL=x*1000;if(!T.tmR&&T.tmL){T.tmR=1;T.tmE=now+T.tmL}}
 else if(c=='tm_pause'){if(T.tmR){T.tmL=tmN();T.tmR=0}}else if(c=='tm_stop'){T.tmR=0;T.tmL=0;T.tmD=0;if(T.m==2)T.m=0}else if(c=='off'){T.m=0;T.tmD=0}
 return {m:T.m,sw:swN(),sr:T.swR,tm:tmN(),tr:T.tmR,td:T.tmD?1:0}}
const X={al:false,at:420,ad:31,ar:15,mm:0,mb:40,mc:'B57BFF',cd:'2027-07-15|Mallorca',is:false,img:'',draw:'',dl:0,test:0,pwa:2};
function hsv(h,s,v){h=((h%1)+1)%1;const i=Math.floor(h*6),f=h*6-i,p=v*(1-s),q=v*(1-f*s),t=v*(1-(1-f)*s);const[r,g,b]=[[v,t,p],[q,v,p],[p,v,t],[p,q,v],[t,p,v],[v,p,q]][i%6];return (Math.round(r*255)<<16)|(Math.round(g*255)<<8)|Math.round(b*255)}
function sc(c,f){return (Math.round((c>>16&255)*f)<<16)|(Math.round((c>>8&255)*f)<<8)|Math.round((c&255)*f)}
function xSun(p){const S=[[0,255,50,0],[.3,255,120,20],[.6,255,185,110],[1,255,240,225]];let c=0xFFF0E1;for(let i=1;i<4;i++)if(p<=S[i][0]){const f=(p-S[i-1][0])/(S[i][0]-S[i-1][0]);c=(Math.round(S[i-1][1]+f*(S[i][1]-S[i-1][1]))<<16)|(Math.round(S[i-1][2]+f*(S[i][2]-S[i-1][2]))<<8)|Math.round(S[i-1][3]+f*(S[i][3]-S[i-1][3]));break}
 const v=0.25+0.75*p*p;fb.fill(sc(c,v));const d=new Date(),t=String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0');const b=fb.slice();text(t,(W-tw(t))>>1,1,'000001');for(let i=0;i<256;i++)if(fb[i]==1)fb[i]=0;else fb[i]=b[i]}
const FL=new Array(32).fill(.8);
function xMood(t){const v=0.3+0.7*X.mb/100;for(let x=0;x<W;x++){FL[x]=Math.max(.55,Math.min(1,FL[x]+(Math.random()*20-10)/100));for(let y=0;y<H;y++){let c;
 if(X.mm==1)c=0xFF9638;else if(X.mm==2)c=sc(0xFF7814,FL[x]*(0.75+0.25*y/(H-1)));else if(X.mm==3)c=hsv(x/32+t/8000,1,1);else if(X.mm==4)c=hsv(t/20000,.9,1);else c=parseInt(X.mc,16);fb[y*W+x]=sc(c,v)}}}
function frame(){
 fb=new Array(W*H).fill(0);const now=Date.now();
 if(X.test&&now-X.test<25000){xSun(Math.min(1,(now-X.test)/20000));shown=fb.slice();return out6()}
 if(G.s){gFrame();shown=fb.slice();return out6()}
 if(P.s){pFrame();shown=fb.slice();return out6()}
 if(T.m&&tFrame()){shown=fb.slice();return out6()}
 if(X.dl>now){for(let i=0;i<256;i++)fb[i]=parseInt(X.draw.substr(i*6,6),16)||0;shown=fb.slice();return out6()}
 if(X.mm){xMood(now);shown=fb.slice();return out6()}
 const isMsg=st.passes>0;
 if(isMsg!=st.wasMsg){st.wasMsg=isMsg;if(st.tx){prev=shown.slice();st.trans=st.tx==5?1+Math.floor(Math.random()*4):st.tx;st.tStart=now}}
 if(isMsg){const w=tw(st.msg.t);
  if(w<=W){text(st.msg.t,(W-w>>1),1,st.msg.c);if(now-st.start>5000){st.start=now;st.passes--}}
  else{text(st.msg.t,st.x,1,st.msg.c);if(now>=st.hold&&now-st.last>45){st.last=now;if(--st.x<-w){st.x=W;st.passes--}}}
  st.clockSince=now}
 else{const d=new Date(),hh=String(d.getHours()).padStart(2,'0'),mm=String(d.getMinutes()).padStart(2,'0');
  const colon=d.getSeconds()%2==0,s=hh+':'+mm,x=(W-tw(s))>>1;
  if(colon)text(s,x,1,st.cc);else{text(hh,x,1,st.cc);text(mm,x+tw(hh)+3,1,st.cc)}
  const today=(d.getDay()+6)%7;for(let i=0;i<7;i++)for(let k=0;k<3;k++)px(2+i*4+k,7,i==today?0xFFB02E:0x303030);
  if(now-st.clockSince>10000){if(st.wo&&st.wn&&now-st.wShown>30000){st.wShown=now;const t=Math.round(st.wt);setMsg(t+'°C',t<=5?'7CC4FF':t>=20?'FFB02E':'F2F2F0',1)}else if(st.t)setMsg(st.t,st.tc,1)}}
 if(st.trans){const el=now-st.tStart;
  if(el>=TRANS)st.trans=0;
  else{let t=Math.floor(el*256/TRANS);t=t<128?Math.floor(t*t/128):256-Math.floor((256-t)*(256-t)/128);
   const out=new Array(W*H);
   for(let y=0;y<H;y++)for(let x=0;x<W;x++){let c=0;
    if(st.trans==1){const yy=y+Math.floor(t*H/256);c=yy<H?prev[yy*W+x]:fb[(yy-H)*W+x]}
    else if(st.trans==2){const xx=x+Math.floor(t*W/256);c=xx<W?prev[y*W+xx]:fb[y*W+xx-W]}
    else if(st.trans==3)c=blend(prev[y*W+x],fb[y*W+x],t);
    else{const e=Math.floor(t*(W+2)/256);c=x<e-1?fb[y*W+x]:x==e-1?0x7CC4FF:prev[y*W+x]}
    out[y*W+x]=c}
   fb=out}}
 shown=fb.slice();
 return out6()}
function out6(){const f=st.b/100*0.85+0.15;
 return fb.map(n=>{if(!n)return'000000';return[n>>16,n>>8&255,n&255].map(v=>Math.round(v*f).toString(16).padStart(2,'0')).join('').toUpperCase()}).join('')}
const q=b=>Object.fromEntries(new URLSearchParams(b||''));
const ok=v=>Promise.resolve(new Response(typeof v=='string'?v:JSON.stringify(v)));
window.fetch=(u,o={})=>{const a=q(o.body);
 if(u=='/api/frame')return ok(frame());
 if(u=='/api/info')return ok({ssid:'Zuhause',rssi:-58,ip:'192.168.178.210',ver:'0.7.0',b:st.b,t:st.t,tc:st.tc,tr:true,cc:st.cc,tx:st.tx,hs:G.high,nt:st.nt,ns:st.ns,ne:st.ne,nb:st.nb,night:false,au:st.au,os:st.os,nm:st.nm,al:X.al,at:X.at,ad:X.ad,ar:X.ar,aring:false,mm:X.mm,mb:X.mb,mc:X.mc,cd:X.cd,is:X.is,ih:!!X.img,pwa:X.pwa,wo:st.wo,wn:st.wn,wt:st.wn?st.wt:null,ws:'',rot:!!st.rot});
 if(u=='/api/set'){if(a.b)st.b=+a.b;if(a.cc)st.cc=a.cc;if(a.tx!=null)st.tx=+a.tx;if(a.nt!=null)st.nt=a.nt!='0';if(a.ns)st.ns=+a.ns;if(a.ne)st.ne=+a.ne;if(a.nb!=null)st.nb=+a.nb;if(a.al!=null)X.al=a.al!='0';if(a.at)X.at=+a.at;if(a.ad!=null)X.ad=+a.ad;if(a.ar)X.ar=+a.ar;if(a.cd!=null)X.cd=a.cd;if(a.is!=null)X.is=a.is!='0';if(a.pwa)X.pwa=+a.pwa;if(a.rot!=null)st.rot=a.rot!='0';if(a.wo!=null)st.wo=a.wo!='0';if(a.wla){st.wn=a.wn;st.wt=Math.round((Math.random()*14-3)*10)/10}if(a.nm){st.nm=a.nm;document.querySelector('h1').textContent=a.nm;document.getElementById('nmh').textContent='Gespeichert (Demo). Auf der echten Uhr startet sie jetzt neu.';return ok('ok')}return ok('ok')}
 if(u=='/api/text'){const t=(a.t||'').trim();if(a.r!='0'||!t){st.t=t;st.tc=a.c}
  if(t)setMsg(t,a.c,1);else st.passes=0;st.clockSince=Date.now();return ok('ok')}
 if(u.startsWith('https://geocoding')){const n=decodeURIComponent(u.split('name=')[1]||'');return ok({results:[{name:n.charAt(0).toUpperCase()+n.slice(1),admin1:'Nordrhein-Westfalen',country_code:'DE',latitude:50.94,longitude:6.96}]})}
 if(u=='/api/alarm'){if(a.a=='test')X.test=Date.now();else X.test=0;return ok('ok')}
 if(u=='/api/mood'){if(a.m!=null)X.mm=+a.m;if(a.b)X.mb=+a.b;if(a.c)X.mc=a.c;return ok('ok')}
 if(u=='/api/draw'){if(a.f&&a.a!='end'){X.draw=a.f;X.dl=Date.now()+60000}if(a.a=='end')X.dl=0;if(a.a=='save')X.img=a.f;return ok('ok')}
 if(u=='/api/img')return ok(X.img);
 if(u=='/api/tool')return ok(tAct(a));
 if(u=='/api/factory'){return ok('ok')}
 if(u=='/api/board'){if(o.method=='POST')st.board=a.b;return ok(JSON.parse(st.board))}
 if(u=='/api/pong'){const p=a.p=='2'?1:0;
  if(a.a=='hb'){if(p==1&&P.s)P.hr=Date.now();return ok({s:P.s,l:P.sc[0],r:P.sc[1],h:pHuman()?1:0})}
  if(a.a=='leave'){if(p==1)P.hr=0;return ok({s:P.s,l:P.sc[0],r:P.sc[1],h:0})}
  if(a.a=='join'){if(!P.s){G.s=0;pStart()}if(p==1){if(!pHuman())P.jm=Date.now()+1800;P.hr=Date.now()}P.last=Date.now();return ok({s:P.s,l:P.sc[0],r:P.sc[1],h:1})}
  P.last=Date.now();if(p==1)P.hr=Date.now();
  if(a.a=='stop')P.s=0;else if(a.a=='start'){G.s=0;pStart()}else if(a.a=='dir'){if(!P.s){G.s=0;pStart()}if(P.s==4&&a.d!='0')pStart();P.pad[p]=Math.max(0,Math.min(H-3,P.pad[p]+Math.max(-1,Math.min(1,+a.d))));P.dir[p]=0;P.last=Date.now()}
  return ok({s:P.s,l:P.sc[0],r:P.sc[1],h:pHuman()?1:0})}
 if(u=='/api/game'){if(a.a=='stop')G.s=0;else if(a.a=='st'){}else if(a.a=='open'){if(!G.s){P.s=0;gTap()}}else{P.s=0;gTap()}return ok({s:G.s,p:G.score,h:G.high})}
 if(u=='/api/update/check'){st.os='Aktuell, keine neuere Version';return ok('ok')}
 if(u=='/api/update/auto'){st.au=a.on!='0';return ok('ok')}
 return ok('ok')};
}
