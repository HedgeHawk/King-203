// The complete web interface. Self-contained: works without internet access.
#pragma once
#include <Arduino.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>KI 203 demo</title>
<style>
:root{--bg:#23282c;--panel:#2d3338;--line:#454d54;--ink:#eef0ea;--dim:#a9b1b3;--amber:#f0a840;--red:#e0523c}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
main{max-width:980px;margin:auto;padding:16px;display:grid;gap:16px}
@media(min-width:800px){main{grid-template-columns:minmax(0,1fr) minmax(0,1fr);align-items:start}.inst{position:sticky;top:16px}}
h1{font-size:18px;margin:0}
h2{font-size:15px;margin:0 0 10px}
section{border-top:1px solid var(--line);padding:14px 0}
.head{display:flex;justify-content:space-between;align-items:baseline;gap:12px}
#link{font-size:14px;color:var(--dim)}#link.bad{color:var(--red);font-weight:600}
svg{width:100%;max-width:440px;display:block;margin:10px auto}
.note{color:var(--dim);font-size:14px;margin:8px 0 0}
.seg{display:flex;border:1px solid var(--line);border-radius:6px;overflow:hidden}
.seg button{flex:1;border:0;border-radius:0;background:none}
.seg button+button{border-left:1px solid var(--line)}
button{font:inherit;color:var(--ink);background:var(--panel);border:1px solid var(--line);border-radius:6px;min-height:44px;padding:6px 12px;cursor:pointer}
button[aria-pressed=true]{background:var(--amber);color:#1c1509;font-weight:600}
button:focus-visible,input:focus-visible,summary:focus-visible{outline:2px solid var(--amber);outline-offset:2px}
.row{display:grid;grid-template-columns:1fr 84px;gap:4px 12px;align-items:center;margin:12px 0}
.row label{grid-column:1/-1}
input[type=range]{width:100%;height:32px;margin:0;accent-color:var(--amber)}
input[type=number]{font:inherit;font-variant-numeric:tabular-nums;width:100%;height:40px;text-align:right;color:var(--ink);background:var(--panel);border:1px solid var(--line);border-radius:6px;padding:0 6px}
.btns{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px}
summary{cursor:pointer;min-height:32px;font-weight:600}
[hidden]{display:none!important}
</style></head><body><main>
<div class="inst">
<div class="head"><h1>KI 203 demo</h1><span id="link" role="status">Connecting</span></div>
<svg viewBox="-150 -150 300 300" role="img" aria-labelledby="pred">
<rect x="-146" y="-146" width="292" height="292" rx="26" fill="#111416" stroke="#454d54" stroke-width="2"/>
<circle r="130" fill="#0a0c0d"/><g id="card"></g>
<path d="M0-90l-7 13h14z" fill="#f0a840"/>
<circle r="76" fill="#15191b"/>
<g id="dots" fill="#eef0ea"></g>
<path id="to" d="M38-34l-11 17h22z" fill="#eef0ea"/><path id="fr" d="M38 34l-11-17h22z" fill="#eef0ea"/>
<g id="flag"><rect x="-62" y="-36" width="38" height="20" fill="#e0523c"/><text x="-43" y="-21.500" fill="#fff" font-size="13" font-weight="700" text-anchor="middle">NAV</text></g>
<rect id="needle" x="-1.500" y="-66" width="3" height="132" fill="#fff"/>
</svg>
<p class="note" id="pred"></p>
</div>
<div>
<section><div class="seg" id="mode"><button data-v="vor">VOR</button><button data-v="loc">Localizer</button></div></section>

<section id="vor">
<h2>VOR</h2>
<div class="row"><label for="obs">OBS course (match this to the card on the real instrument)</label>
<input type="range" id="obs" min="0" max="359" step="1"><input type="number" id="obsN" aria-label="OBS degrees" min="0" max="359"></div>
<div class="row"><label for="radial">Radial from the station</label>
<input type="range" id="radial" min="0" max="359" step="1"><input type="number" id="radialN" aria-label="Radial degrees" min="0" max="359.900" step="0.500"></div>
<div class="row"><label for="dev">Needle, dots (2&deg; each, right is positive)</label>
<input type="range" id="dev" min="-5" max="5" step="0.250"><input type="number" id="devN" aria-label="Needle dots" min="-5" max="5" step="0.250"></div>
<div class="seg" id="tofrom"><button data-v="to">TO</button><button data-v="from">FROM</button></div>
<p class="note">The KI 203 cannot report its OBS knob. Easiest way to match: turn the knob until the real needle centers with FROM showing, then press the button.</p>
<button id="sync" type="button" style="margin-top:8px">Set OBS to radial</button>
</section>

<section id="loc">
<h2>Localizer</h2>
<div class="row"><label for="dots5">Needle, dots (right is positive)</label>
<input type="range" id="dots5" min="-5" max="5" step="0.250"><input type="number" id="dots5N" aria-label="Localizer needle dots" min="-6" max="6" step="0.250"></div>
<p class="note">TO/FROM is switched off and the OBS knob has no effect in localizer mode.</p>
</section>

<section><h2>Signal and NAV flag</h2>
<div class="btns"><button id="a"></button><button id="b"></button></div>
<div class="row"><label for="level">Signal level, % of nominal</label>
<input type="range" id="level" min="0" max="120" step="1"><input type="number" id="levelN" aria-label="Level percent" min="0" max="120"></div>
</section>

<section><h2>Panel light</h2>
<div class="row"><label for="lamp">Brightness, %</label>
<input type="range" id="lamp" min="0" max="100" step="1"><input type="number" id="lampN" aria-label="Lamp percent" min="0" max="100"></div></section>

<section><h2>Demos</h2>
<div class="btns"><button id="dPass">Station passage</button><button id="dSweep">Sweep radials</button><button id="dLoc">Localizer intercept</button><button id="dStop" hidden>Stop demo</button></div></section>

<section><details><summary>Calibration</summary>
<p class="note">1. Turn on the test tone and measure AC volts between pins Y and V. Adjust the gain until the meter reads 0.250 V.<br>
2. In VOR mode, if the course is off or TO and FROM are swapped, adjust the radial trim (use 180 for a swap).</p>
<div class="btns" style="margin-top:12px"><button id="cal">90 Hz test tone</button><button id="save">Save calibration</button></div>
<div class="row"><label for="gain">Output gain</label>
<input type="range" id="gain" min="0.5" max="2" step="0.005"><input type="number" id="gainN" aria-label="Gain" min="0.5" max="2" step="0.005"></div>
<div class="row"><label for="trim">Radial trim, degrees</label>
<input type="range" id="trim" min="-180" max="180" step="0.5"><input type="number" id="trimN" aria-label="Trim degrees" min="-180" max="180" step="0.5"></div>
</details></section>
</div></main>
<script>
const $=id=>document.getElementById(id), rad=d=>d*Math.PI/180, w360=d=>((d%360)+360)%360, w180=d=>w360(d+180)-180;
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x));
let S=null, pend={}, busy=false, demo=null, lastEdit=0;

