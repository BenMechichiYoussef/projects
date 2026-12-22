// Page web du robot (servie par l'ESP32). Le calcul d'etalonnage (ajustement du modele de camera par
// moindres carres) se fait dans le navigateur.
#pragma once
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>TRACK'TEUR</title>
<style>
body{font-family:system-ui,sans-serif;margin:6px;background:#14211b;color:#eee8d8;font-size:14px}
h3{margin:4px 0}.row{display:flex;flex-wrap:wrap;gap:6px}
.v{flex:1 1 300px;max-width:480px}.v canvas{cursor:crosshair;width:100%;background:#000;display:block;border:1px solid #445}
.v div{font-size:12px;color:#aab}
button{padding:9px 12px;margin:2px;font-size:14px;border:0;border-radius:5px;background:#c9d3cf}
.stop{background:#d9442b;color:#fff;font-weight:bold;font-size:18px;padding:14px 30px}
.go{background:#f2b51d;font-weight:bold}
pre{background:#0b1611;padding:6px;margin:4px 0;white-space:pre-wrap;font-size:13px}
details{background:#1d2e26;margin:6px 0;padding:4px 8px;border-radius:6px}summary{cursor:pointer;font-weight:bold;padding:4px}
input{width:72px;font-size:14px}label.p{display:inline-block;margin:3px 10px 3px 0}
table{border-collapse:collapse;font-size:12px}td,th{border:1px solid #445;padding:2px 5px;text-align:right}
.ok{color:#7f7}.bad{color:#f77}small{color:#aab}
</style></head><body>
<h3>TRACK'TEUR <small id="pid"></small></h3>
<div class="row">
 <div class="v"><canvas id="c1" width="320" height="240"></canvas><div>Vue camera</div></div>
 <div class="v"><canvas id="c2" width="320" height="240"></canvas><div>Vue traitee :
  <select id="pm"><option value="0">luminance - fond local</option><option value="1">masque des taches</option></select></div></div>
</div>
<div><button class="stop" onclick="cmd('stop')">STOP</button>
<button class="go" onclick="cmd('aim')">VISER</button><button class="go" onclick="cmd('follow')">SUIVRE</button>
<button onclick="cmd('aexp')">Exposition auto</button>
<label><input type="checkbox" id="live" checked>images</label><button onclick="save()">Enregistrer les reglages</button>
<button onclick="if(confirm('Revenir aux reglages par defaut ? (le robot redemarre)'))fetch('/cmd?m=factory')">Reglages par defaut</button></div>
<div><small>Cliquer sur une lumiere dans l'image pour la choisir (cercle cyan).</small>
<button onclick="fetch('/cmd?m=unpick')">Choix automatique</button> <span id="lkst"></span></div>
<pre id="st">connexion...</pre>
<details open><summary>Mesures de l'essai</summary>
<button onclick="fetch('/cmd?m=streset')">Remettre a zero</button>
<pre id="tst"></pre></details>
<details><summary>Pistes suivies</summary><div id="cands"></div>
<small>Raison : - acceptee, h historique trop court, m ne clignote pas a la frequence, f forme, l pas assez lumineuse, s score faible.
Vert = cible, jaune = piste, gris = tache, rouge pointille = tache trop grande (mur, fenetre).</small></details>
<details><summary>Etalonnage (positions connues -> modele de camera)</summary>
<small>Position de la source par rapport a l'objectif (m) : Z devant, X a droite, h hauteur au-dessus du sol.
Robot immobile, source allumee, puis "Mesurer". Varier Z, X et h (au moins 12 points).</small><br>
Z <input id="cz" value="1.0"> X <input id="cx" value="0"> h <input id="ch" value="0.5">
<button onclick="calMeasure()">Mesurer ce point</button> <span id="calst"></span>
<div id="calt"></div>
<div>Liberer : <label><input type="checkbox" id="o_fy">fy separe</label> <label><input type="checkbox" id="o_c">centre cx cy</label>
<label><input type="checkbox" id="o_k1" checked>k1</label> <label><input type="checkbox" id="o_k2">k2</label>
<label><input type="checkbox" id="o_roll" checked>roulis</label> <label><input type="checkbox" id="o_yaw" checked>lacet</label>
<label><input type="checkbox" id="o_hc">hauteur camera</label> <label><input type="checkbox" id="o_fish">modele fisheye</label></div>
<button onclick="fitCal()">Ajuster le modele</button><button onclick="applyFit()">Appliquer et enregistrer</button>
<button onclick="exportCal()">Exporter CSV</button><button onclick="if(confirmClear())clearCal()">Effacer les points</button>
<pre id="fitres"></pre></details>
<details><summary>Tests moteurs (robot sur cales !)</summary>
duree <input id="ms" value="800"> ms<br>
<button onclick="cmd('lf')">G avant</button><button onclick="cmd('lb')">G arriere</button>
<button onclick="cmd('rf')">D avant</button><button onclick="cmd('rb')">D arriere</button><br>
<button onclick="cmd('fwd')">Avancer</button><button onclick="cmd('back')">Reculer</button>
<button onclick="cmd('tl')">Tourner G</button><button onclick="cmd('tr')">Tourner D</button></details>
<details><summary>Test de la zone morte des moteurs</summary>
<small>Plus petit PWM qui fait bouger le robot. Le PWM monte jusqu'a ce que la camera voie le decor bouger (robot au sol) ou qu'on clique <b>Ca bouge !</b></small><br>
mouvement <select id="zmm"><option value="0">rotation droite</option><option value="1">rotation gauche</option><option value="2">avancer</option><option value="3">roues gauches seules</option><option value="4">roues droites seules</option></select>
PWM de depart <input id="zp0" value="60"> pas <input id="zdp" value="5"> palier <input id="zms" value="400"> ms<br>
<button class="go" onclick="zmStart()">Lancer le test</button><button class="stop" style="font-size:16px;padding:10px 18px" onclick="fetch('/cmd?m=zmok')">Ca bouge !</button>
<pre id="zmst"></pre>
<button onclick="zmApply('pwmmin',0)">pwmmin = resultat</button><button onclick="zmApply('pwmstep',20)">pwmstep = resultat + 20</button>
<button onclick="zmHist=[];localStorage.setItem('trk_zm','[]');showZm()">Effacer l'historique</button>
<div id="zmh"></div></details>
<div id="pa"></div>
<script>
var zmHist=JSON.parse(localStorage.getItem('trk_zm')||'[]'),zmLast=-1,zmWas=0;
var ZMN=['rotation droite','rotation gauche','avancer','roues gauches seules','roues droites seules'];
function zmStart(){zmWas=1;fetch('/cmd?m=zm&mode='+$('zmm').value+'&p0='+$('zp0').value+'&dp='+$('zdp').value+'&zms='+$('zms').value)}
function zmApply(n,add){if(zmLast<0){alert('Pas encore de resultat');return}var v=Math.min(255,zmLast+add);fetch('/set?n='+n+'&v='+v).then(function(){P[n]=v;var i=$('p_'+n);if(i)i.value=v;alert(n+' = '+v+' (pensez a Enregistrer les reglages)')})}
function showZm(){var h='<table><tr><th>#</th><th>mouvement</th><th>PWM de demarrage</th><th>detecte par</th><th>heure</th></tr>';
 zmHist.forEach(function(z,i){h+='<tr><td>'+(i+1)+'</td><td>'+z.m+'</td><td>'+(z.p>0?z.p:'aucun mouvement')+'</td><td>'+z.by+'</td><td>'+z.t+'</td></tr>'});
 $('zmh').innerHTML=h+'</table>'}
function zmStatus(){var z=S.zm;if(!z)return;var t='';
 if(z.on)t='EN COURS : '+ZMN[z.mode]+'   PWM '+(z.pwm>0?z.pwm:'0 (mesure du bruit)')+'   mouvement image '+f(z.mot,2)+(z.thr>0?' (seuil '+f(z.thr,2)+')':'');
 else if(z.found>0)t='Resultat : '+ZMN[z.mode]+' -> le robot demarre a PWM '+z.found+(z.auto?' (vu par la camera)':' (clic)');
 else t='Pas de test en cours';
 $('zmst').textContent=t;
 if(zmWas==1&&z.on)zmWas=2;
 if(zmWas==2&&!z.on){zmWas=0;zmLast=z.found;
  zmHist.push({m:ZMN[z.mode],p:z.found,by:z.found>0?(z.auto?'camera':'clic'):'-',t:new Date().toLocaleTimeString()});localStorage.setItem('trk_zm',JSON.stringify(zmHist));showZm()}
 if(!z.on&&z.found>0)zmLast=z.found}
var S={},P={},calPts=JSON.parse(localStorage.getItem('trk_cal')||'[]'),fitM=null;
var c1=document.getElementById('c1'),c2=document.getElementById('c2'),g1=c1.getContext('2d'),g2=c2.getContext('2d');
var im1=null,im2=null;
function $(i){return document.getElementById(i)}
function f(x,d){return Number(x).toFixed(d)}
function cmd(m){fetch('/cmd?m='+m+'&ms='+$('ms').value)}
function pickAt(e){var c=e.currentTarget,r=c.getBoundingClientRect();var u=(e.clientX-r.left)*320/r.width,v=(e.clientY-r.top)*240/r.height;fetch('/cmd?m=pick&u='+u.toFixed(1)+'&v='+v.toFixed(1))}
c1.addEventListener('click',pickAt);c2.addEventListener('click',pickAt);
function save(){fetch('/save').then(function(){alert('Reglages enregistres dans le robot')})}
function confirmClear(){return window.confirm('Effacer tous les points ?')}
async function img(url){try{var r=await fetch(url+(url.indexOf('?')<0?'?':'&')+'t='+Date.now());if(r.status!=200)return null;return await createImageBitmap(await r.blob())}catch(e){return null}}
var turn=0;
async function imgLoop(){
 if(!$('live').checked){draw();setTimeout(imgLoop,300);return}
 if(turn==0){var b=await img('/raw.jpg');if(b)im1=b}else{var b2=await img('/proc.jpg?m='+$('pm').value);if(b2)im2=b2}
 turn^=1;draw();setTimeout(imgLoop,60);
}
function overlay(g,k){
 var W=320,H=240;g.lineWidth=1;
 g.strokeStyle='rgba(255,255,255,.35)';g.beginPath();g.moveTo(W/2,0);g.lineTo(W/2,H);g.stroke();
 if(P.vstop){g.strokeStyle='rgba(0,255,120,.6)';g.setLineDash([6,3]);g.beginPath();g.moveTo(0,P.vstop*H);g.lineTo(W,P.vstop*H);g.stroke();if(P.backon>0.5&&P.vback){g.strokeStyle='rgba(255,60,60,.6)';g.beginPath();g.moveTo(0,P.vback*H);g.lineTo(W,P.vback*H);g.stroke();}g.setLineDash([]);}
 (S.blobs||[]).forEach(function(b){g.strokeStyle=b[4]?'#f44':'#888';if(b[4])g.setLineDash([3,3]);g.strokeRect(b[0]-1,b[1]-1,b[2]-b[0]+3,b[3]-b[1]+3);g.setLineDash([])});
 (S.cand||[]).forEach(function(c){var t=(c.id==S.tid&&S.ok);g.strokeStyle=t?'#3f3':'#fd3';g.lineWidth=t?2:1;
  var r=Math.max(6,c.s*2+4);g.beginPath();g.arc(c.u,c.v,r,0,7);g.stroke();
  g.fillStyle=t?'#3f3':'#fd3';g.font='10px sans-serif';g.fillText(c.id+' '+f(c.sc,2)+' '+c.w+' m'+f(c.m,2),c.u+r+2,c.v-2)});
 if(S.lk){g.strokeStyle='#0ff';g.lineWidth=2;if(S.lk>=2)g.setLineDash([4,3]);g.beginPath();g.arc(S.lku,S.lkv,16,0,7);g.stroke();g.setLineDash([]);g.lineWidth=1;}
 if(S.ok){g.strokeStyle='#3f3';g.lineWidth=1;g.beginPath();g.moveTo(S.u-12,S.v);g.lineTo(S.u+12,S.v);g.moveTo(S.u,S.v-12);g.lineTo(S.u,S.v+12);g.stroke();}
}
function draw(){
 g1.fillStyle='#000';g1.fillRect(0,0,320,240);if(im1)g1.drawImage(im1,0,0,320,240);overlay(g1,1);
 g2.fillStyle='#000';g2.fillRect(0,0,320,240);if(im2){g2.imageSmoothingEnabled=false;g2.drawImage(im2,0,0,320,240)}overlay(g2,2);
}
async function stLoop(){
 try{S=await (await fetch('/status')).json();
  $('pid').textContent='capteur '+(S.pid=='3660'?'OV3660':S.pid=='0026'?'OV2640':'0x'+S.pid);
  var t='ETAT : '+S.state+'   '+S.msg+'\n';
  t+='Images/s '+f(S.fps,1)+'  traitement '+S.proc+' ms  exposition '+S.expo+(S.aexp?' (reglage...)':'')+'\n';
  if(S.ok){t+='CIBLE '+S.tid+' : u='+f(S.u,1)+' v='+f(S.v,1)+'  score '+f(S.score,2)+'  modulation '+f(S.mod,2)+(S.fest>0?'  frequence mesuree '+f(S.fest,2)+' Hz':'')+'\n';
   t+='cap '+f(S.psi,1)+' deg   elevation '+f(S.gamma,1)+' deg   distance '+(S.range>0?f(S.range,2)+' m (+/- '+f(S.sigma,2)+', '+S.rsrc+')':'inconnue')+'\n';}
  else t+='Pas de cible\n';
  t+='Ultrason : '+(S.us>0?f(S.us,2)+' m':'pas de mesure')+'\n';
  t+='Moteurs G '+f(S.l,2)+'  D '+f(S.r,2);
  $('st').textContent=t;try{zmStatus()}catch(e){}
  if(S.tst){var T=S.tst,x='';
   x+='Duree active '+f(T.act,0)+' s   cible vue '+f(T.pct,0)+' % du temps   (freq '+f(T.fq,1)+' Hz, exposition '+S.expo+')\n';
   x+='Pertes de plus de 0,5 s : '+T.loss+(T.gap?' (une en cours)':'')+'   retrouvee en '+(T.back?'moyenne '+f(T.re,1)+' s, max '+f(T.remax,1)+' s':'-')+'   coupures courtes : '+T.short+'\n';
   x+='Changements de cible (saut vers une autre lumiere) : '+T.sw+'   reaccrochages automatiques : '+T.rl+'\n';
   x+='Recherches : '+T.srch+'   arrets PERDU : '+T.lost+'\n';
   x+='Distance en SUIVI : '+(T.dm>0?'moyenne '+f(T.dm,2)+' m, minimum '+f(T.dmin,2)+' m':'-');
   $('tst').textContent=x;}
  $('lkst').textContent=S.lk==1?'cible CHOISIE (verrouillee) : piste '+S.tid:S.lk==2?'cible choisie : recherche autour du dernier point...':S.lk==3?'cible choisie perdue : recherche automatique dans toute l image...':'choix automatique';
  var h='<table><tr><th>id</th><th>u</th><th>v</th><th>taille</th><th>modulation</th><th>score</th><th>raison</th><th>vues</th></tr>';
  (S.cand||[]).forEach(function(c){h+='<tr class="'+(c.id==S.tid&&S.ok?'ok':'')+'"><td>'+c.id+'</td><td>'+f(c.u,1)+'</td><td>'+f(c.v,1)+'</td><td>'+f(c.s,1)+'</td><td>'+f(c.m,2)+'</td><td>'+f(c.sc,2)+'</td><td>'+c.w+'</td><td>'+c.h+'</td></tr>'});
  $('cands').innerHTML=h+'</table>';
 }catch(e){}
 setTimeout(stLoop,150);
}
async function loadParams(){
 var a=await (await fetch('/params')).json();var d=$('pa');d.innerHTML='';var groups={};
 a.forEach(function(p){P[p.n]=p.v;if(!groups[p.g]){var de=document.createElement('details');de.innerHTML='<summary>Reglages : '+p.g+'</summary>';d.appendChild(de);groups[p.g]=de}
  var l=document.createElement('label');l.className='p';l.title=p.l;l.innerHTML='<b>'+p.n+'</b> ';var i=document.createElement('input');i.value=p.v;i.id='p_'+p.n;
  i.onchange=function(){i.value=String(i.value).replace(',','.');fetch('/set?n='+p.n+'&v='+i.value);P[p.n]=parseFloat(i.value)};l.appendChild(i);
  var s=document.createElement('small');s.textContent=' '+p.l+' ['+p.mn+' ; '+p.mx+']';l.appendChild(s);groups[p.g].appendChild(l);groups[p.g].appendChild(document.createElement('br'))});
}
// ------------------------------------------------ etalonnage
function saveCal(){localStorage.setItem('trk_cal',JSON.stringify(calPts));showCal()}
function clearCal(){calPts=[];saveCal()}
function showCal(){var h='<table><tr><th>#</th><th>Z</th><th>X</th><th>h</th><th>u</th><th>v</th><th>ecart-type</th><th>n</th><th>residu px</th><th>dist. predite</th><th></th></tr>';
 calPts.forEach(function(p,i){h+='<tr><td>'+(i+1)+'</td><td>'+p.Z+'</td><td>'+p.X+'</td><td>'+p.h+'</td><td>'+f(p.u,1)+'</td><td>'+f(p.v,1)+'</td><td>'+f(p.su,2)+' / '+f(p.sv,2)+'</td><td>'+p.n+'</td><td>'+(p.res!=null?f(p.res,2):'')+'</td><td>'+(p.dp!=null?f(p.dp,3):'')+'</td><td><button onclick="calPts.splice('+i+',1);saveCal()">x</button></td></tr>'});
 $('calt').innerHTML=h+'</table>'}
async function calMeasure(){
 function num(id){return parseFloat(String($(id).value).replace(',','.'))}
 var Z=num('cz'),X=num('cx'),hh=num('ch');
 if(!isFinite(Z)||!isFinite(X)||!isFinite(hh)||Z<=0){$('calst').textContent='valeurs Z, X, h invalides';return}
 if(hh>3){$('calst').textContent='h doit etre en metres (ex. 0.10), pas en cm';return}
 $('calst').textContent='mesure...';await fetch('/cmd?m=cal&n=30');
 await new Promise(function(r){setTimeout(r,400)});
 for(var k=0;k<80;k++){await new Promise(function(r){setTimeout(r,200)});
  if(!S.cal.on){break}$('calst').textContent='mesure... '+S.cal.cnt+'/'+S.cal.n}
 if(S.cal.cnt<10){$('calst').textContent='ECHEC : cible vue seulement '+S.cal.cnt+' fois';return}
 if(S.cal.su>1.5||S.cal.sv>1.5)$('calst').textContent='attention : position instable ('+f(S.cal.su,1)+' / '+f(S.cal.sv,1)+' px)';
 else $('calst').textContent='ok';
 calPts.push({Z:Z,X:X,h:hh,u:S.cal.u*320/S.W,v:S.cal.v*240/S.H,su:S.cal.su,sv:S.cal.sv,n:S.cal.cnt});saveCal()}
function exportCal(){var t='Z;X;h;u;v;su;sv;n\n';calPts.forEach(function(p){t+=[p.Z,p.X,p.h,f(p.u,2),f(p.v,2),f(p.su,2),f(p.sv,2),p.n].join(';')+'\n'});
 var a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'text/csv'}));a.download='etalonnage.csv';a.click()}
// modele : identique a geometry.h
function project(m,X,h,Z){
 var Y=h-m.hc,cy=Math.cos(m.yaw0),sy=Math.sin(m.yaw0);
 var x2=X*cy-Z*sy,z2=X*sy+Z*cy,y2=Y;
 var cp=Math.cos(m.pitch),sp=Math.sin(m.pitch);
 var y1=y2*cp-z2*sp,z1=y2*sp+z2*cp,x1=x2;
 var cr=Math.cos(m.roll),sr=Math.sin(m.roll);
 var x=x1*cr+y1*sr,y=-x1*sr+y1*cr,z=z1;
 if(z<=1e-4)return null;
 var xn=x/z,yn=-y/z,r=Math.sqrt(xn*xn+yn*yn),s;
 if(r<1e-9)s=1;else if(m.fisheye){var a=Math.atan(r),a2=a*a;s=a*(1+m.k1*a2+m.k2*a2*a2)/r}else{var r2=r*r;s=1+m.k1*r2+m.k2*r2*r2}
 return [m.cx+m.fx*xn*s,m.cy+m.fy*yn*s]}
function ray(m,u,v){ // pixel -> elevation et cap (inverse numerique simple, comme le robot)
 var xd=(u-m.cx)/m.fx,yd=(v-m.cy)/m.fy,rd=Math.sqrt(xd*xd+yd*yd),r=rd;
 for(var i=0;i<20&&rd>1e-9;i++){if(m.fisheye){var a=Math.atan(r),a2=a*a,F=a*(1+m.k1*a2+m.k2*a2*a2)-rd,dF=(1+3*m.k1*a2+5*m.k2*a2*a2)/(1+r*r);r-=F/dF}else{var r2=r*r,F2=r*(1+m.k1*r2+m.k2*r2*r2)-rd;r-=F2/(1+3*m.k1*r2+5*m.k2*r2*r2)}if(r<0)r=0}
 var xn=rd>1e-9?xd*r/rd:xd,yn=rd>1e-9?yd*r/rd:yd;
 var x=xn,y=-yn,z=1,cr=Math.cos(m.roll),sr=Math.sin(m.roll);
 var x1=x*cr-y*sr,y1=x*sr+y*cr,z1=z,cp=Math.cos(m.pitch),sp=Math.sin(m.pitch);
 var y2=y1*cp+z1*sp,z2=-y1*sp+z1*cp,x2=x1,cy=Math.cos(m.yaw0),sy=Math.sin(m.yaw0);
 var X=x2*cy+z2*sy,Z=-x2*sy+z2*cy;return {psi:Math.atan2(X,Z),gam:Math.atan2(y2,Math.sqrt(X*X+Z*Z))}}
var D2R=Math.PI/180;
function curModel(){return {fx:P.fx,fy:P.fy,cx:P.cx,cy:P.cy,k1:P.k1,k2:P.k2,fisheye:$('o_fish').checked?1:0,pitch:P.pitch*D2R,roll:P.roll*D2R,yaw0:P.yaw0*D2R,hc:P.hc}}
function freeList(){var L=['fx','pitch'];if($('o_fy').checked)L.push('fy');if($('o_c').checked){L.push('cx');L.push('cy')}
 if($('o_k1').checked)L.push('k1');if($('o_k2').checked)L.push('k2');if($('o_roll').checked)L.push('roll');if($('o_yaw').checked)L.push('yaw0');if($('o_hc').checked)L.push('hc');return L}
function setv(m,L,p){for(var i=0;i<L.length;i++)m[L[i]]=p[i];if(L.indexOf('fy')<0)m.fy=m.fx}
function resid(m,pts){var r=[];pts.forEach(function(q){var u=project(m,q.X,q.h,q.Z);if(!u){r.push(1e3,1e3)}else{r.push(u[0]-q.u,u[1]-q.v)}});return r}
function solve(A,b){var n=b.length,M=A.map(function(r,i){return r.concat([b[i]])});
 for(var c=0;c<n;c++){var p=c;for(var i=c+1;i<n;i++)if(Math.abs(M[i][c])>Math.abs(M[p][c]))p=i;var t=M[c];M[c]=M[p];M[p]=t;
  if(Math.abs(M[c][c])<1e-12)return null;for(var i2=0;i2<n;i2++){if(i2==c)continue;var k=M[i2][c]/M[c][c];for(var j=c;j<=n;j++)M[i2][j]-=k*M[c][j]}}
 return M.map(function(r,i){return r[n]/r[i]})}
function lm(m0,L,pts){ // Levenberg-Marquardt, jacobien numerique
 var m=Object.assign({},m0),p=L.map(function(k){return m[k]}),lam=1e-2;setv(m,L,p);var r=resid(m,pts),E=r.reduce(function(a,x){return a+x*x},0),J;
 for(var it=0;it<200;it++){J=[];for(var k=0;k<L.length;k++){var h=Math.max(1e-6,Math.abs(p[k])*1e-5),pp=p.slice();pp[k]+=h;var mm=Object.assign({},m);setv(mm,L,pp);var r2=resid(mm,pts);J.push(r2.map(function(x,i){return (x-r[i])/h}))}
  var n=L.length,A=[],g=[];for(var a=0;a<n;a++){A.push([]);var s=0;for(var i=0;i<r.length;i++)s+=J[a][i]*r[i];g.push(-s);for(var b=0;b<n;b++){var s2=0;for(var i3=0;i3<r.length;i3++)s2+=J[a][i3]*J[b][i3];A[a].push(s2)}}
  var improved=false;for(var tries=0;tries<10;tries++){var Ad=A.map(function(row,i){return row.map(function(x,j){return i==j?x*(1+lam):x})});var d=solve(Ad,g);if(!d)break;
   var pn=p.map(function(x,i){return x+d[i]}),mn=Object.assign({},m);setv(mn,L,pn);var rn=resid(mn,pts),En=rn.reduce(function(a,x){return a+x*x},0);
   if(En<E){p=pn;m=mn;r=rn;var dE=E-En;E=En;lam=Math.max(lam/3,1e-9);improved=true;break}lam*=4}
  if(!improved||E<1e-12)break}
 return {m:m,E:E,J:J,r:r,p:p}}
function fitCal(){
 var pts=calPts,L=freeList(),out='';
 if(pts.length<L.length+3){$('fitres').textContent='Il faut au moins '+(L.length+3)+' points pour '+L.length+' parametres libres ('+pts.length+' actuellement).';return}
 var m0=curModel(),R=lm(m0,L,pts),m=R.m,N=pts.length*2,dof=N-L.length,s2=R.E/Math.max(1,dof);
 // incertitudes : sqrt(diag((J^T J)^-1) * s2)
 var n=L.length,A=[];for(var a=0;a<n;a++){A.push([]);for(var b=0;b<n;b++){var s=0;for(var i=0;i<N;i++)s+=R.J[a][i]*R.J[b][i];A[a].push(s)}}
 var sd=[];for(var k=0;k<n;k++){var e=L.map(function(_,i){return i==k?1:0});var col=solve(A,e);sd.push(col?Math.sqrt(Math.abs(col[k])*s2):NaN)}
 out+='Erreur quadratique moyenne : '+f(Math.sqrt(R.E/N),2)+' px ('+pts.length+' points, '+n+' parametres)\n';
 L.forEach(function(k,i){var ang=(k=='pitch'||k=='roll'||k=='yaw0');out+=k+' = '+(ang?f(m[k]/D2R,2)+' deg':f(m[k],4))+'   +/- '+(ang?f(sd[i]/D2R,2):f(sd[i],4))+'\n'});
 if(L.indexOf('fy')<0)out+='fy = fx\n';
 out+='Champ horizontal approx. '+f(2*Math.atan(160/m.fx)/D2R,1)+' deg (au centre)\n';
 // controle : distance et cap predits a partir de (u,v) et de la hauteur connue
 var ed=[],ep=[];pts.forEach(function(q,i){var u=project(m,q.X,q.h,q.Z);q.res=u?Math.hypot(u[0]-q.u,u[1]-q.v):null;
  var a=ray(m,q.u,q.v),dh=q.h-m.hc,t=Math.tan(a.gam);q.dp=(Math.abs(dh)>0.05&&Math.abs(t)>0.01&&dh*t>0)?dh/t:null;
  var dt=Math.hypot(q.X,q.Z);if(q.dp!=null)ed.push((q.dp-dt)/dt);ep.push((a.psi-Math.atan2(q.X,q.Z))/D2R)});
 function rms(v){return v.length?Math.sqrt(v.reduce(function(a,x){return a+x*x},0)/v.length):NaN}
 out+='Distance (par la hauteur) : erreur relative RMS '+f(100*rms(ed),1)+' %   Cap : erreur RMS '+f(rms(ep),2)+' deg\n';
 // validation croisee : chaque point predit par un modele ajuste sans lui
 if(pts.length>=L.length+5){var lo=[];for(var j=0;j<pts.length;j++){var sub=pts.filter(function(_,i){return i!=j});var Rj=lm(m,L,sub);var u2=project(Rj.m,pts[j].X,pts[j].h,pts[j].Z);if(u2)lo.push(Math.hypot(u2[0]-pts[j].u,u2[1]-pts[j].v))}
  out+='Validation croisee (point retire puis predit) : erreur RMS '+f(rms(lo),2)+' px, max '+f(Math.max.apply(null,lo),2)+' px\n';
  if(rms(lo)>2*Math.sqrt(R.E/N)+0.5)out+='-> ecart important : trop de parametres libres pour ces points, ou un point faux. Verifiez les residus.\n'}
 fitM=m;showCal();$('fitres').textContent=out}
async function applyFit(){if(!fitM){alert('Ajustez d\'abord le modele');return}
 var v={fx:fitM.fx,fy:fitM.fy,cx:fitM.cx,cy:fitM.cy,k1:fitM.k1,k2:fitM.k2,fisheye:fitM.fisheye,pitch:fitM.pitch/D2R,roll:fitM.roll/D2R,yaw0:fitM.yaw0/D2R,hc:fitM.hc};
 for(var k in v){await fetch('/set?n='+k+'&v='+v[k])}await fetch('/save');await loadParams();alert('Modele applique et enregistre')}
showCal();showZm();loadParams();stLoop();imgLoop();
</script></body></html>)HTML";
