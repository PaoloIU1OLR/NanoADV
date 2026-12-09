// ============================================================================
//  web.h  -  nanoAdv  -  IU1OLR
//  Pagina web completa (servita dal Cardputer ADV). Nessuna libreria esterna:
//  funziona anche in modalita' Access Point senza internet.
// ============================================================================
#pragma once

static const char WEB_PAGE[] = R"HTMLPAGE(<!DOCTYPE html>
<html lang="it"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>nanoAdv - NanoVNA</title>
<style>
:root{--bg:#0b0e13;--pn:#151a22;--pn2:#1d2430;--tx:#e6e9ef;--dim:#8b93a3;--ac:#ffd400;--ac2:#00d8ff;--ok:#2ecc71;--bad:#ff4d4d;--cur:#3cff6e}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.35 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
header{display:flex;align-items:center;gap:12px;padding:10px 14px;background:var(--pn);position:sticky;top:0;z-index:5}
header b{font-size:19px}#dot{width:12px;height:12px;border-radius:50%;background:var(--bad)}
#msg{color:var(--dim);flex:1;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
main{display:grid;grid-template-columns:1fr 330px;gap:12px;padding:12px}
@media(max-width:900px){main{grid-template-columns:1fr}}
.card{background:var(--pn);border-radius:12px;padding:12px}
.tabs{display:flex;gap:6px;flex-wrap:wrap;margin-bottom:8px}
button{background:var(--pn2);color:var(--tx);border:1px solid #2c3544;border-radius:9px;padding:8px 12px;font-size:14px;cursor:pointer}
button.on{background:#0b5f87;border-color:#1586bb}button:active{transform:scale(.97)}
button.w{width:100%}
#cv{width:100%;height:56vh;min-height:300px;display:block;background:#06080b;border-radius:8px;touch-action:none}
.ro{display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:8px;margin-top:10px}
.ro div{background:var(--pn2);border-radius:8px;padding:6px 9px}.ro small{color:var(--dim);display:block;font-size:11px}
.ro span{font-size:18px;font-weight:600}
.big span{font-size:22px;color:var(--ac);white-space:nowrap}
h3{margin:4px 0 8px;font-size:14px;color:var(--dim);text-transform:uppercase;letter-spacing:.06em}
.bands{display:grid;grid-template-columns:repeat(5,1fr);gap:5px}
.row{display:flex;gap:6px;margin:6px 0;align-items:center;flex-wrap:wrap}
input,select{background:#0b0e13;color:var(--tx);border:1px solid #2c3544;border-radius:8px;padding:7px;font-size:14px;width:100%}
label{font-size:12px;color:var(--dim)}
.g2{display:grid;grid-template-columns:1fr 1fr;gap:6px}.g3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px}
pre{background:#06080b;border-radius:8px;padding:8px;height:220px;overflow:auto;font-size:12px;margin:6px 0;white-space:pre-wrap}
details{margin-top:12px}summary{cursor:pointer;color:var(--ac2);font-weight:600;padding:4px 0}
.note{font-size:12px;color:var(--dim)}
</style></head><body>
<header><div id="dot"></div><b>nanoAdv</b><span id="msg">...</span><span id="net" class="note"></span></header>
<main>
<section>
 <div class="card">
  <div class="tabs" id="views"></div>
  <canvas id="cv"></canvas>
  <div class="ro">
   <div class="big"><small>Risonanza</small><span id="rF">-</span></div>
   <div class="big"><small>SWR min</small><span id="rS">-</span></div>
   <div><small>Impedenza</small><span id="rZ">-</span></div>
   <div><small>Return loss</small><span id="rRL">-</span></div>
   <div><small>Banda SWR&lt;2</small><span id="rB2">-</span></div>
   <div><small>Banda SWR&lt;1.5</small><span id="rB15">-</span></div>
   <div style="grid-column:span 2"><small>Cursore (tocca il grafico)</small><span id="rC" style="color:var(--cur)">-</span></div>
  </div>
 </div>
</section>
<aside>
 <div class="card">
  <h3>Bande</h3><div class="bands" id="bands"></div>
  <h3 style="margin-top:12px">Sweep</h3>
  <div class="g2"><div><label>Inizio MHz</label><input id="iS" inputmode="decimal"></div><div><label>Fine MHz</label><input id="iE" inputmode="decimal"></div></div>
  <div class="row"><div style="flex:1"><label>Punti</label><select id="iP"><option>51</option><option>101</option><option>201</option><option>401</option><option>801</option><option>1001</option></select></div>
   <div style="flex:1"><label>&nbsp;</label><button class="w" onclick="apply()">Applica</button></div></div>
  <div class="g3"><button id="bRun" onclick="toggleRun()">RUN</button><button onclick="api('set?single=1')">Singolo</button><button onclick="center()">Centra</button></div>
  <div class="g3" style="margin-top:6px"><button onclick="zoom(.5)">Zoom +</button><button onclick="zoom(2)">Zoom -</button><button onclick="shift()">Sposta &raquo;</button></div>
  <h3 style="margin-top:12px">Traccia e file</h3>
  <div class="g2"><button onclick="ref=sw?JSON.parse(JSON.stringify(sw)):null;draw()">Memorizza traccia</button><button onclick="ref=null;draw()">Cancella traccia</button></div>
  <div class="g3" style="margin-top:6px"><button onclick="dlS1P()">.s1p</button><button onclick="dlCSV()">.csv</button><button onclick="dlPNG()">.png</button></div>

  <details><summary>Calibrazione</summary>
   <p class="note">Il tasto 1 mette in HOLD le misure del Cardputer durante la calibrazione (poi premi RUN). La calibrazione vale sull'intervallo impostato. Premi i tasti in ordine collegando ogni volta lo standard alla porta CH0 (THRU tra CH0 e CH1).</p>
   <button class="w" onclick="calRange()">1. Imposta l'intervallo attuale sul NanoVNA</button>
   <div class="g3" style="margin-top:6px"><button onclick="cmd('cal reset')">RESET</button><button onclick="cmd('cal open')">OPEN</button><button onclick="cmd('cal short')">SHORT</button>
   <button onclick="cmd('cal load')">LOAD</button><button onclick="cmd('cal thru')">THRU</button><button onclick="cmd('cal done')">DONE</button></div>
   <div class="g2" style="margin-top:6px"><button onclick="cmd('save 0')">Salva in slot 0</button><button onclick="cmd('recall 0')">Richiama slot 0</button></div>
  </details>

  <details><summary>Console NanoVNA</summary>
   <pre id="con"></pre>
   <div class="row"><input id="iC" placeholder="comando (es. info, help, power 3)" onkeydown="if(event.key=='Enter')sendC()"><button onclick="sendC()">Invia</button></div>
  </details>

  <details><summary>WiFi</summary>
   <p class="note" id="wInfo"></p>
   <button class="w" onclick="wscan()">Cerca reti</button>
   <div id="wList" style="margin:6px 0"></div>
   <label>Rete (SSID)</label><input id="wS"><label>Password</label><input id="wP" type="password">
   <div class="g2" style="margin-top:6px"><button onclick="wsave()">Salva e riavvia</button><button onclick="if(confirm('Dimenticare la rete salvata?'))api('wifi?forget=1')">Dimentica</button></div>
  </details>
 </div>
</aside>
</main>
<script>
const BANDS=[["160m",1810000,2000000],["80m",3500000,3800000],["60m",5351500,5366500],["40m",7000000,7200000],["30m",10100000,10150000],["20m",14000000,14350000],["17m",18068000,18168000],["15m",21000000,21450000],["12m",24890000,24990000],["10m",28000000,29700000],["6m",50000000,52000000],["2m",144000000,146000000],["70cm",430000000,440000000],["HF",1000000,30000000]];
const VIEWS=["SWR","Return loss","R / X / |Z|","Smith"];
let st={},sw=null,ref=null,view=0,cur=-1,conFrom=0,cv=document.getElementById('cv'),cx=cv.getContext('2d');
const $=id=>document.getElementById(id);
async function api(p){try{const r=await fetch('/api/'+p);return await r.json()}catch(e){return null}}
function cmd(c){api('cmd?c='+encodeURIComponent(c));document.querySelectorAll('details')[1].open=true}
function sendC(){const v=$('iC').value.trim();if(v){cmd(v);$('iC').value=''}}
function mhz(f,d){return (f/1e6).toFixed(d)}
function decs(sp){return sp>=10e6?2:sp>=1e6?3:sp>=1e5?4:5}

// ---------- matematica ----------
function swr(r,i){const g=Math.hypot(r,i);return g>=.9999?99:Math.min(99,(1+g)/(1-g))}
function zz(r,i){const d=(1-r)*(1-r)+i*i;if(d<1e-9)return[9999,0];return[50*(1-r*r-i*i)/d,50*2*i/d]}
function rl(r,i){const g=Math.hypot(r,i);return g<1e-6?99:-20*Math.log10(g)}
function analyze(s){let b=0,bs=1e9;for(let k=0;k<s.n;k++){const v=swr(s.re[k],s.im[k]);if(v<bs){bs=v;b=k}}
 const e=t=>{if(bs>t)return null;let i=b;while(i>0&&swr(s.re[i-1],s.im[i-1])<=t)i--;let lo=s.f[i];if(i>0){const a=swr(s.re[i-1],s.im[i-1]),c=swr(s.re[i],s.im[i]);lo=s.f[i-1]+(s.f[i]-s.f[i-1])*(a-t)/(a-c+1e-9)}
  i=b;while(i<s.n-1&&swr(s.re[i+1],s.im[i+1])<=t)i++;let hi=s.f[i];if(i<s.n-1){const a=swr(s.re[i],s.im[i]),c=swr(s.re[i+1],s.im[i+1]);hi=s.f[i]+(s.f[i+1]-s.f[i])*(t-a)/(c-a+1e-9)}return hi-lo};
 return{i:b,swr:bs,bw2:e(2),bw15:e(1.5)}}

// ---------- disegno ----------
const PL=62,PR=16,PT=16,PB=36;
function plotArea(){const W=cv.clientWidth,H=cv.clientHeight;return{W,H,x0:PL,x1:W-PR,y0:PT,y1:H-PB}}
function series(s,k){if(view==0)return[[swr(s.re[k],s.im[k])]];if(view==1)return[[-rl(s.re[k],s.im[k])]];const z=zz(s.re[k],s.im[k]);return[[z[0]],[z[1]],[Math.hypot(z[0],z[1])]]}
function draw(){
 const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
 if(cv.width!=W*dpr||cv.height!=H*dpr){cv.width=W*dpr;cv.height=H*dpr}
 cx.setTransform(dpr,0,0,dpr,0,0);cx.clearRect(0,0,W,H);
 cx.font='12px system-ui';
 if(!sw||sw.n<2){cx.fillStyle='#8b93a3';cx.textAlign='center';cx.fillText(st.conn?'Misura in corso...':'NanoVNA non collegato al Cardputer',W/2,H/2);return}
 if(view==3)return drawSmith(W,H);
 const a=plotArea(),f0=sw.f[0],f1=sw.f[sw.n-1],X=f=>a.x0+(f-f0)/(f1-f0)*(a.x1-a.x0);
 let v0,v1,ticks;
 if(view==0){v0=1;v1=5;ticks=[1,1.5,2,3,4,5]}
 else if(view==1){v0=-40;v1=0;ticks=[-40,-30,-20,-14,-10,-6,0]}
 else{let lo=0,hi=100;const all=[sw].concat(ref?[ref]:[]);for(const s of all)for(let k=0;k<s.n;k++){const z=zz(s.re[k],s.im[k]);const m=Math.hypot(z[0],z[1]);lo=Math.min(lo,Math.max(-2000,Math.min(z[0],z[1])));hi=Math.max(hi,Math.min(2000,Math.max(z[0],z[1],m)))}
  const st2=[10,20,25,50,100,200,250,500,1000].find(s=>(hi-lo)/s<=8)||1000;v0=Math.floor(lo/st2)*st2;v1=Math.ceil(hi/st2)*st2;ticks=[];for(let v=v0;v<=v1+.1;v+=st2)ticks.push(v)}
 const Y=v=>a.y1-(Math.min(v1,Math.max(v0,v))-v0)/(v1-v0)*(a.y1-a.y0);
 // banda
 const b=st.band>=0&&st.band<13?BANDS[st.band]:null;
 if(b){cx.fillStyle='#0a2a3a';const xa=X(Math.max(b[1],f0)),xb=X(Math.min(b[2],f1));if(xb>xa)cx.fillRect(xa,a.y0,xb-xa,a.y1-a.y0)}
 cx.strokeStyle='#263040';cx.fillStyle='#8b93a3';cx.lineWidth=1;cx.textAlign='right';cx.textBaseline='middle';
 for(const t of ticks){const y=Y(t);cx.strokeStyle=(view==0&&t==2)||(view==2&&(t==0||t==50))?'#55627a':'#263040';cx.beginPath();cx.moveTo(a.x0,y);cx.lineTo(a.x1,y);cx.stroke();cx.fillText(view==0?t.toFixed(1):t,a.x0-6,y)}
 cx.textAlign='center';cx.textBaseline='top';const d=decs(f1-f0);
 for(let k=0;k<=5;k++){const f=f0+(f1-f0)*k/5,x=X(f);cx.strokeStyle='#263040';cx.beginPath();cx.moveTo(x,a.y0);cx.lineTo(x,a.y1);cx.stroke();cx.fillText(mhz(f,d),x,a.y1+6)}
 const cols=view==2?['#ffd400','#00d8ff','#e6e9ef']:['#ffd400'];
 const trace=(s,dash,alpha)=>{const ns=series(s,0).length;for(let j=0;j<ns;j++){cx.strokeStyle=cols[j];cx.globalAlpha=alpha;cx.setLineDash(dash);cx.lineWidth=2;cx.beginPath();
  for(let k=0;k<s.n;k++){const v=series(s,k)[j][0],x=X(s.f[k]),y=Y(v);k?cx.lineTo(x,y):cx.moveTo(x,y)}cx.stroke()}cx.setLineDash([]);cx.globalAlpha=1};
 if(ref&&ref.n>1)trace(ref,[6,5],.55);
 trace(sw,[],1);
 const A=analyze(sw);
 const vline=(i,c)=>{if(i<0||i>=sw.n)return;const x=X(sw.f[i]);cx.strokeStyle=c;cx.setLineDash([4,4]);cx.beginPath();cx.moveTo(x,a.y0);cx.lineTo(x,a.y1);cx.stroke();cx.setLineDash([])};
 vline(A.i,'#ff4d4d');vline(cur,'#3cff6e');
 cx.textAlign='left';cx.textBaseline='top';
 if(view==2){cx.fillStyle='#ffd400';cx.fillText('R',a.x0+6,a.y0+4);cx.fillStyle='#00d8ff';cx.fillText('X',a.x0+22,a.y0+4);cx.fillStyle='#e6e9ef';cx.fillText('|Z| ohm',a.x0+38,a.y0+4)}
 else{cx.fillStyle='#ffd400';cx.fillText(view==0?'SWR':'S11 dB',a.x0+6,a.y0+4)}
}
function drawSmith(W,H){
 const R=Math.min(W,H)/2-14,ccx=W/2,ccy=H/2,P=(gr,gi)=>[ccx+gr*R,ccy-gi*R];
 const zpt=(r,x)=>{const d=(r+1)*(r+1)+x*x;return P((r*r+x*x-1)/d,2*x/d)};
 cx.strokeStyle='#55627a';cx.lineWidth=1;cx.beginPath();cx.arc(ccx,ccy,R,0,7);cx.stroke();
 cx.beginPath();cx.moveTo(ccx-R,ccy);cx.lineTo(ccx+R,ccy);cx.strokeStyle='#263040';cx.stroke();
 for(const r of[.2,.5,1,2,5]){cx.strokeStyle=r==1?'#55627a':'#263040';cx.beginPath();for(let k=0;k<=160;k++){const x=Math.tan((k/160-.5)*3.1)*8,p=zpt(r,x);k?cx.lineTo(...p):cx.moveTo(...p)}cx.stroke()}
 for(const x of[.2,.5,1,2,5])for(const sg of[-1,1]){cx.strokeStyle='#263040';cx.beginPath();for(let k=0;k<=100;k++){const r=Math.pow(10,-2+k*4/100),p=zpt(r,sg*x);k?cx.lineTo(...p):cx.moveTo(...p)}cx.stroke()}
 const tr=(s,c,dash)=>{cx.strokeStyle=c;cx.lineWidth=2;cx.setLineDash(dash);cx.beginPath();for(let k=0;k<s.n;k++){const p=P(s.re[k],s.im[k]);k?cx.lineTo(...p):cx.moveTo(...p)}cx.stroke();cx.setLineDash([])};
 if(ref&&ref.n>1)tr(ref,'rgba(255,212,0,.5)',[6,5]);
 tr(sw,'#ffd400',[]);
 const A=analyze(sw),p=P(sw.re[A.i],sw.im[A.i]);cx.fillStyle='#ff4d4d';cx.beginPath();cx.arc(p[0],p[1],6,0,7);cx.fill();
 if(cur>=0&&cur<sw.n){const q=P(sw.re[cur],sw.im[cur]);cx.strokeStyle='#3cff6e';cx.beginPath();cx.arc(q[0],q[1],8,0,7);cx.stroke()}
 cx.fillStyle='#8b93a3';cx.textAlign='left';cx.textBaseline='top';cx.fillText(mhz(sw.f[0],3)+' - '+mhz(sw.f[sw.n-1],3)+' MHz',8,8);
}
function readouts(){
 if(!sw||sw.n<2)return;const A=analyze(sw),d=decs(sw.f[sw.n-1]-sw.f[0])+1,k=A.i;
 const z=zz(sw.re[k],sw.im[k]);
 $('rF').textContent=mhz(sw.f[k],d)+' MHz';$('rS').textContent=A.swr.toFixed(2);
 $('rS').style.color=A.swr<=1.5?'var(--ok)':A.swr<=2?'var(--ac)':'var(--bad)';
 $('rZ').textContent=z[0].toFixed(1)+(z[1]<0?' - j':' + j')+Math.abs(z[1]).toFixed(1);
 $('rRL').textContent=rl(sw.re[k],sw.im[k]).toFixed(1)+' dB';
 $('rB2').textContent=A.bw2!=null?(A.bw2/1e3).toFixed(1)+' kHz':'-';
 $('rB15').textContent=A.bw15!=null?(A.bw15/1e3).toFixed(1)+' kHz':'-';
 if(cur>=0&&cur<sw.n){const c=zz(sw.re[cur],sw.im[cur]);$('rC').textContent=mhz(sw.f[cur],d)+' MHz   SWR '+swr(sw.re[cur],sw.im[cur]).toFixed(2)+'   '+c[0].toFixed(1)+(c[1]<0?' - j':' + j')+Math.abs(c[1]).toFixed(1)}
 else $('rC').textContent='-';
}
function pick(ev){if(!sw||sw.n<2||view==3)return;const r=cv.getBoundingClientRect(),t=ev.touches?ev.touches[0]:ev,x=t.clientX-r.left,a=plotArea();
 if(x<a.x0||x>a.x1){cur=-1}else{const f=sw.f[0]+(sw.f[sw.n-1]-sw.f[0])*(x-a.x0)/(a.x1-a.x0);let b=0,bd=1e18;for(let k=0;k<sw.n;k++){const dd=Math.abs(sw.f[k]-f);if(dd<bd){bd=dd;b=k}}cur=b}
 draw();readouts()}
cv.addEventListener('mousedown',pick);cv.addEventListener('mousemove',e=>{if(e.buttons)pick(e)});
cv.addEventListener('touchstart',e=>{pick(e);e.preventDefault()},{passive:false});cv.addEventListener('touchmove',e=>{pick(e);e.preventDefault()},{passive:false});
window.addEventListener('resize',draw);

// ---------- comandi ----------
function setRange(s,e,band){api('set?start='+Math.round(s)+'&stop='+Math.round(e)+'&band='+(band??-1)+'&points='+$('iP').value).then(poll1)}
function apply(){const s=parseFloat($('iS').value)*1e6,e=parseFloat($('iE').value)*1e6;if(s>0&&e>s)setRange(s,e,-1)}
function toggleRun(){api('set?run='+(st.run?0:1)).then(poll1)}
function center(){if(!sw)return;const A=analyze(sw),sp=st.stop-st.start,c=sw.f[A.i];setRange(Math.max(50000,c-sp/2),c+sp/2,-1)}
function zoom(k){const c=(st.start+st.stop)/2,sp=(st.stop-st.start)*k;setRange(Math.max(50000,c-sp/2),c+sp/2,-1)}
function shift(){const sp=st.stop-st.start;setRange(st.start+sp/2,st.stop+sp/2,-1)}
function calRange(){api('set?run=0').then(()=>cmd('sweep '+st.start+' '+st.stop+' 101'))}

// ---------- file ----------
function save(name,txt,type){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([txt],{type}));a.download=name;a.click()}
function fname(){return 'nanoAdv_'+(sw?mhz(sw.f[0],3)+'-'+mhz(sw.f[sw.n-1],3):'')}
function dlS1P(){if(!sw)return;let t='! nanoAdv IU1OLR\n# Hz S RI R 50\n';for(let k=0;k<sw.n;k++)t+=Math.round(sw.f[k])+' '+sw.re[k]+' '+sw.im[k]+'\n';save(fname()+'.s1p',t,'text/plain')}
function dlCSV(){if(!sw)return;let t='freq_hz;re;im;swr;r_ohm;x_ohm;rl_db\n';for(let k=0;k<sw.n;k++){const z=zz(sw.re[k],sw.im[k]);t+=[Math.round(sw.f[k]),sw.re[k],sw.im[k],swr(sw.re[k],sw.im[k]).toFixed(3),z[0].toFixed(2),z[1].toFixed(2),rl(sw.re[k],sw.im[k]).toFixed(2)].join(';')+'\n'}save(fname()+'.csv',t,'text/csv')}
function dlPNG(){const a=document.createElement('a');a.href=cv.toDataURL('image/png');a.download=fname()+'.png';a.click()}

// ---------- WiFi ----------
async function wscan(){$('wList').textContent='Ricerca...';const r=await api('wifiscan');$('wList').innerHTML='';if(!r)return;
 for(const n of r){const b=document.createElement('button');b.textContent=n.ssid+' ('+n.rssi+' dBm)';b.style.margin='2px';b.onclick=()=>{$('wS').value=n.ssid;$('wP').focus()};$('wList').appendChild(b)}}
function wsave(){const s=$('wS').value;if(!s)return;api('wifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent($('wP').value));alert('Salvato. Il Cardputer si riavvia e si collega a '+s+'. Poi apri http://nanoadv.local oppure l\'IP che compare sul Cardputer.')}

// ---------- aggiornamento ----------
let lastId=-1,ui=false;
function buildUI(){if(ui)return;ui=true;
 $('views').innerHTML='';VIEWS.forEach((v,i)=>{const b=document.createElement('button');b.textContent=v;b.onclick=()=>{view=i;buildViews();draw()};$('views').appendChild(b)});buildViews();
 BANDS.forEach((b,i)=>{const e=document.createElement('button');e.textContent=b[0];e.id='bd'+i;e.onclick=()=>bandSel(i);$('bands').appendChild(e)})}
function buildViews(){[...$('views').children].forEach((b,i)=>b.className=i==view?'on':'')}
function bandSel(i){const b=BANDS[i];let s,e;if(b[0]=='HF'){s=b[1];e=b[2]}else{const ext=Math.max(100000,(b[2]-b[1])/2);s=Math.max(50000,b[1]-ext);e=b[2]+ext}setRange(s,e,i)}
async function poll1(){const s=await api('status');if(!s)return;st=s;
 $('dot').style.background=s.conn?'var(--ok)':'var(--bad)';$('msg').textContent=s.msg+(s.conn&&s.ms?'  ·  '+s.ms+' ms':'');
 $('net').textContent=s.net;$('wInfo').textContent='Collegamento attuale: '+s.net;
 $('bRun').textContent=s.run?'HOLD':'RUN';$('bRun').className=s.run?'on':'';
 BANDS.forEach((b,i)=>{const e=$('bd'+i);if(e)e.className=i==s.band?'on':''});
 if(document.activeElement!=$('iS')&&document.activeElement!=$('iE')){const d=decs(s.stop-s.start);$('iS').value=mhz(s.start,d);$('iE').value=mhz(s.stop,d)}
 if(document.activeElement!=$('iP'))$('iP').value=s.points;
 if(s.id!=lastId&&s.id>0){const w=await api('sweep');if(w&&w.n){sw=w;lastId=w.id;if(cur>=sw.n)cur=-1;draw();readouts()}}
 const c=await fetch('/api/console?from='+conFrom).then(r=>r.json()).catch(()=>null);
 if(c&&c.t){const p=$('con');p.textContent+=c.t;if(p.textContent.length>20000)p.textContent=p.textContent.slice(-15000);p.scrollTop=p.scrollHeight}if(c)conFrom=c.next}
async function loop(){await poll1();setTimeout(loop,600)}
buildUI();draw();loop();
</script></body></html>)HTMLPAGE";
