import * as T from 'three'
import {sin,cos,pi,TAU,hypot,abs,V,C,group,mesh,flat,metal,box,batch,rng,spot,clamp,mix} from './shared.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {nearest} from './layout.js'

function pedestrian(color,umbrella,hair){
 const p=group(),body=group(p), coat=metal(color),pant=metal(0x24242a),shoe=metal(0x151619),skin=metal(0xc69271)
 const shape=(o,m,x,y,z,w,h,d)=>mesh(new T.SphereGeometry(1,9,8),m,o,x,y,z).scale.set(w,h,d)
 shape(body,coat,0,1.15,0,.222,.393,.144)
 shape(body,pant,0,.904,0,.174,.114,.132)
 shape(body,skin,0,1.57,0,.104,.142,.125)
 shape(body,shoe,0,1.625,.034,.12,.128,.131)
 if(hair)shape(body,shoe,0,1.53,.093,.135,.168,.095)
 if(umbrella){
  mesh(new T.CylinderGeometry(.011,.011,.97,6),pant,body,.257,1.628,-.174)
  mesh(new T.SphereGeometry(.616,12,6,0,TAU,0,pi*.49),metal(umbrella),body,.057,1.793,-.08).scale.y=.4
  mesh(new T.CylinderGeometry(.013,.013,.182,6),shoe,body,.057,2.011,-.08)
  shape(body,coat,.221,1.237,0,.077,.191,.085)
  shape(body,coat,.244,1.123,-.083,.067,.081,.148)
  shape(body,skin,.256,1.128,-.198,.049,.064,.049)
 }
 batch(body)
 for(const s of [-1,1]){
  const leg=group(p,.089*s,.886,0)
  shape(leg,pant,0,-.211,0,.085,.26,.107)
  shape(leg,pant,0,-.621,.012,.064,.219,.066)
  shape(leg,shoe,0,-.821,-.041,.068,.066,.129)
  batch(leg)
  const arm=group(p,s*.206,1.382,0)
  if(s<0||!umbrella){
   shape(arm,coat,.026*s,-.249,0,.064,.292,.081)
   shape(arm,skin,.022*s,-.536,-.02,.046,.088,.056)
   batch(arm)
  }
 }
 spot(p,0,.022,0,1.7,2,0,1,false)
 return p
}

