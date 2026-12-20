{
const F=__FONT__,W=32,H=8;
const st={b:40,t:'Willkommen zu Hause!',tc:'FFB02E',cc:'F2F2F0',msg:null,x:W,passes:0,start:0,last:0,clockSince:Date.now(),au:true,os:''};
const fb=new Array(W*H).fill('000000');
const glyph=c=>{c=c.toUpperCase();return F[c]||F['?']};
const tw=s=>{let w=0;for(const c of s)w+=glyph(c)[0]+1;return w?w-1:0};
const px=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=c};
function text(s,x,y,c){for(const ch of s){const[g,b]=glyph(ch);for(let r=0;r<5;r++)for(let k=0;k<g;k++)if(b[r*g+k]=='1')px(x+k,y+r,c);x+=g+1}}
function setMsg(t,c,p){st.msg={t,c};st.x=W;st.passes=p;st.start=Date.now()}
function frame(){
 fb.fill('000000');const now=Date.now();
 if(st.passes>0){const w=tw(st.msg.t);
  if(w<=W){text(st.msg.t,(W-w>>1),1,st.msg.c);if(now-st.start>5000){st.start=now;st.passes--}}
  else{text(st.msg.t,st.x,1,st.msg.c);if(now-st.last>45){st.last=now;if(--st.x<-w){st.x=W;st.passes--}}}
  st.clockSince=now}
 else{const d=new Date(),hh=String(d.getHours()).padStart(2,'0'),mm=String(d.getMinutes()).padStart(2,'0');
  const colon=d.getSeconds()%2==0,s=hh+':'+mm,x=(W-tw(s))>>1;
  if(colon)text(s,x,1,st.cc);else{text(hh,x,1,st.cc);text(mm,x+tw(hh)+3,1,st.cc)}
  const today=(d.getDay()+6)%7;for(let i=0;i<7;i++)for(let k=0;k<3;k++)px(2+i*4+k,7,i==today?'FFB02E':'303030');
  if(st.t&&now-st.clockSince>10000)setMsg(st.t,st.tc,1)}
 const f=st.b/100*0.85+0.15;
 return fb.map(h=>{if(h=='000000')return h;const n=parseInt(h,16);return[n>>16,n>>8&255,n&255].map(v=>Math.round(v*f).toString(16).padStart(2,'0')).join('').toUpperCase()}).join('')}
const q=b=>Object.fromEntries(new URLSearchParams(b||''));
const ok=v=>Promise.resolve(new Response(typeof v=='string'?v:JSON.stringify(v)));
window.fetch=(u,o={})=>{const a=q(o.body);
 if(u=='/api/frame')return ok(frame());
 if(u=='/api/info')return ok({ssid:'Zuhause',rssi:-58,ip:'192.168.178.210',ver:'0.3.0',b:st.b,t:st.t,tc:st.tc,tr:true,cc:st.cc,au:st.au,os:st.os});
 if(u=='/api/set'){if(a.b)st.b=+a.b;if(a.cc)st.cc=a.cc;return ok('ok')}
 if(u=='/api/text'){const t=(a.t||'').trim();if(a.r!='0'||!t){st.t=t;st.tc=a.c}
  if(t)setMsg(t,a.c,1);else st.passes=0;st.clockSince=Date.now();return ok('ok')}
 if(u=='/api/update/check'){st.os='Aktuell, keine neuere Version';return ok('ok')}
 if(u=='/api/update/auto'){st.au=a.on!='0';return ok('ok')}
 return ok('ok')};
}
