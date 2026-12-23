const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib');
const m=require('./Panel.js')(),layout=require('./layout.json');
const dest=path.resolve(process.argv[2]||'Assets');
fs.mkdirSync(dest,{recursive:true});
const u32=n=>{const b=Buffer.alloc(4);b.writeUInt32BE(n>>>0);return b};
const table=Array.from({length:256},(_,v)=>{for(let i=0;i<8;i++)v=(v>>>1)^((v&1)?0xedb88320:0);return v});
function chunk(tag,data){
 let b=Buffer.concat([Buffer.from(tag),data]),crc=-1;
 for(let v of b)crc=(crc>>>8)^table[(v^crc)&255];
 return Buffer.concat([u32(data.length),b,u32(~crc)]);
}
function write(name,im){
 const {p,w,h}=im;const bytes=Buffer.alloc((1+w*4)*h);
 for(let j=0,k=0;j<h;j++){
  k++;
  for(let i=0;i<w;i++){const c=p[j*w+i];bytes[k++]=c>>>16;bytes[k++]=c>>>8;bytes[k++]=c;bytes[k++]=c>>>24}
 }
 const png=Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',Buffer.concat([u32(w),u32(h),Buffer.from([8,6,0,0,0])])),
  chunk('IDAT',zlib.deflateSync(bytes)),chunk('IEND',Buffer.alloc(0))]);
 fs.writeFileSync(path.join(dest,name+'.png'),png);
}
require('./MakeAssets.js')(m,layout,write);