// ---- instrument drawing
let h='';
for(let d=0;d<360;d+=5){const m=d%30==0,l=m?14:d%10?6:10;
 h+=`<path d="M0-128v${l}" stroke="#eef0ea" stroke-width="${m?2:1}" transform="rotate(${d})"/>`;
 if(m)h+=`<text y="-98" transform="rotate(${d})" text-anchor="middle" fill="#eef0ea" font-size="15" font-weight="600">${{0:'N',90:'E',180:'S',270:'W'}[d]||d/10}</text>`}
$('card').innerHTML=h;h='';
for(let i=-5;i<=5;i++)h+=i?`<circle cx="${i*12}" r="2.200"/>`:'<circle r="5" fill="none" stroke="#eef0ea" stroke-width="1.500"/>';
$('dots').innerHTML=h;

// Expected indication, following the maintenance manual figures.
function predict(){
 let n=0,tf=0;const loc=S.mode=='loc',min=loc?79:70,flag=!!S.cal||!S.a||!S.b||S.level<min;
 if(S.cal)n=0;
 else if(loc){n=S.a&&S.b?S.dots*S.level/100:S.a?6:S.b?-6:0}
 else if(S.a&&S.b&&S.level>=20){const e=rad(S.obs-S.radial);n=5*Math.sin(e)/Math.sin(rad(10))*S.level/100;const c=Math.cos(e);tf=Math.abs(c)<.26?0:c<0?1:-1}
 return{n:clamp(n,-5.2,5.2),tf,flag}
}
const side=n=>Math.abs(n)<.05?'needle centered':Math.abs(n)>5?`needle full ${n<0?'left':'right'}`:`needle ${Math.abs(n).toFixed(1)} dots ${n<0?'left':'right'}`;
function setIn(id,v){for(const e of[$(id),$(id+'N')])if(e!==document.activeElement||e.type=='range')e.value=v}
function draw(){
 if(!S)return;const loc=S.mode=='loc',p=predict();
 $('card').style.transform=`rotate(${-S.obs}deg)`;
 $('needle').style.transform=`translateX(${p.n*12}px)`;
 $('flag').style.visibility=p.flag?'visible':'hidden';
 $('to').style.visibility=p.tf>0?'visible':'hidden';$('fr').style.visibility=p.tf<0?'visible':'hidden';
 $('pred').textContent=S.cal?'Test tone running: ignore the real needle and flag.'
  :'Expected: '+side(p.n)+(loc?'':p.tf?(p.tf>0?', TO':', FROM'):', no TO/FROM')+(p.flag?', NAV flag showing.':', flag hidden.');
 $('vor').hidden=loc;$('loc').hidden=!loc;
 for(const b of $('mode').children)b.setAttribute('aria-pressed',b.dataset.v==S.mode);
 const e=w180(S.obs-S.radial),to=Math.abs(e)>90,dv=to?w180(S.radial+180-S.obs):e;
 for(const b of $('tofrom').children)b.setAttribute('aria-pressed',(b.dataset.v=='to')==to);
 setIn('obs',Math.round(S.obs)%360);setIn('radial',S.radial);setIn('dev',clamp(Math.round(dv*50)/100,-5,5));
 for(const[k,i]of[['dots','dots5'],['level','level'],['lamp','lamp'],['gain','gain'],['trim','trim']])setIn(i,S[k]);
 $('a').textContent=(loc?'90 Hz tone ':'30 Hz tone ')+(S.a?'on':'off');$('b').textContent=(loc?'150 Hz tone ':'9960 Hz tone ')+(S.b?'on':'off');
 $('a').setAttribute('aria-pressed',!!S.a);$('b').setAttribute('aria-pressed',!!S.b);
 $('cal').setAttribute('aria-pressed',!!S.cal);$('dStop').hidden=!demo;
}

