// Run from the repository root with Node 22.
const fs = require('node:fs');
const read = name => fs.readFileSync('Web/'+name,'utf8');
function build(engine,app,html,tools,ui){
 const jsString=s=>JSON.stringify(s).replaceAll('<','\\u003c');
 const installer=ui.replace('/* INSERT */',()=>tools+'\nconst engine='+jsString(engine)+',app='+jsString(app)+';\n');
 const base='https://unnecessary-instruments.patch34.workers.dev/zhest/';
 const previewApp=app.replaceAll("'../","'"+base+"../")
  .replace("src=['board.","src='"+base+"'+['board.")
  .replace("await context.audioWorklet.addModule('engine.js?v=play125');",
   "const url=URL.createObjectURL(new Blob([document.getElementById('engine-source').textContent],{type:'text/javascript'}));try{await context.audioWorklet.addModule(url)}finally{URL.revokeObjectURL(url)}");
 const play=html.replace(/<link rel="preload" href="app\.js[^>]*>/,'')
  .replace(/<script defer src="engine\.js[^\n]+/,'')
  .replace(/(href|src)="(?!https?:|#)([^"]+)"/g,(_,attr,path)=>attr+'="'+base+path+'"')
  .replace('</body>',()=>'<script id="engine-source">'+engine+'</script>\n<script src="'+base+'scores.js"></script>\n<script>'+previewApp+'</script>\n</body>');
 if(!play.includes("new AudioWorkletNode")||!play.includes("src='"+base+"'+['board."))throw Error('Unexpected player layout');
 return {'ZHEST_Update.html':installer,'ZHEST_Play.html':play}
}
function zip(files){
 const byte=x=>String.fromCharCode(x&255),short=x=>byte(x)+byte(x>>>8),word=x=>short(x)+short(x>>>16);
 const crcTable=Array.from({length:256},(_,i)=>{let n=i;for(let k=0;k<8;k++)n=(n>>>1)^((n&1)?0xedb88320:0);return n});
 function crc(s){let c=-1;for(let i=0;i<s.length;i++)c=(c>>>8)^crcTable[(c^s.charCodeAt(i))&255];return (c^-1)>>>0}
 let body='',central='';
 for(const [name,txt] of Object.entries(files)){
  const data=unescape(encodeURIComponent(txt));
  const h=short(20)+short(0x800)+short(0)+short(0)+short(46*512+12*32+29)+word(crc(data))+word(data.length)+word(data.length)+short(name.length)+short(0);
  central+=word(0x02014b50)+short(20)+h+short(0)+short(0)+short(0)+word(0)+word(body.length)+name;
  body+=word(0x04034b50)+h+name+data
 }
 const count=short(Object.keys(files).length);
 return body+central+word(0x06054b50)+word(0)+count+count+word(central.length)+word(body.length)+short(0)
}
const files=build(read('zhest/engine.js'),read('zhest/app.js'),read('zhest/index.html'),read('tools/update.js'),read('tools/template.html'));
fs.writeFileSync('Web/ZHEST_Web_Update.zip',zip(files),'latin1');
