const pw=require('playwright')
;(async()=>{
 const b=await pw.chromium.launch({channel:'msedge',headless:true})
 try{
 const page=await b.newPage({viewport:{width:1280,height:620}})
 await page.goto(require('url').pathToFileURL(require('path').join(__dirname,'OH-SKY-1B.html')).href)
 await page.waitForSelector('section button')
 console.log(await page.evaluate(()=>{
 const result=[]
 for(const p of params.filter(q=>!q.step)){
 const read=()=>ctx.getImageData(p.x-p.r,p.y-p.r,2*p.r,2*p.r).data
 const before=read()
 p.v=p.name==='Ratio'?4.4057474:p.values[0]+.28*(p.values.at(-1)-p.values[0])
 paint();const after=read()
 let moved=0
 for(let i=0;i<before.length;i+=4){
 let x=(i/4)%(2*p.r)-p.r,y=Math.floor((i/4)/(2*p.r))-p.r
 if(Math.hypot(x,y)<p.r*.75)continue
 if([p.init,p.v].some(v=>Math.abs(x*Math.cos(interp(p,v)*rad)+y*Math.sin(interp(p,v)*rad))<10))continue
 if(Math.abs(after[i+1]-before[i+1])>3)moved++
 }
 if(moved<40||!/^[-0-9]+[.]\d(?!\d)/.test(fmt(p)))throw Error(p.name+' '+moved+' '+fmt(p))
 result.push([p.name,fmt(p),moved])
 }
 show(params[1]);return result
 }));await page.locator('section').screenshot({path:'../work/rot.png'})
 }finally{await b.close()}
})()
