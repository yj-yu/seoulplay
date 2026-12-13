import * as T from 'three'
import {pi,TAU,sin,cos,abs,hypot,min,max,V,C,mesh,group,canvas,metal,flat,box,batch,spot,unit,quad,glowMap,rng} from './shared.js'
import {signs,crown,offices} from './atlas.js'

function architecture(tex){
 return new T.ShaderMaterial({
  uniforms:{windows:{value:offices()},concrete:{value:tex.wall},brick:{value:tex.brick},haze:{value:C(0xa1acbe)}},
  vertexShader:`
  varying vec3 P,N,D,tint;varying vec2 U;
  void main(){
    P=(instanceMatrix*vec4(position,1.)).xyz;
    N=normalize(mat3(instanceMatrix)*normal);
    D=vec3(length(instanceMatrix[0].xyz),length(instanceMatrix[1].xyz),length(instanceMatrix[2].xyz));
    U=vec2(dot(abs(normal),vec3(D.z,0.,D.x))*uv.x,uv.y*D.y);
    tint=instanceColor;
    gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
  }`,
  fragmentShader:`
  uniform sampler2D windows,concrete,brick;
  uniform vec3 haze;
  varying vec3 P,N,D,tint;varying vec2 U;
  void main(){
    float id=fract(D.y*9.19);
    float story=D.y/max(1.,floor(D.y/3.45));
    float glass=step(24.,D.y);
    vec2 uv=U/vec2(mix(3.1,4.1,id),story);
    vec2 grid=fract(uv);
    vec3 base=texture2D(concrete,U/5.).rgb;
    if(id<.35 && glass<.5)base=texture2D(brick,U/4.).rgb*2.8;
    vec3 wall=base*tint*(.58+.42*max(0.,dot(N,normalize(vec3(-1.,.4,.54)))));
    vec3 view=normalize(cameraPosition-P);
    vec3 refl=reflect(-view,N);
    float side=abs(dot(N,view));
    vec3 sky=mix(vec3(.018,.038,.065),vec3(.47,.56,.73),smoothstep(.0,.68,refl.y+.034*sin(refl.x*27.)));
    sky+=vec3(.49,.21,.095)*pow(max(0.,refl.z),6.)*smoothstep(.12,.5,refl.y);
    vec3 win=texture2D(windows,uv/vec2(8.,16.)+floor(id*8.)*.125).rgb;
    win=win*mix(1.48,.77,glass)+sky*(.15+.56*pow(1.-side,3.)+glass*.18);
    vec2 edge=min(grid,1.-grid);
    float a=step(mix(.11,.012,glass),edge.x)*step(mix(.212,.066,glass),edge.y);
    if(grid.y<.185)wall*=.69;
    if(grid.y<.034)wall*=.48;
    if(glass>.5&&edge.y<.067)wall=sky*.22;
    vec3 color=mix(wall,win,a);
    if(N.y>.5)color=vec3(.13,.139,.149);
    color*=.56+.44*smoothstep(0.,14.,P.y);
    color+=vec3(.14,.064,.022)*exp(-abs(P.y-3.)*.59);
    float d=length(cameraPosition-P);
    gl_FragColor=vec4(mix(color,haze,1.-exp(-d*d*.000012)),1.);
  }`
 })
}

