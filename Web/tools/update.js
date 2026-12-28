function editPage(s) {
 const replacements=[
  ['Работает три минуты. Батарейка садится даже в тишине.', 'Три минуты игры на одном заряде. В паузах батарейка отдыхает.'],
  ['Работает три минуты. Две, если минуту думать, что сыграть.', 'Три минуты игры. Перерыв на кофе за счёт заведения.'],
  ['Runs for three minutes. Less if you spend two minutes reading this.', 'Three minutes of playing time. Coffee breaks are free.'],
  ['The battery drains even in silence.', 'Only the notes and their tails use power.'],
  ['Батарейка садится даже в тишине.', 'Заряд тратится, пока звучат ноты и их хвосты.'],
  ['Hear the last 16 seconds','Hear the battery run down'],
  ['Послушать последние 16 секунд','Послушать разряд'],
  ['href="ZHEST_1.2.4.zip"','href="https://github.com/patch-34/zhest/releases/download/v1.2.5/ZHEST_1.2.5.zip"'],
  ['JSFX 1.2.4 · ZIP · 8.3','JSFX 1.2.5 · ZIP · 8.4'],
  ['JSFX 1.2.4 · ZIP · 8,3','JSFX 1.2.5 · ZIP · 8,4']
 ];
 for(const [from,to] of replacements)s=s.replaceAll(from,to);
 s=s.replace(/(src|href)="(app|engine)\.js(?:\?v=[^"]*)?"/g,'$1="$2.js?v=play125"');
 if(!s.includes('src="app.js?v=play125"')||!s.includes('src="engine.js?v=play125"')||/drains even in silence|садится даже в тишине/.test(s))throw Error('Не удалось проверить страницу «Жести».');
 return s
}
// Preserve compressed data and ZIP metadata for every unrelated entry.
// Only read the small text files that we need. Never unpack paths to disk.
const encoder=new TextEncoder(), decoder=new TextDecoder('utf-8',{fatal:true,ignoreBOM:true});
const crcTable=Uint32Array.from({length:256},(_,i)=>{let n=i;for(let k=0;k<8;k++)n=(n>>>1)^((n&1)?0xedb88320:0);return n});
function crc(bytes){let c=-1;for(const b of bytes)c=(c>>>8)^crcTable[(c^b)&255];return (c^-1)>>>0}
const view=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
function ensure(ok,why='Не удалось прочитать ZIP. Нужен обычный архив сайта без пароля.'){if(!ok)throw Error(why)}
async function updateZip(bytes,engine,app) {
 const src=view(bytes), u16=i=>src.getUint16(i,true),u32=i=>src.getUint32(i,true);
 let tail=bytes.length-22;
 while(tail>=Math.max(0,bytes.length-65557)&&(u32(tail)!==0x06054b50 || tail+22+u16(tail+20)!==bytes.length))tail--;
 ensure(tail>=0&&u32(tail)===0x06054b50&&u32(tail+4)===0);
 const count=u16(tail+10),central=u32(tail+16);
 ensure(count>0&&count<65535&&central+u32(tail+12)===tail);
 const entries=[],names=new Map();
 let cursor=central;
 for(let n=0;n<count;n++){
  ensure(u32(cursor)===0x02014b50);
  const end=cursor+46+u16(cursor+28)+u16(cursor+30)+u16(cursor+32);
  const name=new TextDecoder().decode(bytes.subarray(cursor+46,cursor+46+u16(cursor+28)));
  const start=u32(cursor+42);
  ensure(start<central&&u32(start)===0x04034b50&&!(u16(cursor+8)&1));
  const pos=start+30+u16(start+26)+u16(start+28);
  const e={name,start,pos,method:u16(cursor+10),size:u32(cursor+24),packed:u32(cursor+20),sum:u32(cursor+16),header:bytes.slice(cursor,end)};
  ensure(pos+e.packed<=central);
  entries.push(e);names.set(name,e);cursor=end;
 }
 ensure(cursor===tail);
 const choices=entries.filter(e=>/(^|\/)zhest\/index\.html$/.test(e.name)&&!e.name.includes('__MACOSX/'));
 ensure(choices.length===1,'В ZIP нужна одна папка zhest с файлом index.html. Выбери архив всей полки.');
 const dir=choices[0].name.slice(0,-10), root=dir.slice(0,-6);
 const changes=new Map();
 async function edit(path,change){
  const e=names.get(path);
  ensure(e&&e.size<2000000&&entries.filter(i=>i.name===path).length===1,'Проверь файл '+path+' в архиве.');
  let raw=bytes.subarray(e.pos,e.pos+e.packed);
  if(e.method===8) {
   const reader=new Blob([raw]).stream().pipeThrough(new DecompressionStream('deflate-raw')).getReader();
   const out=new Uint8Array(e.size);let i=0;
   for(;;){const {value,done}=await reader.read();if(done)break;ensure(i+value.length<=out.length);out.set(value,i);i+=value.length}
   ensure(i===out.length);raw=out
  } else ensure(e.method===0);
  ensure(e.size===raw.length&&e.sum===crc(raw),'Повреждён файл '+path);
  const before=decoder.decode(raw),after=await change(before);
  if(before!==after)changes.set(e,encoder.encode(after))
 }
 async function script(name,source,expected){
  await edit(dir+name,async s=>{
   const text=s.replace(/\r\n/g,'\n').trimEnd()+'\n';
   if(text===source)return s;
   const digest=new Uint8Array(await crypto.subtle.digest('SHA-256',encoder.encode(text)));
   const hash=Array.from(digest,n=>n.toString(16).padStart(2,'0')).join('');
   ensure(hash===expected,'Файл '+name+' отличается от проверенной версии. Обновление остановлено, чтобы сохранить твои изменения.');
   return source
  })
 }
 await script('engine.js',engine,'2b50627e7b34667d0b10d2c6f28a8708587cfb1a60475e2960c307cff71900bf');
 await script('app.js',app,'8f32e806a9cd018a5ba696325b6ca4b8f76a030b5e849a7578243568a2db2110');
 await edit(dir+'index.html',editPage);
 if(names.has(root+'index.html'))await edit(root+'index.html',s=>s.replaceAll('href="zhest/ZHEST_1.2.4.zip"','href="https://github.com/patch-34/zhest/releases/download/v1.2.5/ZHEST_1.2.5.zip"'));
 if(!changes.size)return null;
 const chunks=[];let size=0;
 const add=b=>{chunks.push(b);size+=b.length;ensure(size<0xffffffff)};
 const sorted=entries.slice().sort((a,b)=>a.start-b.start);
 add(bytes.subarray(0,sorted[0].start));
 for(let i=0;i<sorted.length;i++){
  const e=sorted[i],end=sorted[i+1]?.start??central,c=view(e.header);
  ensure(e.pos+e.packed<=end);c.setUint32(42,size,true);
  if(!changes.has(e)){add(bytes.subarray(e.start,end));continue}
  const raw=changes.get(e),local=bytes.slice(e.start,e.pos),l=view(local),sum=crc(raw);
  for(const [v,off] of [[l,0],[c,2]]){
   v.setUint16(off+6,v.getUint16(off+6,true)&~14,true);
   v.setUint16(off+8,0,true);
   v.setUint32(off+14,sum,true);v.setUint32(off+18,raw.length,true);v.setUint32(off+22,raw.length,true)
  }
  add(local);add(raw)
 }
 const final=bytes.slice(tail);view(final).setUint32(16,size,true);
 for(const e of entries)add(e.header);
 add(final);
 return {zip:new Blob(chunks,{type:'application/zip'}),paths:[...changes.keys()].map(e=>e.name)}
}

