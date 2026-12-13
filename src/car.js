import * as T from 'three'
import {pi,TAU,sin,cos,abs,max,V,C,mesh,group,canvas,metal,flat,box,batch,spot,quad} from './shared.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'

// All sections run nose to tail. Each profile is mirrored at the centreline.
function hull(p,m,rows,segments=44) {
 const curves=rows[0].slice(1).map((_,i)=>new T.CatmullRomCurve3(rows.map(([z,...points])=>V(...points[i],z))))
 for(const side of [1,-1]){
  const pos=[],idx=[],n=curves.length
  for(let i=0;i<=segments;i++)curves.forEach((c,j)=>{
   const a=c.getPoint(i/segments)
   pos.push(side*a.x,a.y,a.z)
   const k=i*n+j
   if(i&&j)idx.push(k-n-1,k-1,k,k-n-1,k,k-n)
  })
  const g=new T.BufferGeometry()
  g.setAttribute('position',new T.Float32BufferAttribute(pos,3));g.setIndex(idx);g.computeVertexNormals()
  m.side=T.DoubleSide;mesh(g,m,p)
 }
}
function line(p,m,r,pts,n=24){
 const c=new T.CatmullRomCurve3(pts.map(a=>V(...a)))
 mesh(new T.TubeGeometry(c,n,r,6),m,p)
}
const rubber=metal(0x121217,0,.81),carbon=metal(0x1a1d24,.57,.34), dark=metal(0x060910,.25,.37),
 glass=metal(0x203047,.68,.087),silver=metal(0xc6cfe0,.84,.23),red=flat(0xff1623,6),white=flat(0xd4faff,5)
