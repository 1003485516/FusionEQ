function makeAssets(m,layout,write){
const make=(w,h)=>({w,h,p:new Uint32Array(w*h)});
const blank=m.blank(),base=m.copy(blank);
for(const [i,p] of m.params.entries()){
 const q=layout.controls[i];if(p.id!==q.id||q.x!==p.x||q.y!==p.y)throw Error('Stale layout '+p.id);
 if(p.type==='rotary'){m.draw(base,{...p,unmarked:true},0);continue}
 let [x,y,w,h]=q.region,atlas=make(w,h*(1+p.limit));
 for(let k=0;k<=p.limit;k++){
  let im=m.copy(blank);m.draw(im,p,k);
  atlas.p.set(m.slice(im,x,y,w,h).p,w*h*k);
 }
 write('part'+i,atlas);
}
write('body',base);
write('blank',blank);
write('preview',m.render(blank,m.params.map(p=>p.start)));
const atlas=make(168*6,168*6);
for(let i=0;i<36;i++){
 const im=make(168,168);
 m.bigKnob(im,{x:84,y:84,size:1,unmarked:true},i*Math.PI/180);
 for(let y=0;y<168;y++)for(let x=0;x<168;x++){
  const a=Math.max(0,Math.min(1,82.25-Math.hypot(x-83.5,y-83.5)));
  atlas.p[(y+168*Math.floor(i/6))*atlas.w+x+168*(i%6)]=(im.p[y*168+x]&0xffffff)|(Math.round(255*a)<<24);
 }
}
write('grip',atlas);
}
module.exports=makeAssets;
