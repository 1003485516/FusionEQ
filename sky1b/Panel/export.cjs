const {chromium}=require('playwright'),fs=require('fs'),path=require('path')
;(async()=>{
 const browser=await chromium.launch({channel:'msedge',headless:true})
 try{
 const tab=await browser.newPage()
 await tab.goto(require('url').pathToFileURL(path.join(__dirname,'OH-SKY-1B.html')).href)
 await tab.waitForSelector('section button')
 let imgs=await tab.evaluate(()=>{
 const sw=document.createElement('canvas');sw.width=600;sw.height=800
 const d=sw.getContext('2d')
 for(let [row,i] of [3,4,7,8].entries()){
 let p=params[i]
 for(let v=0;v<p.values.length;v++){
 p.v=v;paint();d.drawImage(cv,p.x-100,p.y-100,200,200,200*v,200*row,200,200)
 }
 p.v=p.init
 }
 ctx.drawImage(front,0,0);ctx.drawImage(bareDial,1585,132)
 const atlas=document.createElement('canvas');atlas.width=10*176;atlas.height=352
 const a=atlas.getContext('2d')
 params.forEach((p,i)=>{if(!p.step){
  const x=i*176+88-p.r-4,y=88-p.r-4
  a.drawImage(p.cap,x,y);a.drawImage(p.light,x,y+176)
 }})
 return [cv,sw,atlas].map(c=>c.toDataURL().split(',')[1])
 })
 for(let [i,name] of ['Plate','Switches','Knobs'].entries())fs.writeFileSync(path.join(__dirname,'../Assets',name+'.png'),Buffer.from(imgs[i],'base64'))
 }finally{await browser.close()}
})()
