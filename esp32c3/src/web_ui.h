#pragma once

// Testseite: Szenen und Effekte auslösen, Helligkeit, Segmenttest, Befehlslog
static const char WEB_UI[] = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MSF Lights</title>
<style>
body{font-family:system-ui,sans-serif;margin:12px;background:#111;color:#ddd}
h1{font-size:1.2em;margin:0 0 8px}h2{font-size:1em;margin:16px 0 6px;color:#9cf}
button{margin:2px;padding:6px 8px;background:#223;color:#ddd;border:1px solid #446;border-radius:4px;font-size:.85em}
button.on{background:#264;border-color:#4a6}
#st{font-family:monospace;font-size:.85em;white-space:pre;background:#000;padding:6px}
#log{font-family:monospace;font-size:.8em;white-space:pre;max-height:260px;overflow:auto;background:#000;padding:6px}
label{margin-right:12px}
.note{font-size:.8em;color:#999}
select{background:#223;color:#ddd;border:1px solid #446;margin:2px}
table{border-collapse:collapse;margin-top:6px;font-size:.85em}td,th{padding:2px 8px;text-align:left}th{color:#9cf;font-weight:normal}
</style></head><body>
<h1>Mary Shelley's Frankenstein &ndash; Lichtsteuerung</h1>
<div id="st">lade &hellip;</div>
<h2>Szenen (Reg 0x01)</h2><div id="scenes"></div>
<h2>Effekte (Reg 0x02) &ndash; Umschalt-Klick = HOLD an/aus</h2><div id="fx"></div>
<h2>Einstellungen</h2>
<label>Helligkeit <input id="br" type="range" min="0" max="255" onchange="cmd(5,this.value)"></label>
<label>Takt BPM <input id="bpm" type="number" min="0" max="255" value="0" style="width:4em" onchange="cmd(7,this.value)"></label>
<button onclick="cmd(4,0)">alle HOLD aus</button>
<h2>Segmente (Reg 0x06) &ndash; Klick = weiß, nochmal = aus</h2><div id="segs"></div>
<h2>Shaker</h2>
<div class="note">Stärke so einstellen, dass der Motor gerade gut dreht. Der Anlaufstoß hilft beim Losdrehen (0 = aus). Einstellungen werden gespeichert.</div>
<label>Stärke <input id="shs" type="range" min="0" max="255" onchange="cmd(12,this.value);document.getElementById('shsv').textContent=this.value"> <span id="shsv"></span></label>
<label>Anlaufstoß ms <input id="shk" type="number" min="0" max="2550" step="10" style="width:5em"></label>
<label>Anlaufstärke <input id="shks" type="number" min="0" max="255" style="width:4em"></label>
<button onclick="cmd(13,Math.round(document.getElementById('shk').value/10),document.getElementById('shks').value)">Anlauf speichern</button><br>
<button onclick="cmd(10,5)">0,5 s</button><button onclick="cmd(10,10)">1 s</button>
<button onclick="cmd(11,1)">1 TAP</button><button onclick="cmd(11,2)">2 SHORT</button><button onclick="cmd(11,3)">3 DOUBLE</button>
<button onclick="cmd(11,4)">4 LONG</button><button onclick="cmd(11,5)">5 RUMBLE</button><button onclick="cmd(11,6)">6 HEARTBEAT</button>
<button onclick="cmd(11,7)">7 QUAKE</button><button onclick="cmd(10,0)">Stopp</button>
<span id="shst" class="note"></span>
<h2>Vorschalt-LED</h2>
<label><input id="lead" type="checkbox" onchange="cmd(14,this.checked?1:0)"> Vorschalt-LED (Dioden-Trick) vor der Kette</label>
<div class="note">An, wenn statt des Pegelwandlers eine zusätzliche WS2812 mit Diode in der Versorgung vor der Kette sitzt.
Sie blinkt rot im Sekundentakt (grün = RGB-LED), alle anderen LEDs rücken um eins nach hinten. Wird gespeichert.</div>
<h2>Pintest Datenleitung</h2>
<label><input id="pint" type="checkbox" onchange="cmd(16,this.checked?1:0)"> GPIO10 im Sekundentakt 3,3 V / 0 V</label>
<span id="pintst" class="note"></span>
<div class="note">Zum Messen mit dem Multimeter an GPIO10 bzw. DIN der ersten LED. Die LEDs werden solange nicht angesteuert.
Ausschalten startet den C3 neu (nach 2 min automatisch).</div>
<h2>Farbreihenfolge einrichten (wird gespeichert)</h2>
<div class="note">Lichterkette und flache Strips haben unterschiedliche Farbreihenfolgen.
1. &bdquo;Alles Rot&ldquo; drücken und pro Segment eintragen, welche Farbe du wirklich siehst.
2. Dasselbe mit &bdquo;Alles Grün&ldquo;. 3. &bdquo;Übernehmen&ldquo; &ndash; danach läuft der Farbtest
(Rot, Grün, Blau, Weiß je 2 s) zur Kontrolle.</div>
<button id="tc1" onclick="cmd(9,1)">1. Alles Rot</button>
<button id="tc2" onclick="cmd(9,2)">2. Alles Grün</button>
<button onclick="applyOrders()">3. Übernehmen</button>
<button onclick="cmd(1,0x13)">Farbtest</button>
<button onclick="cmd(9,0)">Testfarbe aus</button>
<table id="otab"></table>
<h2>Befehl</h2>
<input id="raw" placeholder="reg wert [high]  z.B. 2 0x07" style="width:16em">
<button onclick="raw()">senden</button>
<h2>Letzte Befehle</h2><div id="log"></div>
<script>
let meta=null,segOn={},orders=[];
// wie colorfix.cpp: welcher logische Kanal (0=R,1=G,2=B) an Leitungsposition 0..2
const MAP=[[0,1,2],[0,2,1],[1,0,2],[1,2,0],[2,0,1],[2,1,0]];
const SEEN=['Rot','Grün','Blau'];
const sel=(id,v)=>`<select id="${id}">`+SEEN.map((n,k)=>`<option value="${k}"${k==v?' selected':''}>${n}</option>`).join('')+'</select>';
// Aus aktueller Reihenfolge und dem Gesehenen die richtige Reihenfolge errechnen:
// an Leitungsposition p geht logisch M[p]; die LED zeigt dort physisch T[p].
function applyOrders(){
 meta.segs.forEach((n,i)=>{
  const M=MAP[orders[i]],T=[0,0,0];
  const r=+document.getElementById('seenR'+i).value,g=+document.getElementById('seenG'+i).value;
  if(r==g){document.getElementById('res'+i).textContent='Rot und Grün gleich?';return}
  T[M.indexOf(0)]=r;T[M.indexOf(1)]=g;T[M.indexOf(2)]=3-r-g;
  const o=MAP.findIndex(m=>m[0]==T[0]&&m[1]==T[1]&&m[2]==T[2]);
  document.getElementById('res'+i).textContent=meta.orderNames[o];
  if(o!=orders[i])cmd(8,i,o);
 });
 setTimeout(()=>cmd(1,0x13),300);
}
const hx=v=>'0x'+v.toString(16).padStart(2,'0');
function cmd(r,v,h){let u='/api/cmd?reg='+r+'&val='+v;if(h!==undefined)u+='&hi='+h;fetch(u)}
function raw(){fetch('/api/raw?c='+encodeURIComponent(document.getElementById('raw').value))}
function seg(i){segOn[i]=!segOn[i];
 if(segOn[i])cmd(6,i|0x80,0);else{cmd(6,255,0);for(const k in segOn)if(segOn[k])cmd(6,k|0x80,0)}}
async function init(){
 meta=await (await fetch('/api/meta')).json();
 document.getElementById('scenes').innerHTML=meta.scenes.map((n,i)=>
  `<button id="sc${i}" onclick="cmd(1,${i})">${hx(i)} ${n}</button>`).join('');
 document.getElementById('fx').innerHTML=meta.fx.map(f=>
  `<button id="fx${f.id}" onclick="event.shiftKey?cmd(document.getElementById('fx${f.id}').classList.contains('on')?4:3,${f.id}):cmd(2,${f.id})">${hx(f.id)} ${f.name}</button>`).join('');
 document.getElementById('segs').innerHTML=meta.segs.map((n,i)=>
  `<button onclick="seg(${i})">${i} ${n}</button>`).join('');
 document.getElementById('otab').innerHTML='<tr><th>Segment</th><th>Reihenfolge</th><th>bei Rot sehe ich</th><th>bei Grün sehe ich</th><th>Ergebnis</th></tr>'+
  meta.segs.map((n,i)=>`<tr><td>${i} ${n}</td><td><select id="ord${i}" onchange="cmd(8,${i},this.value)">`+
  meta.orderNames.map((o,k)=>`<option value="${k}">${o}</option>`).join('')+`</select></td>`+
  `<td>${sel('seenR'+i,0)}</td><td>${sel('seenG'+i,1)}</td><td id="res${i}"></td></tr>`).join('');
 poll();setInterval(poll,1000);
}
async function poll(){
 try{const s=await (await fetch('/api/state')).json();
  document.getElementById('st').textContent=
   `Szene ${hx(s.scene)} ${meta.scenes[s.scene]||'?'}${s.blackout?' (dunkel nach TILT)':''}\n`+
   `Helligkeit ${s.brightness}  BPM ${s.bpm}  FW ${s.fw}  Laufzeit ${Math.round(s.uptime/1000)} s\n`+
   `I2C: ${s.i2c} Nachrichten, ${s.i2cBad} fehlerhaft, ${s.dropped} verworfen\n`+
   `WLAN: ${s.ssid} ${s.ip} RSSI ${s.rssi}  freier Speicher ${s.heap}`;
  document.getElementById('br').value=s.brightness;
  orders=s.orders;
  document.getElementById('lead').checked=!!s.lead;
  document.getElementById('pint').checked=s.pintest>0;
  document.getElementById('pintst').textContent=s.pintest?(s.pintest==2?'jetzt 3,3 V':'jetzt 0 V'):'';
  const sh=s.shaker,act=document.activeElement;
  if(act.id!='shs'){document.getElementById('shs').value=sh.strength;document.getElementById('shsv').textContent=sh.strength}
  if(act.id!='shk')document.getElementById('shk').value=sh.kickMs;
  if(act.id!='shks')document.getElementById('shks').value=sh.kickStrength;
  document.getElementById('shst').textContent=sh.on?'läuft, PWM '+sh.duty:'aus';
  s.orders.forEach((o,i)=>{const e=document.getElementById('ord'+i);if(document.activeElement!==e)e.value=o});
  [1,2].forEach(k=>document.getElementById('tc'+k).classList.toggle('on',s.testColor==k));
  meta.scenes.forEach((n,i)=>document.getElementById('sc'+i).classList.toggle('on',i==s.scene));
  meta.fx.forEach(f=>document.getElementById('fx'+f.id).classList.toggle('on',s.holds.includes(f.id)||s.fx.includes(f.id)));
  const src=['i2c','web','ser'];
  document.getElementById('log').textContent=s.log.map(e=>
   `${(e.ms/1000).toFixed(2).padStart(9)} ${src[e.src]}  reg ${hx(e.reg)}  val ${hx(e.val&255)}${e.len>2?' hi '+hx(e.val>>8):''}`).join('\n');
 }catch(e){document.getElementById('st').textContent='keine Verbindung'}
}
init();
</script></body></html>
)HTML";