function tire(){
 const p=group()
 const cyl=(m,r,h,x)=>{
  mesh(new T.CylinderGeometry(r,r,h,48),m,p,x,0,0).rotation.z=pi/2
 }
 cyl(rubber,.342,.262,0)
 cyl(dark,.29,.266,0)
 cyl(carbon,.233,.269,0)
 cyl(silver,.064,.31,0)
 cyl(dark,.039,.314,0)
 for(const side of [-1,1]){
  for(const [m,r,t,x] of [[rubber,.33,.026,.111],[carbon,.279,.013,.135],[silver,.267,.006,.143]]){
   mesh(new T.TorusGeometry(r,t,5,48),m,p,x*side).rotation.y=pi/2
  }
  for(let i=0;i<10;i++){
   const a=TAU*i/10
   box(p,i%2?carbon:silver,.142*side,.155*cos(a),.155*sin(a),.021,.228,.03).rotation.x=a+.23
  }
 }
 return batch(p)
}
export function coupe(scene){
 const root=group(scene),body=group(root), shell=group(body),rims=tire()
 const paint=new T.MeshPhysicalMaterial({color:0x7b9da9,metalness:.72,roughness:.24,clearcoat:1,clearcoatRoughness:.075})
 const wheels=[]
 const profile=[
 // z, width, centre, fender, bottom
 [-2.31,.58,.465,.44,.205],[-2.245,.865,.554,.559,.17],[-2.07,.974,.616,.669,.148],
 [-1.84,1,.666,.764,.15],[-1.44,1.016,.715,.826,.159],[-1.05,.998,.761,.801,.155],[-.74,.978,.781,.769,.16],
 [0,.966,.76,.738,.165],[.62,.997,.78,.81,.165],[1.05,1.028,.79,.872,.16],[1.42,1.046,.803,.907,.147],
 [1.82,1.03,.821,.88,.155],[2.096,.995,.86,.842,.19],[2.214,.929,.876,.816,.238],[2.24,.88,.81,.78,.24]]
 hull(shell,paint,profile.map(([z,w,h,f,b])=>[z,[0,h],[.45*w,h+.007],[.72*w,h*.57+f*.43],[.84*w,f-.008],[.92*w,f],[.98*w,f-.042],[w,f-.108]]))
 // Cut the lower edge of each fender around the wheels.
 const sideRows=[]
 for(let i=0;i<=156;i++){
  const z=-2.31+4.55*i/156
  let j=profile.findIndex(a=>a[0]>=z-1e-6);j=Math.max(1,j)
  const v=profile[j-1].map((v,k)=>T.MathUtils.lerp(v,profile[j][k],(z-profile[j-1][0])/(profile[j][0]-profile[j-1][0])))
  const [,w,,f,b]=v, dz=abs(abs(z)-1.425)
  const l=dz<.394?.355+Math.sqrt(.394**2-dz**2):b
  const t=f-.119
  sideRows.push([z,[w-.008,f-.084],[w+.003,max(t,l)],[w-.008,max(l,.51)],[w-.039,max(l,.30)],[w-.018,l],[w-.097,l]])
 }
 hull(shell,paint,sideRows,180)
 hull(shell,glass,[[-1.09,.786,.76,.75],[-.89,.805,.887,.767],[-.40,.792,1.16,.775],[-.18,.774,1.236,.771],[.38,.784,1.268,.802],[.73,.758,1.218,.819],[1.14,.70,1.052,.848],[1.73,.622,.815,.80]].map(([z,w,y,b])=>[z,[0,y],[w*.53,y-.014],[w*.79,y-.048],[w*.84,y-.078],[w*.89,y*.73+b*.27],[w,b],[w+.04,b-.061]]))
 hull(shell,carbon,[[-.28,1.226,.615],[-.14,1.255,.62],[.36,1.278,.628],[.7,1.25,.617],[.87,1.206,.608]].map(([z,h,w])=>[z,[0,h],[w*.54,h-.012],[w,h-.046]]))
 for(const s of [1,-1]){
  const trace=(mat,r,...pts)=>line(shell,mat,r,pts.map(([x,y,z])=>[x*s,y,z]))
  trace(paint,.038,[.829,.753,-1.05],[.70,1.065,-.534],[.641,1.183,-.206],[.65,1.215,.437],[.633,1.17,.797],[.691,1.012,1.2],[.798,.864,1.62])
  trace(carbon,.018,[.805,.761,-1.06],[.86,.767,-.65],[.827,.746,0],[.825,.796,.6],[.803,.837,1.31])
  trace(carbon,.026,[.665,1.199,.491],[.79,.82,.633])
  trace(carbon,.024,[.84,.793,-.73],[.988,.878,-.692])
  mesh(new RoundedBoxGeometry(.198,.083,.14,2,.04),paint,shell,1.014*s,.889,-.694)
  box(shell,carbon,1.015*s,.886,-.619,.169,.057,.008)
  trace(dark,.005,[.865,.764,-.84],[.972,.619,-.859],[.961,.287,-.805],[.957,.238,-.675],[.965,.224,.408],[.985,.31,.576],[.998,.65,.719],[.826,.806,.715])
  trace(dark,.009,[.972,.651,.245],[.979,.658,.429])
  trace(silver,.006,[.981,.659,.255],[.987,.666,.406])
  trace(carbon,.008,[.52,.511,-2.249],[.532,.648,-1.902],[.601,.726,-1.454],[.679,.776,-1.04])
  mesh(new RoundedBoxGeometry(.128,.087,2.05,2,.032),carbon,shell,s*.956,.14,0)
  for(const sign of [1,-1]){
   const p=rims.clone(),z=sign*1.425
   p.position.set(s*(sign>0?.902:.88),.356,z);root.add(p);wheels.push(p)
   const pts=[]
   for(let i=0;i<=24;i++){
    const a=pi*i/24
    pts.push([(sign>0?1.031:1.008)-.02*abs(cos(a)),.355+.395*sin(a),z+.396*cos(a)])
   }
   trace(carbon,.013,...pts)
  }
  trace(dark,.059,[.542,.572,-2.24],[.813,.628,-2.134],[.921,.696,-1.94])
  for(const y of [.568,.605])trace(white,.011,[.53,y,-2.303],[.78,y+.036,-2.219],[.917,y+.111,-2.017])
  trace(red,.014,[.719,.692,2.284],[.89,.702,2.239],[.977,.715,2.094],[1.01,.736,1.94])
  trace(carbon,.048,[.675,.325,-2.234],[.882,.332,-2.208],[.93,.512,-2.16])
  for(let i=0;i<3;i++)box(shell,carbon,s*(.33+i*.117),.16,2.032,.022,.187,.44)
  for(const m of [silver,dark])mesh(new T.CylinderGeometry(m===silver?.078:.065,m===silver?.078:.065,.17,28),m,shell,s*.761,.276,m===silver?2.185:2.19).rotation.x=pi/2
 }
 box(shell,dark,0,.239,0,1.57,.21,4.315)
 const round=(m,x,y,z,w,h,d,r=.04)=>mesh(new RoundedBoxGeometry(w,h,d,2,r),m,shell,x,y,z)
 round(carbon,0,.307,-2.227,1.67,.305,.172,.07)
 round(dark,0,.141,-2.137,1.922,.065,.4)
 round(paint,0,.495,2.114,1.877,.56,.269,.11)
 round(carbon,0,.704,2.217,1.835,.165,.111)
 round(dark,0,.27,2.11,1.803,.214,.274,.086)
 round(carbon,0,.865,2.151,1.862,.037,.144)
 round(red,0,.711,2.276,1.72,.02,.02)
 for(const s of [-1,1])round(red,s*.666,.668,2.274,.392,.016,.02)
 for(let i=0;i<5;i++)round(carbon,0,.4+i*.032,2.243,1.16,.011,.02)
 const plate=new T.MeshBasicMaterial({map:canvas(512,120,c=>{
  c.fillStyle='#e1efe9';c.fillRect(0,0,512,120);c.fillStyle='#1663ad';c.fillRect(0,0,26,120)
  c.fillStyle='#111';c.font='900 91px sans-serif';c.fillText('37가  0301',41,96,445)
 })})
 mesh(quad,plate,shell,0,.467,2.262).scale.set(.49,.116,1)
 batch(shell)
 for(const s of [-1,1]){
  spot(body,.702*s,.019,2.287,1.45,4.4,0xff0818,.48)
  spot(body,.69*s,.019,-3.39,3.62,7.2,0xb2e1ff,.65)
 }
 const shadow=spot(root,0,.011,0,4.9,9,0,1,false)
 const light=new T.SpotLight(0xc9eaff,135,34,.51,.69,1.25)
 root.add(light,light.target);light.position.set(0,.74,-2.18);light.target.position.set(0,0,-10)
 return {root,body,paint,glass,wheels,light,red,shadow}
}