function sedan(color,bus,taxi){
 const root=group(),p=group(root),body=metal(color,.56,.27),rim=metal(0x98a1a9,.72,.31),black=metal(0x12151a),glass=metal(0x17263a,.57,.16)
 const red=flat(0xff1b18,4),light=flat(0xfff3da,3.1)
 const shape=(m,x,y,z,w,h,d,r)=>mesh(new RoundedBoxGeometry(w,h,d,1,r),m,p,x,y,z)
 const l=bus?4.7:2.22,w=bus?1.18:.92
 if(bus){
  shape(body,0,1.55,0,2*w,2.53,l*2,.13)
  shape(glass,0,1.963,0,2*w+.022,1.11,l*2+.05,.091)
  for(let i=-4;i<5;i++)box(p,black,0,2,i,.0+2*w+.031,1.14,.076)
  box(p,rim,0,2.86,0,1.85,.237,6.25)
  for(const z of [-3,1.5])box(p,black,w,.96,z,.044,1.71,1.2)
  box(p,light,0,2.663,-l-.009,1.67,.161,.018)
 }else{
  shape(body,0,.569,0,1.84,.696,4.44,.18)
  shape(glass,0,1.029,.126,1.64,.737,2.742,.333)
  shape(body,0,1.376,.126,1.316,.082,2.008,.04)
  box(p,black,0,1.138,.11,1.65,.44,.123)
  if(taxi)shape(light,0,1.491,0,.509,.146,.175,.047)
 }
 for(const s of [-1,1]){
  shape(light,s*(w-.25),.664,-l,.418,.124,.063,.031)
  shape(red,s*(w-.241),.697,l,.43,.13,.062,.031)
  for(const u of [-1,1]){
   const r=bus?.426:.327
   mesh(new T.CylinderGeometry(r,r,.234,16),black,p,s*(w-.077),r,u*l*.64).rotation.z=pi/2
   mesh(new T.CylinderGeometry(r*.65,r*.65,.246,12),rim,p,s*(w-.077),r,u*l*.64).rotation.z=pi/2
  }
 }
 box(p,black,0,.427,-l,.801,.22,.035)
 box(p,rim,0,.49,l,.48,.139,.039)
 batch(p)
 spot(root,0,.016,0,5,4.2*l,0,1,false)
 spot(root,0,.023,-l-1,3,6,0xd2f2ff,.37)
 spot(root,0,.024,l,3,4,0xff1924,.28)
 return root
}
export function life(scene,map,town){
 const {X,Z,WX,WZ}=map,rand=rng(71)
 const walkers=[0x466b6e,0x613343,0x22232b,0x845941,0xb6a48c,0x3c4564,0x9f3221,0x20252e].map((c,i)=>pedestrian(c,[0x24344e,0xb53923,0xffb62f,0x222630,0x454656][i],i%2))
 const people=Array.from({length:30},(_,i)=>{
  const o=walkers[i%walkers.length].clone();scene.add(o);o.scale.setScalar(.94+rand()*.13);return o
 })
 const models=[0xd9d9d8,0x323642,0x818485,0xfe8129,0x154fc9,0x2b8343].map((c,i)=>sedan(c,i>=4,i===3))
 const traffic=[]
 for(const [vertical,lanes,widths,axes] of [[true,X,WX,Z],[false,Z,WZ,X]]){
  lanes.forEach((l,i)=>{
   for(const dir of [-1,1]){
    const len=axes.at(-1)-axes[0],n=Math.round(len/164)
    for(let j=0;j<n;j++){
     let model=widths[i]>=7&&rand()<.18?4+Math.floor(rand()*2):Math.floor(rand()*4)
     const o=models[model].clone();scene.add(o)
     const lateral=l+(vertical?-1:1)*dir*(widths[i]>=6?2.38:1.98)
     const axis=axes[0]+(j+.15+.51*rand())*len/n
     o.rotation.y=vertical?(dir===1?pi:0):-dir*pi/2
     traffic.push({o,vertical,dir,lateral,axis,axes,speed:8,target:8+rand()*5,r:model>=4?4.76:2.26})
    }
   }
  })
 }
 const paths=town.walks.map(([x,z,u,v,a])=>({x,z,u,v,a,len:hypot(x-u,z-v),offset:rand(),pace:1+rand()*.53}))
 const near=[]
 return function update(x,z,t,dt,car){
  near.length=0
  for(const b of traffic){
   const {o,vertical,dir,lateral,axes}=b
   const dist=(vertical?car.z:car.x)-b.axis
   const yieldToCar=abs((vertical?car.x:car.z)-lateral)<2.19&&dir*dist>0&&dir*dist<b.r+5
   const signal=(t+(vertical?0:12))%24>=11
   let wait=false
   if(signal)for(const cross of axes){
    const until=(cross-b.axis)*dir-b.r
    if(until>13&&until<19)wait=true
   }
   b.speed=T.MathUtils.damp(b.speed,wait||yieldToCar?0:b.target,wait||yieldToCar?6:1.2,dt)
   b.axis+=dir*b.speed*dt
   if(b.axis<axes[0]-12)b.axis=axes.at(-1)+12
   if(b.axis>axes.at(-1)+12)b.axis=axes[0]-12
   const u=vertical?lateral:b.axis,v=vertical?b.axis:lateral
   o.visible=abs(x-u)+abs(z-v)<182
   if(!o.visible)continue
   o.position.set(u,0,v)
   if(abs(u-x)+abs(v-z)<15)near.push(b)
  }
  let i=0
  for(const path of paths){
   const {x:sx,z:sz,u,v,a,len,offset,pace}=path
   if(abs(x-sx)>len+60||abs(z-sz)>len+60)continue
   for(let k=0;k<4;k++){
    const f=(t*pace/len+offset+k*.495)%2
    const d=1-abs(1-f)
    const u0=mix(sx,u,d)+sin(a)*(k%2?-.51:.32),v0=mix(sz,v,d)+cos(a)*(k%2?-.51:.32)
    const dist=hypot(u0-x,v0-z)
    if(dist<64)nearPeople.push([dist,u0,v0,a+(f<1?-pi/2:pi/2),pace,k])
   }
  }
  nearPeople.sort((a,b)=>a[0]-b[0])
  for(const o of people){
   const spec=nearPeople[i++];o.visible=!!spec
   if(!spec)continue
   const [,u,v,a,pace,k]=spec,cycle=(t*pace+k)*5.2
   o.position.set(u,.109+abs(sin(cycle))*.026,v);o.rotation.y=a
   for(let j=1;j<=4;j++)o.children[j].rotation.x=sin(cycle)*(j===1||j===4?.41:-.41)
  }
  nearPeople.length=0
  return near
 }
}
const nearPeople=[]
