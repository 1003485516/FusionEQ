function EqualizerModel(){
"use strict";
const W=2052,H=567,pi=Math.PI,rad=pi/180, {cos,sin,sqrt,abs,floor,max,min,pow,atan2,exp}=Math;
const params=[
 ["lfBoost","低频提升",462,138,3,10,134],
 ["lfAtten","低频衰减",798,138,1,10,134],
 ["hfBoost","高频提升",1182,138,6,10,134],
 ["hfAtten","高频衰减",1518,138,2,10,134],
 ["hfCutFreq","高频衰减频率",1824,143,1,2,38,[5,10,20]],
 ["lowFreq","低频频率",630,389,2,3,51,[20,30,60,100]],
 ["bandwidth","高频带宽",990,389,5,10,134],
 ["highFreq","高频提升频率",1350,389,4,6,78,[3,4,5,8,10,12,16]],
 ["engaged","均衡开关",200,389,1,1,0],
 ["power","电源",1730,389,1,1,0]
].map(([id,name,x,y,start,limit,sweep,stops],i)=>({id,name,x,y:y+9,start,limit,sweep,stops,
 size:i===6?.80:i<4?.84:i<8?.88:1,type:i>7?"toggle":stops?"select":"rotary",unit:stops?(i===5?"Hz":"kHz"):""}));
const clamp=(a,m=0,M=1)=>min(M,max(a,m)),sq=x=>x*x, len=(a,b)=>sqrt(a*a+b*b);
const rgb=(r,g,b)=>(clamp(r+.5,0,255)<<16)|(clamp(g+.5,0,255)<<8)|clamp(b+.5,0,255);
const mix=(a,b,t)=>t<=0?a:t>=1?b:rgb((a>>16)*(1-t)+(b>>16)*t,((a>>8)&255)*(1-t)+((b>>8)&255)*t,(a&255)*(1-t)+(b&255)*t);
const light=(c,k,j=0)=>rgb((c>>16)*k+j,((c>>8)&255)*k+j,(c&255)*k+j);
const grey=t=>rgb(t*1.035,t,t*.94), fade=(n,r=1)=>exp(-sq(n/r)), over=(v,r=1)=>clamp(.5-v/r);
function hash(x,y){
 let h=Math.imul(x,545047)&-1;h^=Math.imul(y,1384499);h=Math.imul(h^(h>>>14),15835349);return ((h^(h>>>16))>>>0)/4294967296;
}
function noise(x,y,p){
 x/=p;y/=p;let u=floor(x),v=floor(y),a=x-u,b=y-v;
 return (hash(u,v)*(1-a)+hash(u+1,v)*a)*(1-b)+(hash(u,v+1)*(1-a)+hash(u+1,v+1)*a)*b;
}
function box(x,y,w,h,r){
 x=abs(x)-w+r;y=abs(y)-h+r;
 return len(max(0,x),max(0,y))+min(max(x,y),0)-r;
}
function metal(x,y){
 let a=atan2(y,x);return 118+47*sin(a*3-.24)+36*sin(a*6-1.8)+22*sin(11*a)+16*cos(16*a)-y*.85;
}
const create=(w,h)=>({w,h,p:new Uint32Array(w*h)});
function region(im,x,y,w,h,pixel){
 let {p}=im;
 for(let j=max(0,floor(y-h));j<=min(im.h-1,y+h);j++){
  let t=j*im.w;
  for(let i=max(0,floor(x-w));i<=min(im.w-1,x+w);i++){
    let c=p[t+i];
    p[t+i]=pixel(i+.5-x,j+.5-y,c&0xffffff,i,j)|0xff000000;
  }
 }
}
function platePixel(X,Y,c,x,y){
 let u=abs(X),v=abs(Y),d=box(X,Y,1025.5,283,14);
 let slot=box(u-980.5,v-226,28,13.4,13.4);
 let grain=hash(x,y)-.5,n=noise(x,y,2.1)-.5,m=noise(x,y,5.5)-.5;
 let rough=grain*18+n*14+m*3;
 if(d>0) return 0x0a0b0c;
 if(slot<3.7){
  let k=150+5.14*(v-226)*Math.sign(Y)+rough*.67;
  let chrome=rgb(k*1.035,k*1.017,k*.94);
  return mix(mix(0x08090a,chrome,clamp(slot+.32)),0x1f3740,clamp(slot-2.14));
 }
 let f=max(0,-d),step=clamp((f-.9)/3);
 let k=.93-.00031*Y+.055*cos(X/520)+.03*sin(X/183);
 k+=.042*(noise(x,y,158)-.5)+.025*(noise(x,y,26)-.5);
 let br=light(0x2d5466,k,rough+2.2*(hash(x-2,y)-.5));
 let side=u-1011>v-269?-Math.sign(X)*.55:-Math.sign(Y);
 if(f<5)br=light(br,.42+.58*step,(34+side*31)*fade(f-2,1.24)-9*fade(f-.6,1));
 if(slot<13){
  let scratch=clamp(.8-abs(slot-(5.8+3.1*sin(x*.07)))*.86);
  let rub=clamp((grain*.55+n*.75+m*.45-.06)*3.5)*clamp((12-slot)/6);
  br=mix(br,0xcbbda2,rub*.56+scratch*.32*(grain+.5));
 }
 if(f>1.4&&f<5.4&&grain*.7+n*.58+m*.25>.485)br=mix(br,0xc4b69c,.55);
 return br;
}
function base(){
 const im=create(W,H);region(im,W/2,H/2,W/2,H/2,platePixel);
 return im;
}

function controlValue(p,v){
 const bounded=clamp(Number.isFinite(v)?v:p.start,0,p.limit);
 return p.type==="rotary"?bounded:Math.round(bounded);
}
function angleOf(p,v){return (2*controlValue(p,v)/p.limit-1)*p.sweep*rad}
function brand(im){
 // OH Audio, hand-traced letterforms on the plate.
 const symbol=[[60,0,263,0,322,59,322,166,430,166,430,0,455,0,513,59,513,414,489,414,430,355,430,248,322,248,239,166,239,104,218,83,104,83,84,104,84,310,105,331,218,331,239,310,239,230,322,313,322,355,263,414,60,414,1,355,1,59]];
 const oval=[11,0,41,0,52,11,52,57,41,68,11,68,0,57,0,11], hole=[17,15,35,15,37,17,37,51,35,53,17,53,15,51,15,17];
 const word=[oval,hole,[77,0,92,0,92,27,112,27,112,0,127,0,127,68,112,68,112,42,92,42,92,68,77,68],
 [186,68,207,0,225,0,246,68,229,68,225,56,206,56,202,68],[210,42,216,20,222,42],
 [265,0,280,0,280,51,282,53,299,53,301,51,301,0,316,0,316,57,305,68,276,68,265,57],
 [343,0,382,0,393,11,393,57,382,68,343,68],[358,15,375,15,378,18,378,50,375,53,358,53],
 [419,0,434,0,434,68,419,68],oval.map((v,i)=>i%2?v:v+461),hole.map((v,i)=>i%2?v:v+461)];
 function printPolygons(paths,cx,top,width,h,colour){
  const s=width/513,left=cx-width/2;
  let coverage=new Uint8Array(im.w*(Math.ceil(h*s)+2)),offset=floor(top);
  for(let j=offset;j<top+h*s;j++)for(let sample=0;sample<4;sample++){
   let y=(j+.125+.25*sample-top)/s,cut=[];
   for(let path of paths)for(let a=0,b=path.length-2;a<path.length;b=a,a+=2){
    let u=path[a+1],v=path[b+1];
    if((u>y)!==(v>y))cut.push(left+s*(path[a]+(path[b]-path[a])*(y-u)/(v-u)));
   }
   cut.sort((a,b)=>a-b);
   for(let k=0;k<cut.length;k+=2)for(let i=floor(cut[k]);i<cut[k+1];i++){
    coverage[(j-offset)*im.w+i]+=Math.round(60*(min(i+1,cut[k+1])-max(i,cut[k])));
   }
  }
  for(let a=0;a<coverage.length;a++)if(coverage[a]){
    let i=a%im.w,j=floor(a/im.w)+offset,k=j*im.w+i;
    im.p[k]=0xff000000|mix(im.p[k]&0xffffff,light(colour,1,12*(hash(i,j)-.5)),coverage[a]/246);
  }
 }
 printPolygons(symbol,200,63,75,414,0xf68028);
 printPolygons(word,200,145,99,68,0xffedcb);
 return im;
}


// Condensed, single-stroke lettering in the style of engraved radio dials.
const chars={
 0:"M0 3 Q0 0 3 0 Q6 0 6 3 L6 7 Q6 10 3 10 Q0 10 0 7 Z",
 1:"M1 2 L3.5 0 L3.5 10",
 2:"M0 2.5 Q.2 0 3 0 Q6 0 6 2.6 Q6 4 4.8 5.35 L0 10 L6 10",
 3:"M0 1.8 Q.45 0 3 0 Q6 0 5.8 2.5 Q5.8 5 2.6 5 Q6 5 6 7.5 Q6 10 3 10 Q.4 10 0 8",
 4:"M5 10 L5 0 L-.3 7 L6.5 7",5:"M5.7 0 L.5 0 L.3 4.6 Q1.5 3.8 3 3.8 Q6 3.8 6 6.8 Q6 10 3 10 Q.7 10 .1 8.2",
 6:"M5.5 1 Q4.5 0 3.3 0 Q0 0 0 5.6 L0 7 Q0 10 3 10 Q6 10 6 7 Q6 4.4 3.2 4.4 Q1 4.4 0 6",
 7:"M0 0 L6 0 L1.8 10",
 8:"M3 5 Q.3 5 .3 2.5 Q.3 0 3 0 Q5.7 0 5.7 2.5 Q5.7 5 3 5 Q0 5 0 7.5 Q0 10 3 10 Q6 10 6 7.5 Q6 5 3 5",
 9:"M.5 9 Q1.5 10 2.7 10 Q6 10 6 4.4 L6 3 Q6 0 3 0 Q0 0 0 3 Q0 5.6 2.8 5.6 Q5 5.6 6 4",
 A:"M0 10 L2.7 0 L3.3 0 L6 10 M1 6.7 L5 6.7",
 B:"M0 0 L3 0 Q5.7 0 5.7 2.5 Q5.7 5 3 5 L0 5 L3.2 5 Q6 5 6 7.5 Q6 10 3.2 10 L0 10 Z",
 C:"M6 2.2 Q5.8 0 3 0 Q0 0 0 3 L0 7 Q0 10 3 10 Q5.7 10 6 7.8",
 D:"M0 0 L2.6 0 Q6 0 6 3.6 L6 6.4 Q6 10 2.6 10 L0 10 Z",
 E:"M5.6 0 L0 0 L0 10 L5.6 10 M0 4.9 L4.6 4.9",
 F:"M5.6 0 L0 0 L0 10 M0 4.9 L4.6 4.9",
 G:"M5.9 2.1 Q5.6 0 3 0 Q0 0 0 3 L0 7 Q0 10 3 10 Q6 10 6 7.7 L6 5.6 L3.7 5.6",
 H:"M0 0 L0 10 M6 0 L6 10 M0 5 L6 5",
 I:"M0 0 L0 10",K:"M0 0 L0 10 M6 0 L0 6.3 M2.7 3.5 L6 10",
 L:"M0 0 L0 10 L5.5 10",M:"M0 10 L0 0 L3.5 6.6 L7 0 L7 10",
 N:"M0 10 L0 0 L6 10 L6 0",O:"",P:"M0 10 L0 0 L3 0 Q6 0 6 2.8 Q6 5.6 3 5.6 L0 5.6",
 Q:"",R:"",S:"M5.7 1.8 Q5 0 3 0 Q0 0 0 2.5 Q0 4.1 3 5 Q6 6 6 7.6 Q6 10 3 10 Q.7 10 0 8.1",
 T:"M0 0 L6 0 M3 0 L3 10",U:"M0 0 L0 7.1 Q0 10 3 10 Q6 10 6 7.1 L6 0",
 W:"M0 0 L1.4 10 L4 3 L6.6 10 L8 0",Y:"M0 0 L3 5.4 L6 0 M3 5.4 L3 10",
 Z:"M0 0 L6 0 L0 10 L6 10","-":"M.8 5.5 L5.2 5.5"
};
chars.O=chars[0];chars.Q=chars.O+" M3.7 7.3 L6.8 10.7";chars.R=chars.P+" M3 5.6 L6 10";
function ink(im) {
 const mask=new Uint8Array(W*H);
 function line(x,y,X,Y,t=2.7){
  let a=X-x,b=Y-y,d=a*a+b*b||1,h=t*.5+.5;
  for(let j=floor(min(y,Y)-h);j<=max(y,Y)+h;j++)for(let i=floor(min(x,X)-h);i<=max(x,X)+h;i++){
   let u=i+.5-x,v=j+.5-y,r=clamp((u*a+v*b)/d);
   let k=j*W+i; mask[k]=max(mask[k],255*clamp(h-len(u-a*r,v-b*r)));
  }
 }
 function label(s,cx,cy,height,compression=.82,weight=1.7,tracking=4.75,slant=0){
   s=String(s);
   let w=c=>c==="I"?0:c==="M"?7:c==="W"?8:c===" "?2:6;
   let sy=height/(10+weight),sx=sy*compression,pen=cx-([...s].reduce((a,c)=>a+w(c)+tracking,0)-tracking)*sx/2;
   for(let c of s){
    if(c===" "){pen+=sx*(w(c)+tracking);continue}
    let data=chars[c].replace(/([MLQ])/g,"$1 ").split(" "),i=0,x=0,y=0,x0,y0;
    function put(X,Y){line(pen+x*sx+(5-y)*slant,cy+(y-5)*sy,pen+X*sx+(5-Y)*slant,cy+(Y-5)*sy,sy*weight);x=X;y=Y}
    while(i<data.length){
     let cmd=data[i++];
     if(cmd==="M"){x0=x=+data[i++];y0=y=+data[i++]}
     if(cmd==="L")put(+data[i++],+data[i++]);
     if(cmd==="Z")put(x0,y0);
     if(cmd==="Q"){
       let a=x,b=y,h=+data[i++],k=+data[i++],u=+data[i++],v=+data[i++];
       for(let n=1;n<=7;n++){let t=n/7,r=1-t;put(r*r*a+2*t*r*h+t*t*u,r*r*b+2*t*r*k+t*t*v)}
     }
    }
    pen+=sx*(w(c)+tracking);
   }
 }
 for(let [i,p] of params.entries()){
  let {x,y,size:s,stops}=p;
  if(i>=8)continue;
  for(let n=0;n<=p.limit;n++){
   let ang=angleOf(p,n),c=sin(ang),d=-cos(ang);
   let r=(stops?77:88)*s;
   let outer=r+(stops?10:8);
   line(x+c*r,y+d*r,x+c*outer,y+d*outer,3.48);
   let rho=stops?((i===5&&(n===0||n===3))||(i===7&&n===6)?111:103):(i===6?98:102);
   label(stops?stops[n]:n,x+rho*c,y+rho*d,stops?23:22.4,.825,1.78,4.8);
  }
  if(i<5)label(["BOOST","ATTEN","BOOST","ATTEN","ATTEN SEL"][i],x,252,24,.815,1.82,5);
 }
 label("CPS",630,478,18.5,.88,1.6,5.4);label("KCS",1350,478,18.5,.88,1.6,5.4);
 label("LOW FREQUENCY",630,518,23.5,.805,1.75,5.4);
 label("HIGH FREQUENCY",1350,518,23.5,.805,1.75,5.4);
 label("SHARP",852,467,18,.84,1.66);label("BROAD",1128,467,18,.84,1.66);
 label("BANDWIDTH",990,518,23.5,.81,1.77,5.4);
 label("IN",200,321,23);label("OUT",200,475,22);
 label("ON",1730,321,23);label("OFF",1730,475,22);
 label("EQP-1A",200,211,31,.87,1.87,4.9);
 for(let k=0;k<mask.length;k++){
  if(!mask[k]&&!mask[k-W])continue;
  let i=k%W,j=floor(k/W),v=mask[k]/255,gr=hash(i+43,j)*16-8;
  let c=light(im.p[k]&0xffffff,1-.58*mask[k-W]/255);
  let ivory=light(0xf7e8c5,.974,gr+(v-mask[k-W]/255)*14);
  im.p[k]=0xff000000|mix(c,ivory,v*(gr>7.9?.79:.996));
 }
 return im;
}


// Rotation changes the geometry and index while the studio light remains fixed.
function phenolic(u,v,r,rough){
 let nl=(-.45*u-.89*v)/max(1,r);
 let k=18+9*nl+5*sin(atan2(v,u)*3+1)+rough;
 k+=19*fade(u+24,26)*fade(v+58,20);
 k+=max(0,nl)*34*fade(r-75,4)+max(0,-nl)*14*fade(r-80,2);
 if(r>79)k=12+rough+max(nl,0)*37*fade(r-80,1.2);
 if(r>81)k=5+rough*.32;
 return k;
}
function shade(r,dx,dy,radius){
 return (1-.42*fade(max(0,r-radius+1),3.6))*(1-.51*fade(max(0,len(dx-6,dy-13)-radius+5),13))*(1-.19*fade(max(0,len(dx-9,dy-18)-radius),23));
}
function bigKnob(im,p,angle){
 let cs=cos(angle),sn=sin(angle),s=p.size;
 region(im,p.x,p.y,124*s,132*s,(x,y,c,i,j)=>{
  let u=x/s,v=y/s,r=len(u,v);
  let dark=light(c,1-(1-shade(r,u,v,82))*((c>>16)>150?.46:1));
  if(r>83)return dark;
  let rough=(hash(i,j)-.5)*7+(noise(i,j,1.9)-.5)*5;
  let k=phenolic(u,v,r,rough);
  let Y=v+3.2,X=u+1.1;
  let t=atan2(X,-Y),gt=t-angle,d=len(X,Y),t10=10*gt;
  let form=62.3+3.85*cos(t10)+.24*cos(2*t10),f=form-d;
  let deriv=(-38.5*sin(t10)-4.8*sin(2*t10))/form;
  let a=t-Math.atan(deriv),nl=.86*cos(a)-.51*sin(a),spec=pow(max(0,nl),8);
  let h=clamp(f/6);
  let cast=max(0,d-form-3);
  k*=1-.62*fade(cast,3)*(1-.55*nl);
  if(f>-6){
    let black=9+rough*.52+max(0,nl)*12;
    let top=24+rough+nl*5+7*fade(X+Y+58,23);
    let refl=43*spec*fade(f-12,23)+7*pow(max(0,-nl),3);
    let bevel=10+rough*.63+max(0,nl)*29+spec*76+pow(max(0,-nl),9)*33;
    let rim=fade(f-2.4,.83)*(21+spec*103+max(0,-nl)*26);
    let edge=bevel*(1-h)+top*h+refl+rim;
    let bak=black*(1-clamp(f+.6))+edge*clamp(f+.6);
    k+=(bak-k)*clamp((f+2.8-nl*2.15)*1.1);
  }
  if(d<48){
   let slope=(.48*X+.87*Y)/max(1,d);
   let z=19+rough*.9-4.2*Y/43+1.46*sin(d*3.14)+.8*sin(d*1.45);
   z+=10*fade(X+21,23)*fade(Y+26,22);
   let accent=fade(d-43.4,.92)*(12+max(0,slope)*45);
   let gap=fade(d-45,1.15),jig=fade(d-46.4,.73)*max(0,-slope)*37;
   k=k*clamp((d-44)/1.6)+z*(1-clamp((d-44)/1.6))+accent+jig-19*gap;
  }
  let A=u*cs+v*sn,B=u*sn-v*cs;
  let stripe=box(A,B-51.5,2.74,28.5,1.5);
  let out=grey(k);
  if(!p.unmarked&&stripe<1.5&&r<81.5) {
   out=mix(out,0x080805,over(stripe-1.05));
   out=mix(out,light(0xfbe7b8,1-.175*fade(f+.5,1.5),rough),over(stripe));
  }
  return mix(dark,out,over(r-82));
 });
}
function selector(im,p,angle){
 let sn=sin(angle),cs=cos(angle);
 region(im,p.x,p.y,108*p.size,112*p.size,(px,py,c,i,j)=>{
  let u=px/p.size,v=py/p.size;
  let r=len(u,v),gr=(hash(i,j)-.5)*8;
  let col=light(c,shade(r,u,v,46));
  let a=(u-4)*cs+(v-10)*sn,b=-(u-4)*sn+(v-10)*cs;
  let drop=box(a,b+7,16+b*.108,65,4);
  col=light(col,1-.41*fade(max(0,drop),9));
  if(r<=47){
    let l=(-.48*u-.87*v)/max(1,r);
    let k=17+gr*.7+8*l+fade(r-36,4)*(11+47*max(0,l))+fade(r-41.8,1.4)*(6+17*max(0,l));
    if(r>43)k=7+gr*.5+clamp(l)*10;
    col=mix(col,grey(k),over(r-46));
  }
  let x=u*cs+v*sn,y=-u*sn+v*cs;
  let w=16.4+y*.15-.00059*y*y;
  let dist=box(x,y+6,max(w,4),64,3.4);
  let sw=box(x,y+3,max(w+2,6),64,3.4);
  if(min(dist,sw)>17)return col;
  col=light(col,1-.58*fade(max(0,sw),4.1));
  if(sw<1)col=mix(col,grey(11+gr*.6+7*fade(sw+1.5,.7)),over(sw));
  if(dist<1){
   let nx=clamp((abs(x)-w+5)*.25)*Math.sign(x),ny=clamp((-y-64)*.25)*-1+clamp((y-51)*.25);
   let nl=nx*(-.46*cs-.89*sn)+ny*(.46*sn-.89*cs);
   let k=20+gr+3*cos(x*.33)-y*.077;
   k+=fade(dist+1.7,1.26)*(12+85*max(0,nl)+18*nl*nl);
   k+=fade(x+w-4,1.1)*15+fade(dist+.9,.5)*27;
   let d=box(x,y+41,2.44,24,1.6);
   let cap=mix(grey(k),0x0a0907,over(d-.9));
   cap=mix(cap,light(0xffedc4,.985,gr),over(d));
   col=mix(col,cap,over(dist));
  }
  return col;
 });
}


function toggle(im,p,on){
 const sign=on?-1:1;
 region(im,p.x,p.y,78,82,(u,v,c,i,j)=>{
  let r=len(u,v),t=atan2(v,u),g=hash(i-p.x+1730,j-p.y+398)*10-5;
  let col=light(c,shade(r,u,v,38));
  if(r<42){
   let m=metal(u,v),hex=cos(t-Math.round(t/(pi/3))*(pi/3))*r;
   let k=31+fade(r-36.5,2.9)*(m*.77+35)+8*sin(r*3.14);
   if(hex<34.8) k=hex>33?m*.41:hex>30.9?147+86*sin(2.97*Math.round(t/(pi/3))+1.5)+36*cos(t):m*.61+76;
   if(r<28.5)k=24+(.4+.18*cos(r*2.1))*m+34;
   if(r<24.5)k=r>22?m*.94+20:r>20?50+m*.73:r>18.7?m*.43:12+4*sin(t*4);
   col=mix(col,grey(k+g),over(r-40.4));
  }
  let h=v*sign,d=len(u,h-26);
  let stem=box(u,h-11,9.7+.065*h,15,5);
  col=light(col,1-.75*fade(max(0,len(u-5,h-26-sign*8)-17),5));
  if(stem<1){
   let z=96+98*sin(u*.34)+50*fade(u+5,3)+g;
   col=mix(col,grey(z),over(stem));
  }
  let r2=len(u,h-20);
  if(r2<16.5)col=mix(col,grey(metal(u,v)*.64),over(r2-16));
  if(d<19){
   let x=u/17,y=(v-sign*26)/17,z=sqrt(clamp(1-x*x-y*y));
   let l=max(0,-.43*x-.68*y+.58*z);
   let spec=fade(x+.37,.31)*fade(y+.51,.22);
   let k=26+126*l+43*z+48*fade(y-.52,.23)+spec*145-37*fade(y-.12,.14);
   k+=fade(d-15.2,.89)*53+g*.66;
   col=mix(col,grey(k),over(d-17));
  }
  return col;
 });
}
function pilot(im,on){
 region(im,1874,398,94,94,(u,v,c,i,j)=>{
  let r=len(u,v),a=atan2(v,u),m=metal(u,v),n=hash(i,j)*8-4;
  let col=light(c,shade(r,u,v,45));
  if(on)col=mix(col,0xff3514,.22*fade(r,54));
  if(r>47)return col;
  let t=24+fade(r-41,3.9)*(m*.79+13)+fade(r-42,1.4)*74+fade(r-35.5,1.05)*(24+m*.82);
  col=mix(col,grey(t+n),over(r-46));
  if(r>33)return col;
  let f=a*12/(2*pi),q=f-floor(f),h=cos((q-.5)*pi/6)*r;
  let ridge=abs(2*q-1),poly=h-11-ridge*9;
  let v1=hash(floor(f),poly<0?1:2);
  let fac=poly<0?.63+.37*v1:.18+.54*v1;
  if(h>24)fac*=.33+.92*hash(floor(f+.5),3);
  let glint=fade(poly,1.2)+.85*fade(ridge,.11)*clamp(1-abs(r-21)/14)+.8*fade(r-29,1.45);
  let red=on?rgb(148+140*fac+73*glint+92*fade(r,16),8+102*fac*fac+116*glint+142*fade(r,8),6+46*fac*fac+65*glint+108*fade(r,8)):rgb(27+65*fac+16*glint,6+11*fac,9+9*fac);
  red=light(red,1-.57*fade(r-32,2.8),n);
  red=mix(red,0xfff3de,.89*fade(u+11,9)*fade(v+18,4.9)+.47*fade(u+17,3)*fade(v+13,8));
  return mix(col,red,over(r-32.5));
 });
}


function draw(im,p,value){
 value=controlValue(p,value);
 let a=angleOf(p,value);
 if(p.type==="rotary")bigKnob(im,p,a);
 if(p.type==="select")selector(im,p,a);
 if(p.type==="toggle"){toggle(im,p,value);if(p.id==="power")pilot(im,value)}
}
function blank(){return brand(ink(base()))}
function copy(im){return {w:im.w,h:im.h,p:im.p.slice()}}
function render(plate,values){
 let im=copy(plate);
 params.forEach((p,i)=>draw(im,p,values[i]));
 return im;
}
function slice(src,x,y,w,h){
 let im=create(w,h);
 for(let y0=0;y0<h;y0++){
  let offset=(y+y0)*src.w+x;
  im.p.set(src.p.subarray(offset,offset+w),y0*w);
 }
 return im;
}
return {params,controlValue,angleOf,blank,render,draw,copy,slice,bigKnob,W,H};
}


module.exports=EqualizerModel;
