const $=s=>document.querySelector(s), all=s=>[...document.querySelectorAll(s)];
const play=$('#play'),low=$('#low'),keys=$('#keys'),panel=$('#hardware'),lid=$('dialog'),drain=$('#drain'),tip=$('#hint');
const ru=new Map(all('[data-en]').map(el=>[el,el.innerHTML]));
const patch=[0,1,1,2,145,.44,160,0,54,1,0,5,-8,0,4,0,0];
const notes=[60,62,64,65,67,69,71,72],letters='ASDFGHJK';
let en=false,skin=0,volume=-8,arp=0,bits=0,secondsLeft=180,revision=0,track=-1,context,node,send,queue=[],timer,dead=false;
const tr=(a,b)=>en?b:a;
const layouts=[
 [[171,160,48,49],[118,255,48,49],[224,255,48,49],[594,102,76,76,31],[469,95,110,110,50],[544,258,73,73],[516,186,210,46],[633,302,64,59],[347,273,40,40]],
 [[604,76,57,57],[604,163,57,57],[604,250,57,57],[184,238,86,86,34],[110,110,164,164,64],[483,250,73,73],[336,263,185,45],[623,307,75,51],[501,100,42,42]],
 [[90,218,55,96],[148,218,53,96],[207,218,55,96],[449,78,60,60,20],[530,221,116,116,47],[328,148,94,94],[572,61,110,71],[617,290,80,74],[362,259,42,42]]
];
function names(){
 return ['Waveform','Arpeggio','Bits','Release','Volume','Glitch · hold','Test note','Under the lid','Recharge']
}
function values(){
 return [['Pulse','Triangle','Noise','Saw'][patch[0]],['Off','Minor','Major','Fifth'][arp],['Off',8,4,2][bits],patch[6]+' ms',volume+' dB']
}
function hint(s,delay=1600){clearTimeout(timer);tip.textContent=s;if(delay)timer=setTimeout(()=>tip.textContent='',delay)}
function label(i){return names()[i]+(i<5?' · '+values()[i]:'')}
function info(){
 const n=$('#note span');
 n.textContent=skin===2?tr('Тут перезагрузка','Recharge here'):en?n.dataset.en:ru.get(n);

 $('#switchInfo').textContent=tr(['Верхняя меняет волну, нижняя левая — перебор, правая — разрядность.','Сверху вниз — волна, перебор, разрядность.','Слева направо — волна, перебор, разрядность.'],['Top changes the waveform. Bottom left cycles the arpeggio, bottom right changes bit depth.','Top to bottom — waveform, arpeggio, bit depth.','Left to right — waveform, arpeggio, bit depth.'])[skin]+tr(' Нажми на загнутый угол, чтобы заглянуть под крышку.',' Click the bent corner to peek under the lid.');
 $('#resetInfo').textContent=tr(['Жёлтая кнопка под лампочкой','Чёрная кнопка справа от шкалы','Чёрная кнопка под красной'],['The yellow button below the light','The black button beside the meter','The black button below the red one'])[skin]+tr(' вернёт 100% в любой момент.',' restores full charge at any time.');
 all('.cases button').forEach((b,i)=>b.setAttribute('aria-pressed',i===skin));
 [...panel.children].forEach((b,i)=>b.setAttribute('aria-label',label(i)));

}
function captions(){
 for(const [id,b] of [play,low].entries()){
  const on=track===id||(!id&&track>=0); b.classList.toggle('on',on);b.setAttribute('aria-pressed',on);
  const s=b.querySelector('span');s.textContent=on?tr('Остановить','Stop'):(en?s.dataset.en:ru.get(s))
 }
 drain.textContent=dead?tr('Перезагрузить','Recharge'):en?drain.dataset.en:ru.get(drain)
}
function language(v){
 en=v;document.documentElement.lang=en?'en':'ru';
 $('.discover').href='../index.html?lang='+document.documentElement.lang;
 $('.brand').href='../index.html?lang='+document.documentElement.lang;
 $('footer a[href*="bitreed/"]').href='../bitreed/index.html?lang='+document.documentElement.lang;
 document.title=tr('ЖЕСТЬ — 8-битный синтезатор для REAPER · Patch34','ZHEST — 8-bit synth for REAPER · Patch34');
 for(const [el,v] of ru)el.innerHTML=en?el.dataset.en:v;
 all('#languages button').forEach(b=>b.setAttribute('aria-pressed',b.lang===document.documentElement.lang));
 hint('');info();captions()
}
all('#languages button').forEach(b=>b.onclick=()=>{patch34Language.choose(b.lang);language(b.lang==='en')});
function recv(m){
 if(m.ended){track=-1;captions()}
 if(m.remaining!==undefined && m.revision===revision){
  secondsLeft=m.remaining;
  if(m.dead&&!dead)poweroff()
 }
 if(m.key){const k=notes.findIndex(n=>n%12===m.key%12);if(k>=0){const b=keys.children[k];b.classList.add('held');setTimeout(()=>{if(!pressed.has(k))b.classList.remove('held')},114)}}
}
const post=m=>send?send(m):queue.push(m);
function update(){if(context)post({patch:patch.slice(),volume});info();draw()}
function start(){
 if(!context){
  context=new (window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'});
  context.resume();
  (async()=>{
   try{
    await context.audioWorklet.addModule('engine.js?v=play125');
    node=new AudioWorkletNode(context,'zhest',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[1]});
    node.port.onmessage=e=>recv(e.data);send=m=>node.port.postMessage(m)
   }catch{
    const synth=new TinEngine(context.sampleRate,recv);node=context.createScriptProcessor(512,0,1);
    node.onaudioprocess=e=>synth.fill(e.outputBuffer.getChannelData(0));send=m=>synth.msg(m)
   }
   send({patch,volume});queue.forEach(send);queue=[];node.connect(context.destination)
  })();
 }else if(context.state!=='running')context.resume()
}
function remaining(){return secondsLeft}
function poweroff(){
 dead=true;secondsLeft=0;track=-1;captions();hint('Silence. Press the blinking button.',5000);draw()
}
function charge(seconds){
 start();secondsLeft=seconds;dead=false;
 // Ignore in-flight meter updates from before a recharge.
 post({left:seconds,revision:++revision,drain:seconds<180});captions();draw()
}
function demo(id){
 start();
 if(track===id||(!id&&track>=0)){post({stop:true});track=-1}
 else{
  if(id===1&&!dead)charge(Math.min(remaining(),16.2));
  if(dead){hint('Press the blinking button first');return}
  track=id;post({score:scores[id],length:id?35.556:17.778})
 }
 captions()
}
play.onclick=()=>demo(0);low.onclick=()=>{demo(1);if(track===1||dead)$('#tin').scrollIntoView({block:'center'})};
drain.onclick=()=>{
 if(dead){charge(180);hint('Alive again!')}
 else {charge(Math.min(remaining(),16.2));if(track<0)demo(1)}
};
document.addEventListener('visibilitychange',()=>{if(!document.hidden)draw()});
function draw(){
 const q=remaining()/180;
 if(!q&&!dead)return poweroff();
 const L=layouts[skin];
 let svg='';
 for(const i of [3,4]){
  const [x,y,,,r]=L[i],a=270*((i===3?Math.sqrt(patch[6]/3000):(volume+48)/48)-.5);
  svg+='<path stroke="#eee4be" stroke-linecap="round" stroke-width="'+Math.max(2,r*.065)+'" transform="translate('+x+' '+y+') rotate('+a+')" d="M0 '+(-r*.9)+'v'+(r*.36)+'"/>'
 }
 if(skin===0&&q){svg+='<g opacity="'+(q<.3?.65+.35*Math.sin(Date.now()*.007):.35+.65*q)+'"><circle cx="345" cy="209" r="18" fill="#ff3300" opacity=".24"/><circle cx="345" cy="209" r="10" fill="#ff3413"/><circle cx="343" cy="207" r="4" fill="#ffe9af"/></g>'}
 if(skin===1){
  const a=q<.3?-.52+.225*q/.3:-.295+.794*(q-.3)/.7;
  svg+='<path stroke="#341608" stroke-width="2" d="M'+(350+Math.tan(a)*92)+' 134L'+(350+Math.sin(a)*149)+' '+(226-Math.cos(a)*149)+'"/>'
 }
 if(skin===2)for(let i=0;i<10;i++)svg+='<rect x="'+(83+14.5*i)+'" y="72" width="'+11*Math.min(1,Math.max(0,q*10-i))+'" height="15" fill="'+(q<.3?'#fb5023':q<.5?'#ffb351':'#c7df72')+'" opacity=".82"/>';
 const ov=$('#overlay');if(ov.innerHTML!==svg)ov.innerHTML=svg;
 $('#charge').textContent=Math.ceil(100*q)+'%';$('.battery div').style.clipPath='inset(0 '+100*(1-q)+'% 0 0)';
 document.body.classList.toggle('weak',q<.3);panel.children[8].classList.toggle('dead',dead)
}
const pressed=new Set();
function key(k,on){
 if(on===pressed.has(k))return;
 if(on){start();if(k===1)clearTimeout(testTimer);pressed.add(k);if(dead)hint('Press the blinking button')}else pressed.delete(k);
 keys.children[k].classList.toggle('held',on);post({note:notes[k],vel:on?98:0})
}
function press(b,down,up){
 b.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();b.setPointerCapture(e.pointerId);down(e)};
 b.onlostpointercapture=()=>up();
 b.onkeydown=e=>{if(['Enter',' '].includes(e.key)){e.preventDefault();if(!e.repeat)down()}};
 b.onkeyup=e=>{if(['Enter',' '].includes(e.key)){e.preventDefault();up()}};
 b.onclick=e=>{if(e.detail===0){down();setTimeout(up,230)}}
}
letters.split('').forEach((letter,i)=>{
 const b=document.createElement('button');b.textContent=letter;keys.append(b);press(b,()=>key(i,true),()=>key(i,false))
});
window.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||lid.open||e.repeat)return;
 const k=letters.indexOf(e.code.replace(/^Key/,''));if(k>=0&&e.code.startsWith('Key'))key(k,true)
});
window.addEventListener('keyup',e=>{const k=letters.indexOf(e.code.slice(3));if(e.code.startsWith('Key')&&k>=0)key(k,false)});
window.addEventListener('blur',()=>{pressed.forEach(k=>key(k,false));if(context){post({glitch:false});post({note:62,vel:0})}all('#hardware .held').forEach(b=>b.classList.remove('held'))});
let testTimer;
function audition(){
 if(track>=0||pressed.size||dead)return;
 clearTimeout(testTimer);post({note:62,vel:92});testTimer=setTimeout(()=>post({note:62,vel:0}),420)
}
function change(i){
 start();
 if(i===0)patch[0]=(patch[0]+1)%4;
 if(i===1){arp=(arp+1)%4;patch[7]=+!!arp;patch[9]=[1,1,0,2][arp]}
 if(i===2){bits=(bits+1)%4;patch[13]=+!!bits;patch[14]=[4,8,4,2][bits]}
 update();hint(label(i));audition()
}
function choose(id){
 hint('');skin=id;
 const face=$('#tin img'), src=['board.7ab5d8652178542e.webp','radio.e7f1db378b64e08d.webp','deck.718421d28675c68b.webp'][id];
 if(face.getAttribute('src')!==src)face.src=src;
 $('#note').style.right=['7%','17%','28%'][id];
 panel.replaceChildren();
 layouts[id].forEach(([x,y,w,h],i)=>{
  const b=document.createElement('button');panel.append(b);
  b.style.cssText='left:'+x/6.8+'%;top:'+y/3.4+'%;width:'+w/6.8+'%;height:'+h/3.4+'%';
  if((i<3&&skin!==1)||i===6||i===7)b.className='square';
  b.onpointerenter=e=>{if(e.pointerType==='mouse')hint(label(i),0)};
  b.onpointerleave=()=>{if(!b.classList.contains('held'))hint('')};
  if(i<3)b.onclick=()=>change(i);
  if(i===3||i===4){
   b.className='knob';let y0,v0;
   const value=()=>i===3?Math.sqrt(patch[6]/3000):(volume+48)/48;
   function adjust(v){v=Math.min(1,Math.max(0,v));if(i===3)patch[6]=Math.round(3000*v*v);else volume=Math.round(v*96)/2-48;update();hint(label(i))}
   b.onpointerdown=e=>{start();b.setPointerCapture(e.pointerId);y0=e.clientY;v0=value()};
   b.onpointermove=e=>{if(b.hasPointerCapture(e.pointerId))adjust(v0+(y0-e.clientY)/(e.shiftKey?800:145))};
   b.onkeydown=e=>{if(['ArrowUp','ArrowDown'].includes(e.key)){e.preventDefault();adjust(value()+(e.key==='ArrowUp'?.04:-.04))}};
   b.onclick=e=>{if(e.detail===0)adjust(value()>=1?0:value()+.05)}
  }
  if(i===5||i===6)press(b,()=>{
   start();b.classList.add('held');hint(label(i));
   if(i===5){post({glitch:true});if(track<0&&!pressed.size){clearTimeout(testTimer);post({note:62,vel:92})}}
   else post({note:62,vel:95})
  },()=>{if(i===5)post({glitch:false});if(!pressed.has(1))post({note:62,vel:0});b.classList.remove('held');hint('')});
  if(i===7)b.onclick=()=>{settings();lid.showModal()};
  if(i===8)b.onclick=()=>{charge(180);hint('Good as new · 100%')}
 });
 info();draw()
}
function settings(){
 const box=lid.querySelector('section');box.replaceChildren();
 for(const [name,val,action] of [['Case',['Board','Radio','Tape'][skin],()=>choose((skin+1)%3)],...names().slice(0,3).map((n,i)=>[n,values()[i],()=>change(i)]),['Pulse width',[12.5,25,50,75][patch[1]]+'%',()=>{patch[1]=(patch[1]+1)%4;update()}]]){
  const line=document.createElement('div'),b=document.createElement('button');line.append(name,b);b.textContent=val;box.append(line);
  b.onclick=()=>{action();settings()}
 }
}
all('.cases button').forEach((b,i)=>b.onclick=()=>{choose(i);$('#tin').scrollIntoView({block:'center'})});
lid.onclick=e=>{if(e.target===lid&&e.target.getBoundingClientRect().top>e.clientY)lid.close()};
choose(0);language(document.documentElement.lang==='en');
setInterval(()=>{if(context&&!dead)draw()},100);
