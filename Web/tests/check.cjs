const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const engine = fs.readFileSync('Web/zhest/engine.js','utf8');
const app = fs.readFileSync('Web/zhest/app.js','utf8');
const Tin = new Function(engine+'\nreturn TinEngine')();
const patch = [0,1,1,2,145,.44,160,0,54,1,0,5,-8,0,4,0,0];
function exercise(rate){
 const messages=[];
 const e = new Tin(rate,m=>messages.push(m));
 const run = seconds=>{const out=new Float32Array(Math.round(seconds*rate));e.fill(out);return out};
 const setup = p=>e.msg({patch:p,volume:-8});
 const on = (note=60,vel=90)=>e.msg({note,vel});
 const reset = ()=>e.msg({left:180,revision:e.revision+1});
 const used = ()=>180*rate-e.left;
 setup(patch);
 run(300);
 assert.equal(used(),0);
 assert.equal(messages.length,0);
 on();on(64);on(67);
 assert.ok(run(1).some(x=>x!==0));
 assert.equal(used(),rate);
 on(60,0);on(64,0);on(67,0);
 run(.3);
 assert.ok(Math.abs(used()-rate*1.16)<=1.01);
 const before=used(), reports=messages.length;
 run(3);
 assert.equal(used(),before);
 assert.equal(messages.length,reports);
 assert.equal(messages.at(-1).remaining,e.left/rate);
 reset();
 const silent=patch.slice();silent[5]=0;
 setup(silent);on();run(.5);
 const decay=used();
 assert.ok(Math.abs(decay-rate*.147)<=2);
 run(1);assert.equal(used(),decay);
 on(60,0);run(.1);reset();setup(patch);
 // Schedule isolated events, with a rest at the beginning and in the middle.
 e.msg({score:[[patch,[[864,60,80],[1728,60,0],[3456,62,90],[4320,62,0]]]],length:3});
 run(.5);assert.equal(used(),0);
 run(2.6);
 assert.ok(Math.abs(used()-rate*1.32)<=2.1);
 assert.ok(messages.some(m=>m.ended));
 reset();on();run(.2);reset();assert.equal(used(),0);
 run(.1);assert.equal(used(),rate*.1);
 e.msg({left:16.2,drain:true,revision:9});
 run(.25);
 assert.ok(e.offset!==0);
 const low=e.left;
 e.msg({left:16.2,drain:true,revision:10});
 assert.equal(e.left,low);
 run(16);assert.equal(e.left,0);
 assert.equal(messages.at(-1).dead,true);
 on();assert.ok(run(.25).every(x=>x===0));
 reset();run(.2);assert.equal(used(),0);
 on();assert.ok(run(.1).some(x=>x!==0));
 console.log('PASS idle, polyphony, tails, silent sustain, rests, recharge, depletion @ '+rate);
}
for(const rate of [44100,48000,96000])exercise(rate);
// Drive the actual UI in both sound paths. No real audio devices or timers needed.
async function interfaceTest(worklet){
 let node, Processor, clock=0;
 const events={},elements={};
 const element=()=>({style:{},dataset:{},classList:{add(){},remove(){},toggle(){},contains(){return false}},
  children:[],append(b){this.children.push(b)},replaceChildren(){this.children=[]},
  setAttribute(){},getAttribute(){},querySelector(){return element()}});
 class Context {
  constructor(){this.sampleRate=48000;if(worklet)this.audioWorklet={addModule:async()=>{}}}
  resume(){} createScriptProcessor(){return node={connect(){}}}
 }
 class Worklet {
  constructor(){
   const p=new Processor();
   this.port={postMessage:m=>p.port.onmessage({data:m})};
   p.port.postMessage=m=>this.port.onmessage({data:m});
   node=this;this.fill=buffer=>p.process([],[[buffer]]);
  }
  connect(){}
 }
 const env=vm.createContext({AudioContext:Context,AudioWorkletNode:Worklet,
  document:{documentElement:{lang:'ru'},body:element(),createElement:element,querySelectorAll:()=>[],
   querySelector:s=>elements[s]??=element(),addEventListener:(name,fn)=>events[name]=fn},
  addEventListener:(name,fn)=>events[name]=fn,Date:{now:()=>clock},clearTimeout(){},setTimeout(){},setInterval(){}});
 env.window=env;
 const js=src=>vm.runInContext(src,env);
 if(worklet)vm.runInNewContext(engine,{AudioWorkletProcessor:class {port={}},sampleRate:48000,registerProcessor:(name,c)=>Processor=c});
 js(engine);js(app);
 const fill=n=>{const b=new Float32Array(n);if(worklet)node.fill(b);else node.onaudioprocess({outputBuffer:{getChannelData:()=>b}})};
 js('key(0,true)');await new Promise(resolve=>setImmediate(resolve));
 fill(48000);assert.equal(js('remaining()'),179);
 events.blur();fill(48000);const remaining=js('remaining()');
 assert.ok(Math.abs(remaining-178.84)<.001);
 clock+=600000;events.visibilitychange();fill(48000);
 assert.equal(js('remaining()'),remaining);
 js('charge(180);recv({revision:0,remaining:0,dead:true})');
 assert.equal(js('remaining()'),180);
 assert.equal(js('dead'),false);
 assert.equal(elements['#charge'].textContent,'100%');
 console.log('PASS '+(worklet?'AudioWorklet':'ScriptProcessor')+' UI simulation, tab change and delayed messages');
}
interfaceTest(true).then(()=>interfaceTest(false)).catch(e=>{console.error(e);process.exitCode=1});
