#ifndef web_style_h
#define web_style_h

// Ende jeder Seite (steht hier, weil auch ota.ino sie braucht)
static const char SEITEN_ENDE[] PROGMEM = "</main></body></html>";

//********************************************************
// Gemeinsames Stylesheet für alle Seiten (/style.css)
//********************************************************
static const char STYLE_CSS[] PROGMEM = R"rawliteral(
:root{--bg:#eef3f8;--card:#fff;--text:#1c2430;--muted:#6b7785;--line:#dde4ec;--accent:#2e86c1;--field:#f6f8fb;--ok:#239a55;--err:#d64545;--warn:#e08a00;--shadow:0 1px 3px rgba(20,40,60,.06),0 6px 18px rgba(20,40,60,.06)}
@media(prefers-color-scheme:dark){:root{--bg:#11151b;--card:#1a2028;--text:#e6ebf1;--muted:#8e9aa7;--line:#2a323d;--accent:#4aa3df;--field:#141a21;--ok:#4cc27e;--err:#ef6b6b;--warn:#f0a63a;--shadow:none}}
*{box-sizing:border-box}
body{margin:0;font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,Ubuntu,sans-serif;background:var(--bg);color:var(--text)}
a{color:var(--accent)}
header.top{display:flex;align-items:center;flex-wrap:wrap;gap:12px;padding:12px 18px;background:linear-gradient(135deg,#17577f,#2e86c1 55%,#4aa8e0);color:#fff}
.logo{width:40px;height:40px;border-radius:11px;flex:none;background:#fff url(data:image/png;base64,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) center/30px no-repeat;box-shadow:0 0 0 2px rgba(255,255,255,.3)}
header.top h1{font-size:20px;margin:0;font-weight:650;letter-spacing:.3px}
.ver{font-size:11px;background:rgba(255,255,255,.2);padding:2px 8px;border-radius:10px}
header nav{margin-left:auto;display:flex;gap:4px;flex-wrap:wrap}
header nav a{color:#fff;text-decoration:none;padding:7px 12px;border-radius:8px;font-size:14px;font-weight:500}
header nav a:hover{background:rgba(255,255,255,.14)}
header nav a.akt{background:rgba(255,255,255,.24)}
main{max-width:980px;margin:0 auto;padding:18px 14px 30px}
h2{font-size:22px;margin:4px 0 16px;font-weight:650}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;box-shadow:var(--shadow);padding:16px;margin-bottom:14px}
.card h3{margin:0 0 12px;font-size:12px;text-transform:uppercase;letter-spacing:.9px;color:var(--muted);font-weight:650}
.card-kopf{display:flex;align-items:center;justify-content:space-between;gap:10px}
.card-kopf h3{margin:0;font-size:15px;text-transform:none;letter-spacing:0;color:var(--text)}
.card-inhalt{margin-top:14px}
.card.zu .card-inhalt{display:none}
.card.zu{padding-bottom:16px}
.info{font-size:13px;color:var(--muted);margin:0 0 12px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:12px}
.grid-paar{display:grid;grid-template-columns:2fr 1fr;gap:12px;max-width:560px}
.tile{background:var(--field);border:1px solid var(--line);border-radius:11px;padding:10px 12px;text-decoration:none;color:inherit;display:block}
.tile small{display:block;color:var(--muted);font-size:12px;margin-bottom:2px}
.tile b{font-size:21px;font-weight:600}
.tile b span{font-size:14px;color:var(--muted);font-weight:500}
a.tile:hover{border-color:var(--accent)}
.reihe{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
label.f{display:flex;flex-direction:column;gap:5px;font-size:12px;color:var(--muted);font-weight:550}
input[type=text],input[type=number],input[type=password],select{font:inherit;color:var(--text);background:var(--field);border:1px solid var(--line);border-radius:9px;padding:8px 10px;width:100%;transition:border-color .15s,box-shadow .15s}
input:focus,select:focus{outline:none;border-color:var(--accent);box-shadow:0 0 0 3px rgba(46,134,193,.22)}
.einheit{display:flex;align-items:center;gap:6px;color:var(--muted);font-size:13px}
.einheit input{flex:1;min-width:0}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:6px;font:inherit;font-weight:600;font-size:14px;border-radius:9px;padding:9px 16px;cursor:pointer;text-decoration:none;background:var(--card);color:var(--text);border:1px solid var(--line);transition:filter .15s,transform .05s}
.btn:hover{filter:brightness(.96)}
.btn:active{transform:translateY(1px)}
.btn.prim{background:var(--accent);border-color:var(--accent);color:#fff}
.btn.gefahr{color:var(--err)}
.btn.klein{padding:5px 10px;font-size:13px}
.pill{display:inline-flex;align-items:center;gap:6px;font-size:13px;font-weight:600;padding:3px 10px;border-radius:20px;background:var(--field);border:1px solid var(--line)}
.pill::before{content:"";width:8px;height:8px;border-radius:50%;background:currentColor}
.ok{color:var(--ok)}.err{color:var(--err)}.aus{color:var(--muted)}
code{background:var(--field);border:1px solid var(--line);border-radius:5px;padding:1px 5px;font-size:13px}
.sw{position:relative;display:inline-flex;align-items:center;gap:8px;cursor:pointer;font-size:14px;user-select:none}
.sw input{position:absolute;opacity:0;width:0;height:0}
.sw span{width:42px;height:24px;border-radius:12px;background:#b5c0cb;position:relative;transition:background .2s;flex:none}
.sw span::after{content:"";position:absolute;top:3px;left:3px;width:18px;height:18px;border-radius:50%;background:#fff;transition:transform .2s;box-shadow:0 1px 2px rgba(0,0,0,.3)}
.sw input:checked+span{background:var(--accent)}
.sw input:checked+span::after{transform:translateX(18px)}
.sw input:focus-visible+span{box-shadow:0 0 0 3px rgba(46,134,193,.35)}
.wahl{display:flex;align-items:flex-start;gap:10px;padding:10px 12px;border:1px solid var(--line);border-radius:10px;background:var(--field);cursor:pointer;margin-bottom:8px}
.wahl input{margin-top:3px;accent-color:var(--accent)}
.wahl b{font-weight:600}
.wahl small{display:block;color:var(--muted);font-size:12px}
.wahl.gewaehlt{border-color:var(--accent);box-shadow:inset 0 0 0 1px var(--accent)}
.wahl.gesperrt{opacity:.5;cursor:default}
.unter{margin:-2px 0 12px 30px}
.hinweis{background:var(--field);border-left:4px solid var(--accent);border-radius:8px;padding:10px 12px;font-size:14px;margin-bottom:12px}
.hinweis.warn{border-left-color:var(--warn)}
.abschnitt{font-size:12px;text-transform:uppercase;letter-spacing:.8px;color:var(--muted);font-weight:650;margin:18px 0 8px}
ul.netze{list-style:none;padding:0;margin:0 0 6px;display:grid;gap:6px}
ul.netze li{background:var(--field);border:1px solid var(--line);border-radius:9px;padding:8px 10px;cursor:pointer;display:flex;justify-content:space-between}
ul.netze li:hover{border-color:var(--accent)}
table.tech{width:100%;border-collapse:collapse;font-size:14px}
table.tech td{padding:8px 4px;border-top:1px solid var(--line)}
table.tech tr:first-child td{border-top:none}
table.tech td:first-child{color:var(--muted);width:50%}
details.card summary{cursor:pointer;font-weight:600;list-style:none}
details.card summary::before{content:"\25B8  ";color:var(--muted)}
details.card[open] summary::before{content:"\25BE  "}
details.card[open] summary{margin-bottom:12px}
.fuell{display:flex;gap:26px;align-items:center;flex-wrap:wrap}
.tank{position:relative;width:130px;height:170px;border:3px solid var(--line);border-radius:12px 12px 24px 24px;overflow:hidden;background:var(--field);flex:none}
.tank .wasser{position:absolute;left:0;right:0;bottom:0;background:var(--fc);transition:height .6s}
.tank .wasser::before{content:"";position:absolute;top:-7px;left:-15%;width:130%;height:14px;background:var(--fc);border-radius:50%;filter:brightness(1.15)}
.tank .skala{position:absolute;inset:0;background:repeating-linear-gradient(to top,transparent 0 33px,rgba(0,0,0,.12) 33px 34px)}
.tank .proz{position:absolute;inset:0;display:grid;place-items:center;font-weight:700;font-size:20px;color:#fff;text-shadow:0 1px 3px rgba(0,0,0,.5)}
.gross{font-size:56px;font-weight:700;line-height:1}
.gross small{font-size:24px;color:var(--muted);font-weight:600}
.fuell-text p{margin:6px 0 0;color:var(--muted)}
.fuell-text b{color:var(--text)}
.speichern{position:sticky;bottom:0;margin:0 -14px;padding:12px 14px;display:flex;gap:8px;align-items:center;background:color-mix(in srgb,var(--bg) 85%,transparent);backdrop-filter:blur(8px);border-top:1px solid var(--line);z-index:5}
@media(max-width:600px){header nav{margin-left:0;width:100%}h2{font-size:19px}.gross{font-size:44px}}
)rawliteral";

//********************************************************
// Kleines Skript für die Konfigurationsseite:
// klappt Karten mit Schalter zu/auf und zeigt nur die
// Felder der gewählten Option
//********************************************************
static const char KONFIG_JS[] PROGMEM = R"rawliteral(<script>
function akt(){
 document.querySelectorAll('.card[data-schalter]').forEach(function(c){
  var s=c.querySelector('.card-kopf input');c.classList.toggle('zu',!s.checked);});
 document.querySelectorAll('[data-wenn]').forEach(function(e){
  var p=e.dataset.wenn.split('='),r=document.querySelector('[name="'+p[0]+'"]:checked');
  e.style.display=(r&&r.value==p[1])?'':'none';});
 document.querySelectorAll('.wahl').forEach(function(w){
  var i=w.querySelector('input');w.classList.toggle('gewaehlt',i.checked);});
}
document.addEventListener('change',akt);akt();
document.querySelectorAll('ul.netze li').forEach(function(l){l.onclick=function(){
 var f=document.querySelector('[name=SSID]');f.value=l.dataset.ssid;f.focus();};});
</script>)rawliteral";

#endif