// ---- device link: only the newest value of each setting is sent
function online(ok){$('link').textContent=ok?'Connected':'No connection to the ESP32';$('link').className=ok?'':'bad'}
async function flush(){
 if(busy||!Object.keys(pend).length)return;busy=true;const q=pend;pend={};let ok=true;
 try{const r=await fetch('/api/set',{method:'POST',body:new URLSearchParams(q),signal:AbortSignal.timeout(3000)});ok=r.ok}
 catch(e){ok=false}
 online(ok);busy=false;if(!ok){pend={...q,...pend};setTimeout(flush,1000)}else setTimeout(flush,40)}
function set(o){Object.assign(S,o);Object.assign(pend,o);lastEdit=Date.now();draw();flush()}
async function poll(){
 if(!busy&&!demo&&!Object.keys(pend).length&&Date.now()-lastEdit>1500)
  try{const t=Date.now(),r=await fetch('/api/state',{signal:AbortSignal.timeout(3000)}),j=await r.json();if(lastEdit<t){S=j;draw()}online(true)}catch(e){online(false)}
 setTimeout(poll,2000)}

// ---- controls
function bind(id,fn){for(const e of[$(id),$(id+'N')])e.addEventListener('input',()=>{const v=parseFloat(e.value);if(S&&isFinite(v)){stop();fn(clamp(v,+e.min,+e.max))}})}
const isTo=()=>Math.abs(w180(S.obs-S.radial))>90;
const radialFor=(dots,to)=>w360(to?S.obs+180+dots*2:S.obs-dots*2);
bind('obs',v=>set({obs:v}));bind('radial',v=>set({radial:v}));
bind('dev',v=>set({radial:radialFor(v,isTo())}));
bind('dots5',v=>set({dots:v}));
for(const k of['level','lamp','gain','trim'])bind(k,v=>set({[k]:v}));
const click=(id,fn)=>$(id).addEventListener('click',e=>{if(S){stop();fn(e.target.dataset.v)}});
click('mode',v=>v&&set({mode:v}));
click('tofrom',v=>{if(v&&(v=='to')!=isTo())set({radial:radialFor(clamp(w180(isTo()?S.radial+180-S.obs:S.obs-S.radial)/2,-45,45),v=='to')})});
click('sync',()=>set({obs:Math.round(S.radial)%360}));
click('a',()=>set({a:S.a?0:1}));click('b',()=>set({b:S.b?0:1}));click('cal',()=>set({cal:S.cal?0:1}));
click('save',()=>{set({save:1});delete S.save;$('save').textContent='Calibration saved';setTimeout(()=>$('save').textContent='Save calibration',2000)});

// ---- demos: run in the browser, 10 steps per second
function stop(){if(demo){clearInterval(demo);demo=null;draw()}}
function run(init,step,sec){stop();const t0=Date.now();set({cal:0,a:1,b:1,level:100,...init});
 demo=setInterval(()=>{if(busy)return;const t=(Date.now()-t0)/1000;if(t>=sec){step(sec);stop()}else step(t)},100);draw()}
// Flying the OBS course past the station, 0.4 NM right of the inbound track
click('dPass',()=>run({mode:'vor',radial:w360(S.obs+180)},t=>{
 const y=(t-15)*.4,x=.4;set({radial:Math.round(w360(S.obs+Math.atan2(x,y)*180/Math.PI)*10)/10,level:Math.hypot(x,y)<.7?40:100})},30));
click('dSweep',()=>run({mode:'vor',radial:0},t=>set({radial:Math.round(t*60)/10%360}),60));
click('dLoc',()=>run({mode:'loc',dots:5},t=>set({dots:Math.round(100*(t<4?5:6*Math.exp(-(t-4)/4)*Math.cos((t-4)/3)-(t<6?(6-t)/2:0)))/100}),24));
click('dStop',()=>{});
poll();
</script></body></html>
)HTML";
