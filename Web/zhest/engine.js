// Browser adaptation of ZHEST 1.2.5. All tracks share the demo battery.
const chords=[[0,4,7],[0,3,7],[0,7,12]].map(a=>a.map(n=>2**(n/12)));
function blep(t,d){
 if(t<d){t=t/d-1;return -t*t}
 if(t>1-d){t=(t-1)/d+1;return t*t}
 return 0
}
class TinEngine {
 constructor(rate,post){
  this.rate=rate; this.post=post;this.voices=[];this.tracks=[];this.time=0;this.left=180*rate;
  this.keys={};this.stuck=0;this.sag=0;this.prev=0;this.dc=0;this.held=0;this.phase=0;this.offset=0;this.recovery=0;
  this.block=Math.exp(-2*Math.PI*17/rate);this.gain=1;this.vol=1;this.end=0;
  this.revision=0;this.reported=this.left;this.reportingStep=Math.ceil(rate/20)
 }
 setup(t,p){
  t.p=p;t.width=[.125,.25,.5,.75][p[1]];t.amp=.58*10**(p[12]/20);t.steps=2**p[14]-1;
  t.step=1000/(this.rate*p[8]);t.attack=1000/(this.rate*p[3]);t.decay=(1-p[5])*1000/(this.rate*p[4]);t.chord=chords[p[9]]
 }
 msg(m){
  if(m.patch){
   this.setup(this.keys,m.patch);this.vol=10**((m.volume+8)/20);
   const t=this.tracks[0];if(t)this.lead(t);
  }
  if(m.left!==undefined){
   if(m.left>54){this.recovery=.065;this.initial=this.offset}
   this.revision=m.revision??this.revision;
   const requested=Math.round(Math.max(0,Math.min(180,m.left))*this.rate);
   this.left=m.drain?Math.min(this.left,requested):requested;
   if(!this.left)this.clear();
   this.report()
  }
  if(m.note!==undefined&&this.left)this.note(this.keys,m.note,m.vel);
  if(m.glitch!==undefined)this.stuck=+m.glitch;
  if(m.stop||m.score){
   this.stop();
   if(m.score&&this.left){
    this.tracks=m.score.map(([p,e])=>{
     const t={base:p,events:e,i:0,cc:0};this.setup(t,p);return t
    });
    this.lead(this.tracks[0]);this.time=0;this.end=Math.ceil(m.length*this.rate);
   }
  }
 }
 lead(t){const p=t.base.slice();for(const i of [0,1,7,9,13,14])p[i]=this.keys.p[i];p[6]*=this.keys.p[6]/160;this.setup(t,p)}
 stop(){
  this.tracks=[];this.end=0;
  for(const v of this.voices)if(v.t!==this.keys)v.release=v.env/(this.rate*.016)
 }
 clear(){this.voices=[];this.stop();this.held=this.prev=this.dc=this.offset=0}
 note(t,n,vel){
  if(n===-1){t.cc=vel/127;return}
  for(const v of this.voices)if(v.t===t&&v.release===null&&(v.n===n||(!t.p[2]&&vel)))v.release=v.env/Math.max(1,this.rate*t.p[6]*.001);
  if(!vel)return;
  if(this.voices.length>=32)this.voices.shift();
  this.voices.push({t,n,dp:440*2**((n-69)/12)/this.rate,phase:0,arp:0,seed:0x51d7,amp:vel/127,env:0,attack:true,release:null});
  if(t===this.tracks[0])this.post({key:n})
 }
 report(){
  this.reported=this.left;
  this.post({remaining:this.left/this.rate,revision:this.revision,dead:this.left===0})
 }
 fill(out){
  const r=this.rate;
  for(let i=0;i<out.length;i++){
   if(this.left<=0){out[i]=0;continue}
   if(this.end){
    const tick=this.time*1728/r;
    for(const t of this.tracks){
     let e=t.events[t.i];
     while(e&&e[0]<=tick){this.note(t,e[1],e[2]);e=t.events[++t.i]}
    }
    if(++this.time>=this.end){this.stop();this.post({ended:true})}
   }
   const age=180-this.left/r,weak=1-this.left/(54*r);
   if(weak>0){
    const wow=.47*Math.sin(3.39*age+.8*Math.sin(2.3*age))+.3*Math.sin(6.27*age)+.12*Math.sin(26.51*age);
    this.offset=weak*(.38+1.55*weak)*wow-1.8*weak**4-6*Math.max(0,(weak-.93)/.07)**3;
   }else if(this.recovery>0){
    this.offset=this.initial*.5*(1-Math.cos(Math.PI*this.recovery/.065));this.recovery-=1/r
   }else this.offset=0;
   const target=Math.max(this.stuck,this.tracks[0]?.cc||0);
   this.sag+=(target-this.sag)/(r*(target>this.sag?.34:.065));
   const bend=this.offset+this.sag*(-12+.34*Math.sin(35.814*age)+.09*Math.sin(107.442*age));
   let mix=0,sounding=false;
   for(let j=this.voices.length-1;j>=0;j--){
    const v=this.voices[j],t=v.t,p=t.p;
    if(v.release!==null){
     v.env-=v.release;if(v.env<=0){this.voices.splice(j,1);continue}
    }else if(v.attack){v.env+=t.attack;if(v.env>=1){v.env=1;v.attack=false}}
    else v.env=Math.max(p[5],v.env-t.decay);
    if(v.env>0&&v.amp>0)sounding=true;
    const off=bend+(p[10]?p[10]*.01*Math.sin(2*Math.PI*p[11]*age):0);
    let d=v.dp*(off?2**(off/12):1);
    if(p[7]){d*=t.chord[Math.floor(v.arp)];v.arp=(v.arp+t.step)%3}
    d=Math.min(.45,d);
    let s=0;const ph=v.phase;
    if(p[0]===0){const w=t.width;s=((ph<w?2:0)-2*w+blep(ph,d)-blep(ph<w?ph-w+1:ph-w,d))*.68}
    if(p[0]===1)s=1-4*Math.abs(ph-.5);
    if(p[0]===2){d=Math.min(.98,d*16);if(ph+d>=1)v.seed=(v.seed>>1)|(((v.seed^(v.seed>>1))&1)<<14);s=(v.seed&1)?.55:-.55}
    if(p[0]===3)s=2*ph-1-blep(ph,d);
    v.phase=ph+d>=1?ph+d-1:ph+d;
    if(p[13])s=Math.round((s+1)*t.steps*.5)*2/t.steps-1;
    mix+=s*v.env*v.amp*t.amp;
   }
   // Charge follows the union of active envelopes, including release.
   // The sequencer above must keep advancing through rests.
   if(sounding){
    if(--this.left===0){this.clear();this.report();out[i]=0;continue}
    if(this.reported-this.left>=this.reportingStep)this.report()
   }else if(this.reported!==this.left)this.report();
   this.phase+=Math.min(1,48000*2**(-4.6*this.sag)/r);
   if(this.phase>=1){this.phase--;this.held=mix}
   this.gain+=(this.vol-this.gain)/(.004*r);
   const raw=(mix+(this.held-mix)*this.sag)*this.gain;
   this.dc=raw-this.prev+this.block*this.dc;this.prev=raw;
   const a=Math.abs(this.dc);
   out[i]=(a<.78?this.dc:Math.sign(this.dc)*(.78+.2*(1-1/(1+5*(a-.78)))))*Math.min(1,this.left/(.012*r))
  }
 }
}
if(typeof AudioWorkletProcessor!=='undefined'){
 registerProcessor('zhest',class extends AudioWorkletProcessor{
  constructor(){super();this.engine=new TinEngine(sampleRate,m=>this.port.postMessage(m));this.port.onmessage=e=>this.engine.msg(e.data)}
  process(_,outputs){this.engine.fill(outputs[0][0]);return true}
 })
}
