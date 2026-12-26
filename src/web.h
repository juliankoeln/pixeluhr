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
fetch('/api/scan').then(r=>r.json()).then(l=>{let h='';const seen={};l=l.sort((x,y)=>y.r-x.r).filter(n=>n.s&&!seen[n.s]&&(seen[n.s]=1));l.forEach(n=>{h+='<button type="button" class="net" data-s="'+esc(n.s)+'"><span>'+esc(n.s)+'</span><span class="muted">'+(n.r>-60?'stark':n.r>-75?'mittel':'schwach')+(n.o?'':' · 🔒')+'</span></button>'});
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
<title>%NAME%</title><link rel="stylesheet" href="/style.css"><style>.tabs{display:flex;gap:6px;background:#111214;border:1px solid #2c2d33;border-radius:14px;padding:4px}.tabs button{flex:1;height:42px;border-radius:10px;background:transparent;color:#9a9ba1;font-size:14px;padding:0 4px;width:auto}.tabs button.on{background:#2c2d33;color:#F2F2F0}section{display:flex;flex-direction:column;gap:16px}section[hidden],nav[hidden],div[hidden]{display:none}.bd{margin:6px 0 0;padding-left:22px;line-height:1.7}</style></head><body><main>
<div style="display:flex;justify-content:space-between;align-items:center"><h1>%NAME%</h1><span id="on" class="muted" style="color:#4ade80">● online</span></div>
<div id="pv"><canvas id="m" width="320" height="80"></canvas>
<p class="muted" style="text-align:center;margin-top:-8px">Live-Vorschau: genau das zeigt die Uhr</p></div>
<nav class="tabs" id="tabs"><button data-t="uhr" class="on">Uhr</button><button data-t="spiele">Spiele</button><button data-t="extras">Extras</button><button data-t="einst">Einstellungen</button></nav>
<section id="t-uhr">
<div class="card">
<label for="txt" style="font-weight:600">Dein Text</label>
<input type="text" id="txt" maxlength="150" placeholder="z. B. Willkommen zu Hause!">
<div class="dots" id="tcol"></div>
<div class="two"><button class="sec" onclick="sendText(0)">Einmal zeigen</button><button onclick="sendText(1)">Immer wieder zeigen</button></div>
<p class="muted" id="cur"></p>
<button class="sec" id="del" onclick="txt.value='';sendText(1)" style="display:none">Text entfernen</button>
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
<label class="row"><span style="font-weight:600">Wetter<br><span class="muted" style="font-weight:400" id="wst">Temperatur zwischen den Uhrzeiten</span></span><input type="checkbox" class="sw" id="wo" onchange="post('/api/set','wo='+(this.checked?1:0)).then(()=>setTimeout(wxInfo,6000))"></label>
<div style="display:flex;gap:10px"><input type="text" id="wq" placeholder="Ort, z. B. Köln" style="flex:1" onkeydown="if(event.key=='Enter')wxFind()"><button class="sec" onclick="wxFind()" style="width:auto;padding:0 18px">Suchen</button></div>
<div id="wres" style="display:flex;flex-direction:column;gap:8px"></div>
</div>
</section>
<section id="t-spiele" hidden>
<div class="card">
<label style="font-weight:600">Dein Spielername</label>
<input type="text" class="pn" maxlength="12" placeholder="Dein Spielername" oninput="setPn(this.value)">
<p class="muted">Damit kommst du in die Bestenliste. Ohne Namen wird nichts eingetragen.</p>
</div>
<div class="card">
<p style="font-weight:600">Pixel-Läufer</p>
<p class="muted">Hüpfe über die grünen Hindernisse. Es wird immer schneller. Am Computer geht auch die Leertaste.</p>
<p class="muted" id="gh2">Rekord: 0</p>
<button onclick="openRun()">Spielen beginnen</button>
</div>
<div class="card">
<p style="font-weight:600">Ping Pong</p>
<p class="muted">Allein spielst du links gegen die Uhr. Zu zweit lädst du einen Freund mit dem QR-Code ein, er spielt rechts. Gespielt wird bis 5.</p>
<div class="two"><button class="sec" id="pl" onclick="side(1)">Ich spiele links</button><button class="sec" id="pr" onclick="side(2)">Ich spiele rechts</button></div>
<button onclick="openPong()">Spielen beginnen</button>
<button class="sec" onclick="invite()">Freund einladen (QR-Code)</button>
<div id="qrbox" style="display:none;flex-direction:column;align-items:center;gap:8px">
<div id="qr" style="background:#fff;padding:12px;border-radius:12px;line-height:0"></div>
<p class="muted" style="text-align:center">Mit der Handy-Kamera scannen. Das Handy muss im selben WLAN sein wie die Uhr.<br><span id="qrurl"></span></p></div>
</div>
<div class="card">
<p style="font-weight:600">Stoppuhr</p>
<p id="swv" style="font-size:44px;text-align:center;font-variant-numeric:tabular-nums;margin:0">00:00.0</p>
<div class="two"><button id="swb" onclick="tool(swRun?'sw_pause':'sw_go')">Start</button><button class="sec" onclick="tool('sw_reset')">Zurücksetzen</button></div>
<button class="sec" onclick="tool('off')">Auf der Uhr ausblenden</button>
</div>
<div class="card">
<p style="font-weight:600">Timer</p>
<p id="tmv" style="font-size:44px;text-align:center;font-variant-numeric:tabular-nums;margin:0">00:00</p>
<div style="display:flex;gap:8px"><button class="sec" style="width:auto;flex:1;padding:0 8px" onclick="tmSet(60)">1 min</button><button class="sec" style="width:auto;flex:1;padding:0 8px" onclick="tmSet(180)">3 min</button><button class="sec" style="width:auto;flex:1;padding:0 8px" onclick="tmSet(300)">5 min</button><button class="sec" style="width:auto;flex:1;padding:0 8px" onclick="tmSet(600)">10 min</button></div>
<div style="display:flex;gap:10px;align-items:center"><input type="number" id="tmm" min="0" max="999" placeholder="Min" style="height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 12px;flex:1;min-width:0"><span>:</span><input type="number" id="tms" min="0" max="59" placeholder="Sek" style="height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 12px;flex:1;min-width:0"></div>
<div class="two"><button id="tmb" onclick="tmGo()">Start</button><button class="sec" onclick="tool('tm_stop')">Stopp</button></div>
<p class="muted">Läuft der Timer ab, blinkt auf der Uhr „ZEIT!“.</p>
</div>
<div class="card">
<p style="font-weight:600">Bestenliste</p>
<div class="two" style="align-items:flex-start"><div style="flex:1"><p class="muted">Läufer: Punkte</p><ol id="bdr" class="bd"></ol></div><div style="flex:1"><p class="muted">Pong: Siege</p><ol id="bdp" class="bd"></ol></div></div>
<button class="sec" onclick="if(confirm('Bestenliste wirklich leeren?'))saveBoard({r:{},p:{}})">Liste leeren</button>
</div>
</section>
<section id="t-extras" hidden>
<div class="card">
<label class="row"><span style="font-weight:600">Lichtwecker<br><span class="muted" style="font-weight:400" id="alst">wird langsam hell wie ein Sonnenaufgang</span></span><input type="checkbox" class="sw" id="al" onchange="post('/api/set','al='+(this.checked?1:0))"></label>
<div style="display:flex;gap:10px"><label class="muted" style="flex:1">Weckzeit<input type="time" id="at" onchange="post('/api/set','at='+tm(this.value))" style="width:100%;height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 10px"></label>
<label class="muted" style="flex:1">Dauer<select id="ar" onchange="post('/api/set','ar='+this.value)" style="width:100%;height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 10px"><option value="10">10 min</option><option value="15">15 min</option><option value="20">20 min</option><option value="30">30 min</option></select></label></div>
<div id="ad" style="display:flex;gap:6px"></div>
<div class="two"><button class="sec" onclick="post('/api/alarm','a=test')">Vorschau (20 s)</button><button class="sec" onclick="post('/api/alarm','a=off').then(()=>alst.textContent='Für heute ausgeschaltet')">Heute aus</button></div>
<p class="muted">Ab der eingestellten Dauer vor der Weckzeit geht es von Morgenrot über warmweiß bis Tageslicht. Danach bleibt es 30 Minuten hell. Abschalten: „Heute aus“.</p>
</div>
<div class="card">
<p style="font-weight:600">Stimmungslicht</p>
<div id="mmb" style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px"></div>
<div class="dots" id="mcol"></div>
<label for="mb" style="display:flex;justify-content:space-between">Helligkeit <span class="muted" id="mbv"></span></label>
<input type="range" id="mb" min="5" max="100" oninput="mbv.textContent=this.value+' %'" onchange="post('/api/mood','b='+this.value)">
</div>
<div class="card">
<p style="font-weight:600">Countdown</p>
<p class="muted">Die Uhr zeigt zwischendurch „Noch 12 Tage: Urlaub“. Bis zu 3 Stück.</p>
<div id="cdl" style="display:flex;flex-direction:column;gap:8px"></div>
<div class="two"><button class="sec" onclick="cdAdd()">+ Hinzufügen</button><button onclick="cdSave()">Speichern</button></div>
<p class="muted" id="cdh"></p>
</div>
<div class="card">
<p style="font-weight:600">Pixel-Zeichenbrett</p>
<canvas id="dc" width="352" height="88" style="width:100%;touch-action:none;border-radius:8px;background:#050506"></canvas>
<div class="dots" id="dcol"></div>
<div class="two"><button class="sec" id="der" onclick="dErase=!dErase;der.className=dErase?'':'sec'">Radierer</button><button class="sec" onclick="dImg.fill('000000');dDraw();dSend()">Leeren</button></div>
<div class="two"><button onclick="dSave()">Als Bild speichern</button><button class="sec" onclick="post('/api/draw','a=end')">Fertig</button></div>
<label class="row"><span>Gespeichertes Bild zwischendurch zeigen</span><input type="checkbox" class="sw" id="is" onchange="post('/api/set','is='+(this.checked?1:0))"></label>
<p class="muted" id="dh">Beim Malen zeigt die Uhr dein Bild sofort an.</p>
</div>
</section>
<section id="t-einst" hidden>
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
<label style="font-weight:600" for="pwa">Netzteil</label>
<select id="pwa" onchange="post('/api/set','pwa='+this.value)" style="height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:16px;padding:0 10px"><option value="2">USB-Netzteil (bis 2 A)</option><option value="4">Starkes Netzteil (4 A oder mehr)</option></select>
<p class="muted">Die Uhr begrenzt die Helligkeit so, dass das Netzteil nicht überlastet wird.</p>
<label class="row"><span style="font-weight:600">Bild drehen<br><span class="muted" style="font-weight:400">falls die Anzeige auf dem Kopf steht</span></span><input type="checkbox" class="sw" id="rot" onchange="post('/api/set','rot='+(this.checked?1:0))"></label>
</div>
<div class="card">
<label for="nm" style="font-weight:600">Name der Uhr</label>
<input type="text" id="nm" maxlength="20" placeholder="z. B. Ava">
<p class="muted" id="nmh"></p>
<button class="sec" onclick="saveName()">Name speichern</button>
</div>
<div class="card"><p class="muted" id="info"></p>
<button class="sec" onclick="if(confirm('WLAN-Daten löschen und neu einrichten?'))post('/api/reset','')">WLAN neu einrichten</button>
<button class="sec" style="color:#FF5A5A" onclick="if(confirm('Wirklich alles zurücksetzen? Text, Farben, Rekorde, Bestenliste, Wetter und WLAN werden gelöscht. Nur der Name der Uhr bleibt.'))post('/api/factory','').then(()=>{info.textContent='Zurückgesetzt. Die Uhr startet jetzt im Einrichtungs-WLAN.'})">Auf Werkseinstellungen zurücksetzen</button></div>
</section>
<section id="c-run" hidden>
<div class="card">
<input type="text" class="pn" maxlength="12" placeholder="Dein Spielername" oninput="setPn(this.value)">
<button id="jump" style="height:42vh;font-size:28px;touch-action:none;user-select:none;-webkit-user-select:none">Springen</button>
<div style="display:flex;justify-content:space-between" class="muted"><span id="gp">Punkte: 0</span><span id="gh">Rekord: 0</span></div>
<button class="sec" onclick="closeRun()">Beenden</button>
</div>
</section>
<section id="c-pong" hidden>
<div class="card">
<input type="text" class="pn" maxlength="12" placeholder="Dein Spielername" oninput="setPn(this.value)">
<p style="font-weight:600;text-align:center" id="pwho">Du spielst links</p>
<div id="plobby" style="display:flex;flex-direction:column;gap:12px"><p class="muted" style="text-align:center">Trag deinen Namen ein und tippe auf Start.</p>
<button id="pgo" style="height:80px;font-size:24px" onclick="pongGo()">Start</button>
<button class="sec" onclick="hideCtl()">Zurück</button></div>
<div id="pplay" style="display:flex;flex-direction:column;gap:12px" hidden>
<button id="pu" style="height:28vh;font-size:28px;touch-action:none;user-select:none;-webkit-user-select:none">▲ Hoch</button>
<button id="pd" style="height:28vh;font-size:28px;touch-action:none;user-select:none;-webkit-user-select:none">▼ Runter</button>
<p style="text-align:center;font-size:20px" id="pst">Stand 0:0</p>
<div class="two"><button class="sec" onclick="pong('a=start&p='+ps)">Neues Spiel</button><button class="sec" onclick="closePong()">Beenden</button></div>
</div>
</div>
</section>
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
let ctl='';
function poll(){if(ctl||Date.now()-gameOn<35000){setTimeout(poll,500);return}fetch('/api/frame').then(r=>r.text()).then(h=>{draw(h);on.style.opacity=1;setTimeout(poll,150)}).catch(()=>{on.style.opacity=.3;setTimeout(poll,1000)})}
let gOver=0;
function game(a){gameOn=a=='stop'?0:Date.now();return post('/api/game','a='+a).then(r=>r.json()).then(g=>{gp.textContent='Punkte: '+g.p;gh.textContent=gh2.textContent='Rekord: '+g.h;
 if(g.s==3&&!gOver){gOver=1;addRun(g.p)}if(g.s!=3)gOver=0}).catch(()=>{})}
jump.addEventListener('pointerdown',e=>{e.preventDefault();game('tap')});
document.addEventListener('keydown',e=>{if(ctl=='run'&&e.code=='Space'&&document.activeElement.tagName!='INPUT'){e.preventDefault();game('tap')}});
function tm(v){const[h,m]=v.split(':');return h*60+ +m}
function hm(n){return String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0')}
let ps=1,myIp='';
function tab(t){tabs.querySelectorAll('button').forEach(b=>b.classList.toggle('on',b.dataset.t==t));['uhr','spiele','extras','einst'].forEach(k=>document.getElementById('t-'+k).hidden=k!=t);if(t=='spiele'){loadBoard();tool('st')}if(t=='extras')dLoad();scrollTo(0,0)}
tabs.querySelectorAll('button').forEach(b=>b.onclick=()=>tab(b.dataset.t));
function showCtl(k){ctl=k;tabs.hidden=pv.hidden=true;['uhr','spiele','extras','einst'].forEach(x=>document.getElementById('t-'+x).hidden=true);document.getElementById('c-'+k).hidden=false;scrollTo(0,0)}
function hideCtl(){clearInterval(stT);document.getElementById('c-'+ctl).hidden=true;ctl='';gameOn=0;tabs.hidden=pv.hidden=false;tab('spiele')}
let stT=0;
function openRun(){showCtl('run');game('open');stT=setInterval(()=>game('st'),1000)}
function closeRun(){game('stop');hideCtl()}
function openPong(){showCtl('pong');pwho.textContent=ps==1?'Du spielst links (blau)':'Du spielst rechts (rosa)';pDone=0;plobby.hidden=false;pplay.hidden=true}
function pongGo(){plobby.hidden=true;pplay.hidden=false;pong(ps==2?'a=join&p=2':'a=start&p=1');stT=setInterval(()=>pong('a=hb&p='+ps),1000)}
function closePong(){pRelease();pong(ps==2?'a=leave&p=2':'a=stop');hideCtl()}
// Bestenliste (liegt auf der Uhr, den Namen merkt sich dieses Handy)
let pn=localStorage.getItem('pn')||'';
document.querySelectorAll('.pn').forEach(i=>i.value=pn);
function setPn(v){pn=v.trim().slice(0,12);localStorage.setItem('pn',pn);document.querySelectorAll('.pn').forEach(i=>{if(i.value.trim()!=pn)i.value=pn})}
function esc(t){return String(t).replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';')}
function showBoard(b){const li=o=>{const e=Object.entries(o||{}).sort((x,y)=>y[1]-x[1]).slice(0,10);return e.length?e.map(([n,v])=>'<li>'+esc(n)+' <b>'+v+'</b></li>').join(''):'<p class="muted">noch leer</p>'};bdr.innerHTML=li(b.r);bdp.innerHTML=li(b.p)}
function loadBoard(){return fetch('/api/board').then(r=>r.json()).then(b=>{b.r=b.r||{};b.p=b.p||{};showBoard(b);return b}).catch(()=>({r:{},p:{}}))}
function trim(o){return Object.fromEntries(Object.entries(o).sort((x,y)=>y[1]-x[1]).slice(0,25))}
function saveBoard(b){b.r=trim(b.r);b.p=trim(b.p);showBoard(b);return post('/api/board','b='+encodeURIComponent(JSON.stringify(b)))}
function addRun(p){if(!pn||p<1)return;loadBoard().then(b=>{if(p>(b.r[pn]||0)){b.r[pn]=p;saveBoard(b)}})}
function addWin(n){if(!n)return;loadBoard().then(b=>{b.p[n]=(b.p[n]||0)+1;saveBoard(b)})}
let pDone=0;
function pongSeen(g){if(g.s!=4){pDone=0;return}if(pDone)return;pDone=1;const lw=g.l>g.r,mine=(ps==1)==lw;
 if(mine)addWin(pn);else if(ps==1&&!g.h)addWin('Uhr')}
function invite(){const u='http://'+(myIp||location.host)+'/?p=2';
 const draw=()=>{const q=qrcode(0,'M');q.addData(u);q.make();qr.innerHTML=q.createSvgTag(6,0);qrurl.textContent=u;qrbox.style.display='flex'};
 if(window.qrcode)draw();else{const sc=document.createElement('script');sc.src='/qr.js';sc.onload=draw;document.head.appendChild(sc)}}
function side(n){ps=n;pl.style.outline=n==1?'2px solid #FFB02E':'';pr.style.outline=n==2?'2px solid #FFB02E':''}
side(/[?&]p=2/.test(location.search)?2:1);
if(/[?&]p=2/.test(location.search))openPong();
function pong(b){gameOn=Date.now();return post('/api/pong',b).then(r=>r.json()).then(g=>{pst.textContent='Stand '+g.l+':'+g.r;if(ctl=='pong')pongSeen(g)}).catch(()=>{})}
let pHold=0,pBusy=0,pTimer=0;
function pStep(){if(!pHold||pBusy)return;pBusy=1;pong('a=dir&p='+ps+'&d='+pHold).finally(()=>pBusy=0)}
function pPress(d){if(pHold==d)return;pHold=d;clearInterval(pTimer);pStep();pTimer=setInterval(pStep,70)}
function pRelease(){pHold=0;clearInterval(pTimer)}
[[pu,-1],[pd,1]].forEach(([el,d])=>{
 el.addEventListener('pointerdown',e=>{e.preventDefault();pPress(d)});
 ['pointerup','pointercancel','pointerleave'].forEach(ev=>el.addEventListener(ev,pRelease))});
document.addEventListener('keydown',e=>{if(ctl!='pong'||e.repeat||document.activeElement.tagName=='INPUT')return;if(e.code=='ArrowUp'){e.preventDefault();pPress(-1)}if(e.code=='ArrowDown'){e.preventDefault();pPress(1)}});
document.addEventListener('keyup',e=>{if(e.code=='ArrowUp'||e.code=='ArrowDown')pRelease()});
function wxShow(i){wo.checked=i.wo;wst.textContent=!i.wn?'Noch kein Ort gewählt':(i.wn+(i.wt!=null?' · gerade '+String(Math.round(i.wt*10)/10).replace('.',',')+' °C':(i.ws?' · '+i.ws:' · wird geholt …')))}
function wxInfo(){fetch('/api/info').then(r=>r.json()).then(wxShow).catch(()=>{})}
function wxFind(){const q=wq.value.trim();if(q.length<2)return;wres.innerHTML='<p class="muted">Suche …</p>';
 fetch('https://geocoding-api.open-meteo.com/v1/search?count=5&language=de&name='+encodeURIComponent(q)).then(r=>r.json()).then(d=>{
  const l=d.results||[];if(!l.length){wres.innerHTML='<p class="muted">Nichts gefunden. Versuch es mit dem Ortsnamen ohne Postleitzahl.</p>';return}
  wres.innerHTML='';l.forEach(o=>{const b=document.createElement('button');b.className='sec';b.textContent=o.name+(o.admin1?', '+o.admin1:'')+(o.country_code&&o.country_code!='DE'?' ('+o.country_code+')':'');
   b.onclick=()=>{wres.innerHTML='';wq.value='';wst.textContent=o.name+' · wird geholt …';post('/api/set','wla='+o.latitude.toFixed(4)+'&wlo='+o.longitude.toFixed(4)+'&wn='+encodeURIComponent(o.name)+'&wo=1').then(()=>setTimeout(wxInfo,6000))};wres.appendChild(b)})})
 .catch(()=>{wres.innerHTML='<p class="muted">Die Ort-Suche braucht Internet auf diesem Handy.</p>'})}
// Stoppuhr und Timer: die Uhr zählt, die Seite zeigt nur mit
let swRun=0,tmRun=0,tl={m:0,sw:0,sr:0,tm:0,tr:0,td:0},tlAt=Date.now(),tlT=0;
function fmt(ms,t){const s=Math.floor(ms/1000),h=Math.floor(s/3600),m=Math.floor(s/60)%60,x=s%60,p=n=>String(n).padStart(2,'0');return h?h+':'+p(m)+':'+p(x):p(m)+':'+p(x)+(t?'.'+Math.floor(ms/100)%10:'')}
function tlShow(){const d=Date.now()-tlAt;swv.textContent=fmt(tl.sw+(tl.sr?d:0),1);const left=Math.max(0,tl.tm-(tl.tr?d:0));tmv.textContent=tl.td?'Zeit!':fmt(left+(left?999:0),0);
 swRun=tl.sr;tmRun=tl.tr;swb.textContent=swRun?'Pause':(tl.sw?'Weiter':'Start');tmb.textContent=tmRun?'Pause':(tl.tm?'Weiter':'Start')}
function tool(a){return post('/api/tool','a='+a).then(r=>r.json()).then(j=>{tl=j;tlAt=Date.now();tlShow()}).catch(()=>{})}
function tmSet(s){tmm.value=Math.floor(s/60);tms.value=s%60;tool('tm_go&s='+s)}
function tmGo(){if(tmRun){tool('tm_pause');return}const s=(+tmm.value||0)*60+(+tms.value||0);tool('tm_go'+(s&&!tl.tm?'&s='+s:''))}
setInterval(()=>{if(!t_sp().hidden)tlShow()},100);setInterval(()=>{if(!t_sp().hidden&&(tl.sr||tl.tr||tl.td))tool('st')},5000);
function t_sp(){return document.getElementById('t-spiele')}
// Lichtwecker
const DN=['Mo','Di','Mi','Do','Fr','Sa','So'];let adm=31;
function adShow(){ad.innerHTML=DN.map((d,i)=>'<button type="button" class="'+(adm>>i&1?'':'sec')+'" style="flex:1;width:auto;padding:0;height:42px" onclick="adm^='+(1<<i)+';adShow();post(\'/api/set\',\'ad=\'+adm)">'+d+'</button>').join('')}
// Stimmungslicht
const MM=['Aus','Warm','Kerze','Regenbogen','Farbwechsel','Eigene Farbe'];let mm=0;
function mmShow(){mmb.innerHTML=MM.map((n,i)=>'<button type="button" class="'+(i==mm?'':'sec')+'" style="width:auto;padding:0 4px" onclick="mm='+i+';mmShow();post(\'/api/mood\',\'m='+i+'\')">'+n+'</button>').join('');mcol.style.display=mm==5?'':'none'}
const markM=palette(mcol,'B57BFF',c=>post('/api/mood','m=5&c='+c));
// Countdown
let cds=[];
function cdShow(){cdl.innerHTML=cds.map((c,i)=>'<div style="display:flex;gap:6px"><input type="text" maxlength="24" placeholder="z. B. Urlaub" value="'+esc(c.n)+'" oninput="cds['+i+'].n=this.value" style="flex:1;min-width:0"><input type="date" value="'+c.d+'" oninput="cds['+i+'].d=this.value" style="width:150px;'+'"><button class="sec" style="width:44px;padding:0" onclick="cds.splice('+i+',1);cdShow()">✕</button></div>').join('')||'<p class="muted">Noch kein Countdown.</p>';
 cdl.querySelectorAll('input[type=date]').forEach(e=>e.style.cssText+='height:50px;border-radius:12px;border:1px solid #2c2d33;background:#111214;color:#F2F2F0;font-size:15px;padding:0 6px')}
function cdAdd(){if(cds.length<3){cds.push({n:'',d:''});cdShow()}}
function cdSave(){const ok=cds.filter(c=>c.n.trim()&&/^\d{4}-\d\d-\d\d$/.test(c.d));const v=ok.map(c=>c.d+'|'+c.n.trim().replace(/[;|]/g,' ')).join(';');
 post('/api/set','cd='+encodeURIComponent(v)).then(()=>{cds=ok;cdShow();cdh.textContent=ok.length?'Gespeichert.':'Gelöscht.'})}
// Zeichenbrett
let dImg=new Array(256).fill('000000'),dCol='FF7EB6',dErase=false,dDown=false,dT=0,dDirty=false;
const dg=dc.getContext('2d');
function dDraw(){dg.fillStyle='#050506';dg.fillRect(0,0,352,88);for(let i=0;i<256;i++){const x=i%32,y=i>>5,c=dImg[i];dg.fillStyle=c=='000000'?'#1a1b1f':'#'+c;dg.fillRect(x*11+1,y*11+1,9,9)}}
function dSend(){dDirty=false;post('/api/draw','f='+dImg.join(''))}
function dAt(e){const r=dc.getBoundingClientRect(),x=Math.floor((e.clientX-r.left)/r.width*32),y=Math.floor((e.clientY-r.top)/r.height*8);if(x<0||x>31||y<0||y>7)return;const c=dErase?'000000':dCol;if(dImg[y*32+x]!=c){dImg[y*32+x]=c;dDraw();dDirty=true}}
dc.addEventListener('pointerdown',e=>{e.preventDefault();dDown=true;dc.setPointerCapture(e.pointerId);dAt(e)});
dc.addEventListener('pointermove',e=>{if(dDown)dAt(e)});
['pointerup','pointercancel'].forEach(ev=>dc.addEventListener(ev,()=>{dDown=false;if(dDirty)dSend()}));
setInterval(()=>{if(dDirty)dSend()},250);
const markD=palette(dcol,dCol,c=>{dCol=c;dErase=false;der.className='sec'});
function dLoad(){fetch('/api/img').then(r=>r.text()).then(t=>{if(t.length==1536&&dImg.every(c=>c=='000000')){for(let i=0;i<256;i++)dImg[i]=t.substr(i*6,6);dDraw()}}).catch(()=>{})}
function dSave(){post('/api/draw','a=save&f='+dImg.join('')).then(()=>{dh.textContent='Gespeichert. Mit dem Schalter darunter kommt es zwischendurch auf die Uhr.'})}
dDraw();
function extShow(i){al.checked=i.al;at.value=hm(i.at);ar.value=i.ar;adm=i.ad;adShow();if(i.aring)alst.textContent='Weckt gerade';
 mm=i.mm;mmShow();mb.value=i.mb;mbv.textContent=i.mb+' %';markM(i.mc);
 cds=(i.cd||'').split(';').filter(x=>x.length>11).map(x=>({d:x.slice(0,10),n:x.slice(11)}));cdShow();is.checked=i.is;pwa.value=i.pwa}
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
fetch('/api/info').then(r=>r.json()).then(i=>{myIp=i.ip;au.checked=i.au;nt.checked=i.nt;ns.value=hm(i.ns);ne.value=hm(i.ne);nb.value=i.nb;nbv.textContent=i.nb==0?'aus':i.nb+' %';if(i.night)nst.textContent='gerade aktiv';gh.textContent=gh2.textContent='Rekord: '+i.hs;wxShow(i);rot.checked=i.rot;extShow(i);nm.value=i.nm;nmHint();tx.value=i.tx;os.textContent=i.os;b.value=i.b;bv.textContent=i.b+' %';saved=i.t;txt.value=i.t;tc=i.tc;markT(i.tc);markC(i.cc);showCur();
 info.textContent='WLAN „'+i.ssid+'“ · Signal '+i.rssi+' dBm · IP '+i.ip+' · Version '+i.ver});
poll();
</script></body></html>)HTML";
