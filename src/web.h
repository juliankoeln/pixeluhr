// Webseiten der Uhr. Liegen im Flash des ESP32, kein Internet nötig.
#pragma once

static const char CSS[] = R"CSS(
*{box-sizing:border-box}body{margin:0;background:#111214;color:#F2F2F0;font:16px/1.5 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:440px;margin:0 auto;padding:32px 20px 40px;display:flex;flex-direction:column;gap:16px}
h1{margin:0;font-size:28px;line-height:1.2}p{margin:0}.muted{color:#A9AAB2;font-size:14px}
.card{background:#1a1b1f;border-radius:16px;padding:16px;display:flex;flex-direction:column;gap:10px}
button,.btn{height:52px;border:0;border-radius:14px;background:#FFB02E;color:#1a1200;font-size:16px;font-weight:600;cursor:pointer;width:100%}
button.sec{background:#25262b;color:#F2F2F0}
input[type=text],input[type=password]{height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 14px;width:100%}
input[type=range]{width:100%;accent-color:#FFB02E}
.net{display:flex;justify-content:space-between;align-items:center;height:52px;padding:0 14px;border-radius:12px;background:#111214;border:2px solid transparent;color:#F2F2F0;font-size:16px;width:100%;cursor:pointer}
.net.sel{border-color:#FFB02E}
.row{display:flex;align-items:center;gap:12px;min-height:52px}.row span{flex:1}
.sw{appearance:none;width:50px;height:30px;border-radius:15px;background:#3a3b42;position:relative;cursor:pointer;flex:none}
.sw:checked{background:#FFB02E}.sw:after{content:"";position:absolute;top:3px;left:3px;width:24px;height:24px;border-radius:12px;background:#fff;transition:left .15s}
.sw:checked:after{left:23px}.sw:disabled{opacity:.35}
canvas{width:100%;background:#050506;border-radius:12px;border:6px solid #1d1e22;image-rendering:pixelated}
.dots{display:flex;gap:10px;flex-wrap:wrap;align-items:center}.dot{width:40px;height:40px;border-radius:20px;border:3px solid #111214;cursor:pointer;padding:0;flex:none}.dot.sel{border-color:#fff}
.pick{position:relative;width:40px;height:40px;border-radius:20px;background:conic-gradient(red,yellow,lime,cyan,blue,magenta,red);border:3px solid #111214;overflow:hidden;flex:none}.pick.sel{border-color:#fff}
.pick input{position:absolute;inset:0;opacity:0;width:100%;height:100%;cursor:pointer;border:0;padding:0}
.two{display:flex;gap:10px}.two button{flex:1}
)CSS";

static const char SETUP_HTML[] = R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>%NAME% einrichten</title><link rel="stylesheet" href="/style.css"></head><body><main>
<p class="muted" style="color:#FFB02E;font-weight:600">EINRICHTUNG</p>
<h1>%NAME% gefunden</h1>
<p class="muted">Wähle euer WLAN, damit die Uhr ins Internet kommt.</p>
%FAIL%
<div class="card" id="nets"><p class="muted">Suche WLANs …</p></div>
<button class="sec" onclick="scan()">Nochmal suchen</button>
<form class="card" method="post" action="/save" onsubmit="return chk()">
<label for="ssid" class="muted">WLAN-Name</label><input type="text" id="ssid" name="ssid" required>
<label for="pw" class="muted">Passwort</label><input type="password" id="pw" name="pw">
<button type="submit">Verbinden</button></form>
<details class="card"><summary style="cursor:pointer;font-weight:600">Name der Uhr ändern (optional)</summary>
<div style="display:flex;flex-direction:column;gap:10px;margin-top:10px">
<p class="muted">Zum Verschenken: Der Name wird zum WLAN-Namen der Uhr, das Passwort ist der Name klein geschrieben. Ein WLAN musst du dafür nicht eintragen.</p>
<input type="text" id="nm" maxlength="20" placeholder="z. B. Ava" value="%NAME%">
<button type="button" class="sec" onclick="saveName()">Name speichern</button>
<p class="muted" id="nmh"></p></div></details>
<p class="muted">Gerät %ID% · Version %VER%</p>
</main><script>
function saveName(){const n=document.getElementById('nm').value.trim(),h=document.getElementById('nmh');
 if(n.length<3){h.textContent='Bitte mindestens 3 Zeichen.';return}
 fetch('/api/set',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'nm='+encodeURIComponent(n)}).then(r=>r.text()).then(()=>{
 const ss=n=='Pixel-Uhr'?n+'-%ID%':n;h.textContent='Gespeichert. Die Uhr startet neu. Ihr WLAN heißt jetzt „'+ss+'“, Passwort „'+ss.toLowerCase()+'“.'})}
function esc(s){return s.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function scan(){document.getElementById('nets').innerHTML='<p class="muted">Suche WLANs …</p>';
fetch('/api/scan').then(r=>r.json()).then(l=>{let h='';l.forEach(n=>{h+='<button type="button" class="net" data-s="'+esc(n.s)+'"><span>'+esc(n.s)+'</span><span class="muted">'+(n.r>-60?'stark':n.r>-75?'mittel':'schwach')+(n.o?'':' · 🔒')+'</span></button>'});
document.getElementById('nets').innerHTML=h||'<p class="muted">Kein WLAN gefunden.</p>';
document.querySelectorAll('.net').forEach(b=>b.onclick=()=>{document.querySelectorAll('.net').forEach(x=>x.classList.remove('sel'));b.classList.add('sel');document.getElementById('ssid').value=b.dataset.s;document.getElementById('pw').focus()})})}
function chk(){return document.getElementById('ssid').value.length>0}
scan();
</script></body></html>)HTML";

static const char SAVED_HTML[] = R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gespeichert</title><link rel="stylesheet" href="/style.css"></head><body><main>
<h1>Gespeichert ✓</h1>
<p>Die Uhr startet jetzt neu und verbindet sich mit „%SSID%“.</p>
<p class="muted">Dein Handy geht von selbst zurück in euer WLAN. Danach erreichst du die Uhr unter <b>http://%HOST%.local</b>.</p>
<p class="muted">Klappt die Verbindung nicht, macht die Uhr nach ca. 30 Sekunden wieder ihr Einrichtungs-WLAN auf.</p>
</main></body></html>)HTML";

static const char MAIN_HTML[] = R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>%NAME%</title><link rel="stylesheet" href="/style.css"></head><body><main>
<div style="display:flex;justify-content:space-between;align-items:center"><h1>%NAME%</h1><span id="on" class="muted" style="color:#4ade80">● online</span></div>
<canvas id="m" width="320" height="80"></canvas>
<p class="muted" style="text-align:center;margin-top:-8px">Live-Vorschau: genau das zeigt die Uhr</p>
<div class="card">
<label for="txt" style="font-weight:600">Dein Text</label>
<input type="text" id="txt" maxlength="150" placeholder="z. B. Willkommen zu Hause!">
<div class="dots" id="tcol"></div>
<div class="two"><button class="sec" onclick="sendText(0)">Einmal zeigen</button><button onclick="sendText(1)">Immer wieder zeigen</button></div>
<p class="muted" id="cur"></p>
<button class="sec" id="del" onclick="txt.value='';sendText(1)" style="display:none">Text entfernen</button>
</div>
<div class="card">
<p style="font-weight:600">Spielen: Pixel-Läufer</p>
<p class="muted">Tippe auf „Springen“, um über die grünen Hindernisse zu hüpfen. Es wird immer schneller. Am Computer geht auch die Leertaste.</p>
<button id="jump" style="height:110px;font-size:22px;touch-action:manipulation;user-select:none;-webkit-user-select:none">Springen</button>
<div style="display:flex;justify-content:space-between" class="muted"><span id="gp">Punkte: 0</span><span id="gh">Rekord: 0</span></div>
<button class="sec" onclick="game('stop')">Spiel beenden</button>
</div>
<div class="card">
<p style="font-weight:600">Spielen: Ping Pong</p>
<p class="muted">Halte Hoch oder Runter gedrückt. Allein spielst du links gegen die Uhr. Zu zweit öffnet die zweite Person diese Seite am eigenen Handy und wählt „Rechts“. Gespielt wird bis 5.</p>
<div class="two"><button class="sec" id="pl" onclick="side(1)">Ich spiele links</button><button class="sec" id="pr" onclick="side(2)">Ich spiele rechts</button></div>
<div class="two"><button id="pu" style="height:100px;font-size:22px;touch-action:none;user-select:none;-webkit-user-select:none">▲ Hoch</button>
<button id="pd" style="height:100px;font-size:22px;touch-action:none;user-select:none;-webkit-user-select:none">▼ Runter</button></div>
<div style="display:flex;justify-content:space-between" class="muted"><span id="pst">Stand 0:0</span></div>
<div class="two"><button class="sec" onclick="pong('a=start&p='+ps)">Neues Spiel</button><button class="sec" onclick="pong('a=stop')">Beenden</button></div>
<button class="sec" onclick="invite()">Freund einladen (QR-Code)</button>
<div id="qrbox" style="display:none;flex-direction:column;align-items:center;gap:8px">
<div id="qr" style="background:#fff;padding:12px;border-radius:12px;line-height:0"></div>
<p class="muted" style="text-align:center">Mit der Handy-Kamera scannen. Das Handy muss im selben WLAN sein wie die Uhr.<br><span id="qrurl"></span></p></div>
</div>
<div class="card">
<p style="font-weight:600">Farbe der Uhrzeit</p>
<div class="dots" id="ccol"></div>
</div>
<div class="card">
<label for="tx" style="font-weight:600">Übergang zwischen Uhr und Text</label>
<select id="tx" onchange="post('/api/set','tx='+this.value)" style="height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 12px">
<option value="1">Nach oben schieben</option><option value="2">Nach links schieben</option><option value="3">Überblenden</option><option value="4">Wischen</option><option value="5">Zufällig</option><option value="0">Kein Übergang</option></select>
</div>
<div class="card"><label for="b" style="display:flex;justify-content:space-between;font-weight:600">Helligkeit <span class="muted" id="bv"></span></label>
<input type="range" id="b" min="5" max="100" oninput="bv.textContent=this.value+' %'" onchange="post('/api/set','b='+this.value)">
<label class="row"><span style="font-weight:600">Nachtmodus<br><span class="muted" style="font-weight:400" id="nst">nachts automatisch dunkler</span></span><input type="checkbox" class="sw" id="nt" onchange="post('/api/set','nt='+(this.checked?1:0))"></label>
<div class="two"><label class="muted" style="flex:1">von<input type="time" id="ns" onchange="post('/api/set','ns='+tm(this.value))" style="width:100%;height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 10px"></label>
<label class="muted" style="flex:1">bis<input type="time" id="ne" onchange="post('/api/set','ne='+tm(this.value))" style="width:100%;height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 10px"></label></div>
<label for="nb" style="display:flex;justify-content:space-between">Helligkeit nachts <span class="muted" id="nbv"></span></label>
<input type="range" id="nb" min="0" max="100" oninput="nbv.textContent=this.value==0?'aus':this.value+' %'" onchange="post('/api/set','nb='+this.value)"></div>
<div class="card">
<label class="row"><span style="font-weight:600">Automatische Updates<br><span class="muted" style="font-weight:400">sucht nachts um 3 Uhr nach einer neuen Version</span></span><input type="checkbox" class="sw" id="au" onchange="post('/api/update/auto','on='+(this.checked?1:0))"></label>
<button class="sec" onclick="chk()">Jetzt nach Updates suchen</button>
<p class="muted" id="os"></p>
<details><summary class="muted" style="cursor:pointer">Update-Datei selbst einspielen</summary>
<div style="display:flex;flex-direction:column;gap:10px;margin-top:10px">
<input type="file" id="uf" accept=".bin">
<button class="sec" onclick="upl()">Datei einspielen</button>
<p class="muted">Nimm die Datei pixeluhr-update.bin. Die Uhr startet danach neu, deine Einstellungen bleiben.</p></div></details>
</div>
<div class="card">
<label for="nm" style="font-weight:600">Name der Uhr</label>
<input type="text" id="nm" maxlength="20" placeholder="z. B. Ava">
<p class="muted" id="nmh"></p>
<button class="sec" onclick="saveName()">Name speichern</button>
</div>
<div class="card"><p class="muted" id="info"></p>
<button class="sec" onclick="if(confirm('WLAN-Daten löschen und neu einrichten?'))post('/api/reset','')">WLAN neu einrichten</button></div>
</main><script>
const C=['FFB02E','F2F2F0','FF5A5A','FF7EB6','B57BFF','7CC4FF','4ADE80','FFE14D'];
function post(u,b){return fetch(u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:b})}
function palette(el,cur,onpick){
 el.innerHTML=C.map(c=>'<button type="button" class="dot" aria-label="Farbe #'+c+'" style="background:#'+c+'" data-c="'+c+'"></button>').join('')+
 '<label class="pick" title="Eigene Farbe"><input type="color" aria-label="Eigene Farbe"></label>';
 const pk=el.querySelector('.pick'),inp=pk.querySelector('input');
 const mark=c=>{let hit=false;el.querySelectorAll('.dot').forEach(d=>{const s=d.dataset.c==c;d.classList.toggle('sel',s);hit=hit||s});pk.classList.toggle('sel',!hit);if(!hit)pk.style.background='#'+c;inp.value='#'+c.toLowerCase()};
 el.querySelectorAll('.dot').forEach(d=>d.onclick=()=>{mark(d.dataset.c);onpick(d.dataset.c)});
 inp.oninput=()=>{const c=inp.value.slice(1).toUpperCase();mark(c);onpick(c)};
 mark(cur);return mark}
let tc='FFB02E',saved='';
const markT=palette(tcol,tc,c=>tc=c);
const markC=palette(ccol,'F2F2F0',c=>post('/api/set','cc='+c));
function showCur(){cur.textContent=saved?'Läuft immer wieder: „'+saved+'“':'Kein Text gespeichert, die Uhr zeigt nur die Uhrzeit.';del.style.display=saved?'':'none'}
function sendText(r){const t=txt.value.trim();if(!t&&!r)return;
 post('/api/text','t='+encodeURIComponent(t)+'&c='+tc+'&r='+r).then(()=>{if(r){saved=t}showCur()})}
const g=m.getContext('2d');
function draw(h){g.fillStyle='#050506';g.fillRect(0,0,320,80);for(let i=0;i<256;i++){const x=i%32,y=i>>5,c=h.substr(i*6,6);
g.fillStyle=c=='000000'?'#1a1b1f':'#'+c;g.beginPath();g.arc(x*10+5,y*10+5,4,0,7);g.fill()}}
let gameOn=0;
function poll(){if(Date.now()-gameOn<35000){setTimeout(poll,500);return}fetch('/api/frame').then(r=>r.text()).then(h=>{draw(h);on.style.opacity=1;setTimeout(poll,150)}).catch(()=>{on.style.opacity=.3;setTimeout(poll,1000)})}
function game(a){gameOn=a=='stop'?0:Date.now();return post('/api/game','a='+a).then(r=>r.json()).then(g=>{gp.textContent='Punkte: '+g.p;gh.textContent='Rekord: '+g.h}).catch(()=>{})}
jump.addEventListener('pointerdown',e=>{e.preventDefault();game('tap')});
document.addEventListener('keydown',e=>{if(e.code=='Space'&&document.activeElement.tagName!='INPUT'){e.preventDefault();game('tap')}});
function tm(v){const[h,m]=v.split(':');return h*60+ +m}
function hm(n){return String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0')}
let ps=1,myIp='';
function invite(){const u='http://'+(myIp||location.host)+'/?p=2#pong';
 const draw=()=>{const q=qrcode(0,'M');q.addData(u);q.make();qr.innerHTML=q.createSvgTag(6,0);qrurl.textContent=u;qrbox.style.display='flex'};
 if(window.qrcode)draw();else{const sc=document.createElement('script');sc.src='/qr.js';sc.onload=draw;document.head.appendChild(sc)}}
function side(n){ps=n;pl.style.outline=n==1?'2px solid #FFB02E':'';pr.style.outline=n==2?'2px solid #FFB02E':''}
side(/[?&]p=2/.test(location.search)?2:1);
if(/[?&]p=2/.test(location.search))setTimeout(()=>pu.scrollIntoView({block:'center'}),300);
function pong(b){gameOn=Date.now();return post('/api/pong',b).then(r=>r.json()).then(g=>{pst.textContent='Stand '+g.l+':'+g.r}).catch(()=>{})}
let pHold=0,pBusy=0,pTimer=0;
function pStep(){if(!pHold||pBusy)return;pBusy=1;pong('a=dir&p='+ps+'&d='+pHold).finally(()=>pBusy=0)}
function pPress(d){if(pHold==d)return;pHold=d;clearInterval(pTimer);pStep();pTimer=setInterval(pStep,70)}
function pRelease(){pHold=0;clearInterval(pTimer)}
[[pu,-1],[pd,1]].forEach(([el,d])=>{
 el.addEventListener('pointerdown',e=>{e.preventDefault();pPress(d)});
 ['pointerup','pointercancel','pointerleave'].forEach(ev=>el.addEventListener(ev,pRelease))});
document.addEventListener('keydown',e=>{if(e.repeat||document.activeElement.tagName=='INPUT')return;if(e.code=='ArrowUp'){e.preventDefault();pPress(-1)}if(e.code=='ArrowDown'){e.preventDefault();pPress(1)}});
document.addEventListener('keyup',e=>{if(e.code=='ArrowUp'||e.code=='ArrowDown')pRelease()});
function stat(){fetch('/api/info').then(r=>r.json()).then(i=>{os.textContent=i.os;if(i.os.startsWith('Suche'))setTimeout(stat,2000)}).catch(()=>{os.textContent='Uhr startet neu …';setTimeout(stat,3000)})}
function chk(){os.textContent='Suche …';post('/api/update/check','').then(()=>setTimeout(stat,2000))}
function upl(){const f=uf.files[0];if(!f){os.textContent='Bitte zuerst eine Datei wählen.';return}
 const d=new FormData();d.append('f',f,f.name);os.textContent='Wird eingespielt, nicht ausschalten …';
 fetch('/update',{method:'POST',body:d}).then(r=>r.text()).then(t=>{os.textContent=t=='ok'?'Fertig, die Uhr startet neu.':t}).catch(()=>{os.textContent='Fehler beim Hochladen.'})}
function hostOf(n){n=n.toLowerCase().replace(/ä/g,'ae').replace(/ö/g,'oe').replace(/ü/g,'ue').replace(/ß/g,'ss').replace(/[^a-z0-9]+/g,'-').replace(/^-+|-+$/g,'').slice(0,24);return n||'pixeluhr'}
function nmHint(){const n=nm.value.trim()||'Pixel-Uhr';const ss=n=='Pixel-Uhr'?n+'-%ID%':n;nmh.textContent='Adresse: http://'+hostOf(n)+'.local · Einrichtungs-WLAN: '+ss+' · Passwort: '+ss.toLowerCase()}
nm.oninput=nmHint;
function saveName(){const n=nm.value.trim();if(n.length<3){nmh.textContent='Bitte mindestens 3 Zeichen.';return}
 post('/api/set','nm='+encodeURIComponent(n)).then(r=>r.text()).then(h=>{if(h&&h!='ok'){nmh.textContent='Gespeichert. Die Uhr startet neu und ist gleich unter http://'+h+'.local erreichbar.';setTimeout(()=>location.href='http://'+h+'.local/',6000)}})}
fetch('/api/info').then(r=>r.json()).then(i=>{myIp=i.ip;au.checked=i.au;nt.checked=i.nt;ns.value=hm(i.ns);ne.value=hm(i.ne);nb.value=i.nb;nbv.textContent=i.nb==0?'aus':i.nb+' %';if(i.night)nst.textContent='gerade aktiv';gh.textContent='Rekord: '+i.hs;nm.value=i.nm;nmHint();tx.value=i.tx;os.textContent=i.os;b.value=i.b;bv.textContent=i.b+' %';saved=i.t;txt.value=i.t;tc=i.tc;markT(i.tc);markC(i.cc);showCur();
 info.textContent='WLAN „'+i.ssid+'“ · Signal '+i.rssi+' dBm · IP '+i.ip+' · Version '+i.ver});
poll();
</script></body></html>)HTML";
