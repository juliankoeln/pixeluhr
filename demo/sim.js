{
// Nachbau der Firmware-Logik im Browser (nur für die Demo-Seite)
const F=__FONT__,W=32,H=8,TRANS=450,HOLD=1200;
const st={b:40,t:'Willkommen zu Hause!',tc:'FFB02E',cc:'F2F2F0',tx:1,msg:null,x:W,passes:0,start:0,last:0,hold:0,clockSince:Date.now(),au:true,os:'',nm:'Pixel-Uhr',wasMsg:false,trans:0,tStart:0};
let fb=new Array(W*H).fill(0),shown=fb.slice(),prev=fb.slice();
const hex=h=>parseInt(h,16);
const glyph=c=>{c=c.toUpperCase();return F[c]||F['?']};
const tw=s=>{let w=0;for(const c of s)w+=glyph(c)[0]+1;return w?w-1:0};
const px=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=c};
function text(s,x,y,c){c=hex(c);for(const ch of s){const[g,b]=glyph(ch);for(let r=0;r<5;r++)for(let k=0;k<g;k++)if(b[r*g+k]=='1')px(x+k,y+r,c);x+=g+1}}
function setMsg(t,c,p){st.msg={t,c};st.x=W;st.passes=p;st.start=Date.now();st.hold=0;if(st.tx){st.x=0;st.hold=Date.now()+TRANS+HOLD}}
function blend(a,b,t){let o=0;for(const s of[0,8,16]){const ca=a>>s&255,cb=b>>s&255;o|=((ca*(256-t)+cb*t)>>8)<<s}return o}
function frame(){
 fb=new Array(W*H).fill(0);const now=Date.now();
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
  if(st.t&&now-st.clockSince>10000)setMsg(st.t,st.tc,1)}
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
 const f=st.b/100*0.85+0.15;
 return fb.map(n=>{if(!n)return'000000';return[n>>16,n>>8&255,n&255].map(v=>Math.round(v*f).toString(16).padStart(2,'0')).join('').toUpperCase()}).join('')}
const q=b=>Object.fromEntries(new URLSearchParams(b||''));
const ok=v=>Promise.resolve(new Response(typeof v=='string'?v:JSON.stringify(v)));
window.fetch=(u,o={})=>{const a=q(o.body);
 if(u=='/api/frame')return ok(frame());
 if(u=='/api/info')return ok({ssid:'Zuhause',rssi:-58,ip:'192.168.178.210',ver:'0.4.0',b:st.b,t:st.t,tc:st.tc,tr:true,cc:st.cc,tx:st.tx,au:st.au,os:st.os,nm:st.nm});
 if(u=='/api/set'){if(a.b)st.b=+a.b;if(a.cc)st.cc=a.cc;if(a.tx!=null)st.tx=+a.tx;if(a.nm){st.nm=a.nm;document.querySelector('h1').textContent=a.nm;document.getElementById('nmh').textContent='Gespeichert (Demo). Auf der echten Uhr startet sie jetzt neu.';return ok('ok')}return ok('ok')}
 if(u=='/api/text'){const t=(a.t||'').trim();if(a.r!='0'||!t){st.t=t;st.tc=a.c}
  if(t)setMsg(t,a.c,1);else st.passes=0;st.clockSince=Date.now();return ok('ok')}
 if(u=='/api/update/check'){st.os='Aktuell, keine neuere Version';return ok('ok')}
 if(u=='/api/update/auto'){st.au=a.on!='0';return ok('ok')}
 return ok('ok')};
}