function lightboxes(){
 return new T.ShaderMaterial({
  uniforms:{atlas:{value:signs()},haze:{value:C(0xa1acbe)}},
  vertexShader:`
    varying vec2 U;varying float d,light;
    void main(){
     vec4 p=instanceMatrix*vec4(position,1.);
     float idx=instanceColor.r;
     U=vec2((mod(idx,4.)+.008+uv.x*.984)/4.,1.-(floor(idx/4.)+.985-.97*uv.y)/16.);
     d=length(cameraPosition-p.xyz);light=instanceColor.g;
     gl_Position=projectionMatrix*viewMatrix*p;
    }`,
  fragmentShader:`
    varying vec2 U;varying float d,light;
    uniform sampler2D atlas;uniform vec3 haze;
    void main(){
     vec3 col=texture2D(atlas,U).rgb*light;
     gl_FragColor=vec4(mix(col,haze,1.-exp(-d*d*.000012)),1.);
    }`
 })
}
export function city(scene,map,tex){
 const {X,Z,WX,WZ,blocks}=map,rand=rng(1218),choose=a=>a[Math.floor(rand()*a.length)]
 const walls=architecture(tex),sign=lightboxes(),steel=metal(0xffffff,.34,.51),bulb=flat(0xffffff,3.2)
 const leaves=new T.MeshBasicMaterial({map:crown(),side:T.DoubleSide,alphaTest:.43})
 const pools=new T.MeshBasicMaterial({map:glowMap,depthWrite:false,transparent:true,blending:T.AdditiveBlending})
 const stone=metal(0x90959c,.14,.57)
 stone.map=tex.pave;stone.normalMap=tex.paveN
 stone.normalScale.set(.46,.46)
 stone.onBeforeCompile=s=>{
  s.vertexShader=s.vertexShader.replace('#include <uv_vertex>',`#include <uv_vertex>
   vec2 coord=(instanceMatrix*vec4(position,1.)).xz/3.;
   vMapUv=coord; vNormalMapUv=coord;`)
 }
 const lods=[],poles=[],walks=[],lamps=[],cells=new Map(),dummy=new T.Object3D()
 function inst(mat,x,y,z,w,h,d,ry,color,rx=0,rz=0){
  const far=mat===walls
  const key=far?'far':Math.floor(x/72)+'/'+Math.floor(z/72)
  if(!cells.has(key))cells.set(key,new Map())
  const cell=cells.get(key)
  if(!cell.has(mat))cell.set(mat,[])
  dummy.position.set(x,y,z);dummy.rotation.set(rx,ry,rz,'YXZ');dummy.scale.set(w,h,d);dummy.updateMatrix()
  cell.get(mat).push([dummy.matrix.clone(),color?.isColor?color:C(color??0xffffff)])
 }
 function panel(x,y,z,w,h,a,n,e=1.7,rot=0){inst(sign,x,y,z,w,h,1,a,new T.Color(n,e,0),0,rot)}
 function building(x,z,w,d,h){
  inst(walls,x,h/2,z,w,h,d,0,choose([0x829099,0xb4b7ba,0x535e69,0xbab8ac,0x927469,0xe1d3c4,0x596272]))
 }
 for(const b of blocks){
  const {x1,x2,z1,z2,i,j}=b, w=x2-x1,d=z2-z1, cx=(x1+x2)/2,cz=(z1+z2)/2
  inst(stone,cx,.049,cz,w+8.8,.1,d+8.8,0)
  building(cx,cz,w-18,d-18,11+rand()*13)
  for(let k=0;k<2;k++)for(let l=0;l<2;l++){
   const h=rand()<.34?44+rand()*76:13+rand()*21
   building(cx+(k-.5)*(w-21)*.48,cz+(l-.5)*(d-21)*.48,(w-22)*.47,(d-22)*.47,h)
  }
  for(const [X0,Z0,a,len,street] of [[x1,z1,pi/2*-1,d,i],[x2,z2,pi/2,d,i+1],[x1,z2,0,w,j+1],[x2,z1,pi,w,j]]){
   const sx=sin(a),sz=cos(a)
   // Start at local left edge so that planes always face the sidewalk.
   const ox=X0+(a===-pi/2?0:a===pi/2?0:0),oz=Z0
   const pos=(t,n)=>[ox+sz*t+sx*n,oz-sx*t+sz*n]
   function detail(t,y,n,u,v,r,col,mat=steel,turn=0){
    const [x,z]=pos(t,n);inst(mat,x,y,z,u,v,r,a+turn,col)
   }
   function ad(t,y,n,u,v,id,e,turn=0,rot=0){
    const [x,z]=pos(t,n);panel(x,y,z,u,v,a+turn,id,e,rot)
   }
   const [p,q]=pos(.5,2.5),[r,s]=pos(len-.5,2.5);walks.push([p,q,r,s,a])
   detail(len/2,.115,4.25,len+8.5,.11,.29,0xbac0b9)
   detail(len/2,.105,2.62,len+6,.017,.28,0xe8b652)
   const count=Math.round(len/(12+rand()*7))
   for(let k=0;k<count;k++){
    const width=len/count,t=(k+.5)*width
    const h=rand()<.17?27+rand()*38:8.2+Math.floor(rand()*5)*3.38+rand()*.52
    const [x,z]=pos(t,-5.2)
    building(x,z,abs(sz)*width+abs(sx)*10.4,abs(sx)*width+abs(sz)*10.4,h)
    detail(t,h,.04,width,.28,.33,0x484447)
    detail(t,h+.66,-4,width*.49,1.83,4,0x61636b)
    const trim=choose([0x18232c,0x3c2924,0x343643,0x5f6159,0x473834,0x253638])
    const shops=Math.max(1,Math.round(width/7.3))
    for(let m=0;m<shops;m++){
     const u=width/shops,f=t-width/2+(m+.5)*u,id=Math.floor(rand()*32)
     detail(f,1.95,.091,u-.04,3.88,.24,trim)
     ad(f,1.65,.223,u-.45,2.64,40+Math.floor(rand()*24),rand()<.22?.09:1.6)
     for(let g=-2;g<=2;g++)detail(f+g*(u-.43)/4,1.68,.256,.077,2.81,.078,0x15202a)
     detail(f,.25,.24,u-.27,.26,.21,trim)
     detail(f,3.51,.33,u-.09,1.03,.37,0x11151b)
     ad(f,3.51,.526,u-.22,.92,id,2.6)
     if(rand()<.42){
      const color=choose([0xa32115,0x17524e,0x283549,0xaa4613])
      detail(f,2.92,.57,u-.14,.135,1.19,color)
      detail(f,2.821,1.16,u-.14,.21,.062,color)
     }
     detail(f,2.795,.415,u-.66,.035,.058,0xffcf85,bulb)
     if(m===0&&rand()<.83){
      const y=5.1+rand()*2.6,g=f-u/2+.34
      detail(g,y,.94,.23,3.79,1.08,0x242634)
      for(const side of [-1,1])ad(g+side*.124,y,.94,3.71,1.01,id,2.4,side*pi/2,pi/2)
      detail(g,y+1.38,.41,.1,.095,1,0x292833)
      detail(g,y-1.38,.41,.1,.095,1,0x292833)
     }
     if(rand()<.65){
      detail(f,5.55,.19,1.05,.68,.43,0x959997)
      for(let l=-2;l<=2;l++)detail(f,5.55+l*.098,.414,.89,.043,.03,0x2a3238)
     }
     const [xx,zz]=pos(f,1.1)
     inst(pools,xx,.118,zz,10,7,1,a,choose([0x644131,0x384855,0x6a3729]),-pi/2)
    }
   }
   for(let t=7;t<len-4;t+=11){
    const [x,z]=pos(t,3.65)
    poles.push([x,z])
    if(t%33===7){
     detail(t,3.72,3.65,.14,7.36,.14,0x28343b)
     detail(t,.61,3.65,.26,1.13,.26,0x23272c)
     detail(t,7.33,5.17,.12,.12,3.25,0x26313c)
     detail(t,7.36,6.92,.47,.21,1.35,0x25272d)
     detail(t,7.24,6.92,.394,.055,1.16,0xffe2a9,bulb)
     const [u,v]=pos(t,6.92)
     inst(pools,u,.012,v,14,15,1,a,0x97714a,-pi/2)
     lamps.push([u,7.2,v])
     detail(t,4.31,3.65,.17,2.13,.84,0x356d7e)
     for(const side of [-1,1])ad(t+side*.094,4.31,3.65,2.1,.81,29,1.1,side*pi/2,pi/2)
    }else{
     detail(t,1.39,3.65,.18,2.68,.18,0x493321)
     const h=5.7+rand()*2.3
     for(let n=0;n<3;n++)inst(leaves,x,h*.5+1.85,z,h,h,1,a+n*pi/3,choose([0xb9ab7e,0xc9ac91,0xcfd390,0xb9dbe1]))
     detail(t,.19,3.65,1.24,.18,.96,0x34363a)
    }
   }
   if(len>52){
    const t=len-2
    detail(t,2.94,3.64,.19,5.84,.19,0x343640)
    detail(t,5.77,7.62,.145,.131,8.15,0x343640)
    detail(t,5.31,9.87,.38,.55,1.92,0x0b1320)
    for(const side of [-1,1]){
     for(let g=0;g<3;g++)detail(t+side*.204,5.33,9.87+.61*(g-1),.057,.309,.309,(a===0||a===pi)?g===2?0x14ff96:0x202220:g===0?0xfc3723:0x19191b,bulb)
     ad(t+side*.113,6.42,6.59,4.72,1.19,33+Math.floor(rand()*7),1.05,side*pi/2)
    }
    detail(t,6.42,6.59,.205,1.21,4.77,0x505961)
    for(let n=0;n<4;n++){
     detail(1+n*1.59,.566,3.94,.16,.919,.16,0x222328)
     detail(1+n*1.59,.947,3.94,.165,.072,.165,0xe4bd72)
    }
   }
  }
 }
 for(let i=0;i<145;i++){
  const a=i*2.4,r=590+rand()*260
  building(cos(a)*r,sin(a)*r,26+rand()*43,22+rand()*40,44+rand()*196)
 }
 // Namsan ridge and the illuminated observation deck to the south.
 const tower=group(scene,-35,0,735)
 const cylinder=(rt,rb,h,y,m)=>mesh(new T.CylinderGeometry(rt,rb,h,48),m,tower,0,y,0)
 const white=metal(0xe1e3e1),obs=metal(0x334161),lit=flat(0xffc275,3)
 cylinder(5,10,165,149,white);cylinder(17,10,12,222,white);cylinder(17,17,19,237,obs)
 for(const y of [228,236,244,249])cylinder(17.8,17.8,1.7,y,lit)
 cylinder(1,4,81,283,white)
 for(let i=0;i<4;i++)cylinder(4-i*.72,4-i*.72,7,258+i*17,flat(0xf33623,2))
 batch(tower)
 for(const [key,cell] of cells){
  const root=group(scene)
  for(const [m,list] of cell){
   const geo=m===sign||m===leaves||m===pools?quad:unit
   const instanced=new T.InstancedMesh(geo,m,list.length)
   list.forEach(([matrix,tint],i)=>{instanced.setMatrixAt(i,matrix);instanced.setColorAt(i,tint)})
   root.add(instanced)
  }
  if(key!=='far')lods.push([root,...key.split('/').map(n=>Number(n)*72+36)])
 }
 return {walks,poles,update(x,z,low){
  for(const [o,u,v] of lods)o.visible=hypot(x-u,z-v)<(low?135:201)
 }}
}
