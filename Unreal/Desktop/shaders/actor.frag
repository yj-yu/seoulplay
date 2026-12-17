in vec3 P,N,C,localPoint;
in vec2 U;
uniform int catType,griddle,attendant;
flat in int code;
uniform vec3 paint,coatTint,trimTint,skinTint,hairTint,canopyTint;
uniform int avatar,portraitLight;
uniform float braking,roadSpeed;
uniform int coachwork;
uniform int ghost,rival,witness,fitting,weave;
uniform mat4 model;
uniform samplerCube environment;
uniform sampler2D plate;
uniform sampler2DShadow shadow;
out vec4 frag;
uniform float serviceClock;
uniform int serviceMode;
uniform vec3 phoneTint,transit;
uniform sampler2D passMap;
uniform vec3 bagRain;
#include "fabric_rain.glsl"
#include "bus.glsl"

float meterLine(vec2 p,vec2 a,vec2 b){
    vec2 d=b-a;
    return length(p-a-d*clamp(dot(p-a,d)/dot(d,d),0.,1.));
}

// Four journey cards at 4 pixels/mm. Hold the header and the bottom
// bar still as the thumb moves the line by one 19 mm stop per stroke.
vec3 transfers(vec2 mm){
    vec2 mapUV=vec2(.25*transit.z+.125+mm.x/256.,-mm.y/256.);
    vec2 dx=dFdx(mapUV),dy=dFdy(mapUV);
    float band=mm.y>39.?72.:mm.y< -59.?169.:96.+19.*transit.y;
    vec3 ink=textureGrad(passMap,mapUV+vec2(0.,band/256.),dx,dy).rgb;
    return pow(ink,vec3(1.92))*transit.x;
}

float segment08(vec2 p){
    vec2 tube=max(abs(p)-vec2(.11,.245),vec2(0.));
    return abs(length(tube)-.123);
}

// Drive the displays from the same state that feeds the dialogue, so the
// preview, consent, upload and local erasure all survive a camera change.
vec3 displayPanel(vec2 uv,bool recorder){
    vec2 p=uv*vec2(-2.,1.);
    float aa=clamp(length(fwidth(p))*.55,.002,.07);
    vec3 ink=vec3(.004,.013,.019);
    vec3 mint=vec3(.29,.88,.77), orange=vec3(1.,.46,.11);
    if(recorder){
        float cell=round(p.x*11.);
        float t=cell*1.604+serviceClock*5.9;
        float m=.5+.27*sin(t)+.23*sin(cell*.72-serviceClock*3.6);
        float h=.023+(.43*m+.09)*(.78+.22*cos(cell*.47));
        if(serviceMode==2)h=.012;
        float bar=length(vec2(p.x-cell/11.,max(0.,abs(p.y)-h)));
        float line=(1.-smoothstep(.017-aa,.017+aa,bar))*step(abs(cell),15.);
        float dotRec=length(p-vec2(-1.3,.57));
        ink+=(serviceMode==2?vec3(.15):mix(mint,orange,.8*smoothstep(.65,1.,m)))*line;
        ink+=(serviceMode==2?vec3(.12):serviceMode==1?mint:orange)*
            (1.-smoothstep(.044-aa,.044+aa,dotRec));
        if(serviceMode==2){
            vec2 s=p-vec2(0.,.34);
            float off=meterLine(vec2(abs(s.x),s.y),vec2(.0,.0),vec2(.145,.145));
            off=min(off,meterLine(vec2(abs(s.x),s.y),vec2(.0,.0),vec2(.145,-.145)));
            ink+=orange*(1.-smoothstep(.033-aa,.033+aa,off));
        }else{
            float x=serviceMode==1?1.4:2.8*fract(.31*serviceClock)-1.4;
            ink+=mix(vec3(.09),mint,1.-step(x,p.x))*(1.-smoothstep(.012-aa,.012+aa,
                    meterLine(p,vec2(-1.39,-.58),vec2(1.39,-.58))));
        }
    }else{
        float num=min(segment08(p+vec2(1.18,0.)),segment08(p+vec2(.54,0.)));
        num=min(num,meterLine(p,vec2(-.75,0.),vec2(-.33,0.)));
        ink+=mint*(1.-smoothstep(.047-aa,.047+aa,num));
        vec2 q=p-vec2(.83,0.);
        float ring=abs(length(q)-.49);
        ink+=vec3(.06,.16,.18)*(1.-smoothstep(.018-aa,.018+aa,ring));
        if(serviceMode>=2){
            float mark=min(meterLine(q,vec2(-.24,0.),vec2(-.061,-.16)),
                           meterLine(q,vec2(-.061,-.16),vec2(.223,.166)));
            ink+=mint*(1.-smoothstep(.047-aa,.047+aa,mark));
        }else{
            q.y+=.064*sin(serviceClock*3.7);
            float chevron=meterLine(vec2(abs(q.x),q.y),vec2(.0,-.17),vec2(.227,.058));
            chevron=min(chevron,meterLine(q,vec2(0.,-.129),vec2(0.,.213)));
            ink+=(serviceMode==1?orange:mint)*(1.-smoothstep(.043-aa,.043+aa,chevron));
        }
    }
    float matrix=mix(.89,1.,smoothstep(.02,.09,aa));
    return ink*(matrix+.10*cos(p.y*242.)*(1.-smoothstep(.009,.021,aa)));
}

void main(){
    if(ghost==1 && mod(floor(gl_FragCoord.x)+floor(gl_FragCoord.y),2.)==0.)discard;
    vec3 n=normalize(N),v=normalize(eye-P);
    if(dot(n,v)<0.)n=-n;
    // Ripstop and webbing. Keep the stitches and weave registered to the
    // bag through a turn, and fade frequencies above the pixel footprint.
    float clothTone=1.;
    float rainBeads=0.;
    if(code==32){
        // Panel-local stitched binding, the grain of coated fabric and
        // droplets. Attenuate the weave before its first aliasing octave.
        vec2 st=localPoint.xy;
        float pixel=max(.00001,length(fwidth(st)));
        float fine=1.-smoothstep(.0007,.003,pixel);
        float seam=min(U.x,1.-U.x)*max(.034,U.y)*.51;
        float bound=1.-smoothstep(.004,.006+pixel,seam);
        float rim=1.-smoothstep(.001,.008+pixel,abs(U.y-.943));
        float tape=1.-smoothstep(.012,.017+pixel,1.-U.y);
        float stitch=(1.-smoothstep(.0002,.00065+pixel,abs(seam-.0031)))*
                      smoothstep(.26,.45,fract(128.*U.y));
        float weaveGrid=sin(st.x*1180.)*sin(st.y*1180.);
        clothTone=(.93+.15*noise(st*36.)+.064*fine*weaveGrid-.58*bound-.25*rim-.40*tape+.29*stitch);
        vec2 local=st*78.,tile=floor(local);
        vec2 center=.22+.56*vec2(hash(tile+3.7),hash(tile-91.));
        vec2 d=fract(local)-center;
        float rad=.08+.103*hash(tile+51.2);
        rainBeads=(1.-smoothstep(.52*rad,rad+pixel*39.,length(d)))*
                  step(.76,hash(tile+8.6))*fine*smoothstep(.0,.34,n.z);
        n=normalize(n+mat3(model)*vec3(rainBeads*d*4.,0.));
    }
    if(code==58){
        // Pull-up leather. The top of the fold is lighter where the
        // wax has stretched. Filter the pebbled grain in object space.
        vec2 st=localPoint.yz+vec2(.39,-.69)*localPoint.x;
        float detail=1.-smoothstep(.00082,.0037,length(fwidth(st)));
        float drift=noise(st*vec2(54.,33.));
        float wear=noise(st*vec2(151.,96.)+.14*drift);
        float skin=noise(st*710.+drift*2.)-.5;
        float crossGrain=noise(st*vec2(604.,853.)+wear)-.5;
        float turn=smoothstep(.187,.237,localPoint.z);
        float lines=sin(234.*st.y+wear*3.+drift*9.)*turn;
        clothTone=.77+.15*turn+.19*wear+.17*(drift-.5)+detail*(skin*.28+lines*.05);
        vec3 micro=vec3(.0,.13*skin,.14*crossGrain)*detail;
        micro.z+=.051*lines+.046*(wear-.5);
        n=normalize(n+mat3(model)*micro);
    }
    if(code==24){
        vec3 p=localPoint;
        vec2 st=vec2(p.y+.38*p.x, p.z-.21*p.x);
        float size=length(fwidth(st));
        float yarn=1.-smoothstep(.0008,.003,size);
        float grain=noise(st*428.)-.5;
        float warp=noise(st*vec2(36.,136.));
        float lift=noise(st*vec2(19.,24.));
        vec2 grid=abs(fract(st*131.)-.5);
        float strand=(1.-smoothstep(.014,.11,min(grid.x,grid.y)))*yarn;
        float crease=sin(57.*p.z+p.y*27.+lift*2.1);
        clothTone=(.81+.19*warp+.26*(lift-.55)+.10*crease+.41*grain*yarn+.19*strand);
        vec3 slope=vec3(.0, .10*(warp-.5)+grain*.099*yarn, .101*crease+.06*strand+.16*(lift-.5));
        n=normalize(n+mat3(model)*slope);
    }
    // Keep rain on the equipment draw only. Jacket buttons and indoor
    // bags go through this same program even during a storm.
    float damp=0.,drops=0.;
    if(bagRain.x>0.){
        vec2 chart=localPoint.yz+vec2(.26,-.57)*localPoint.x;
        float facing=smoothstep(-.28,.86,n.z);
        float wick=noise(chart*vec2(27.,12.)+7.14);
        float pool=.34*noise(chart*vec2(156.,33.))+.66*wick;
        float stain=smoothstep(.18,.97,pool+.31*facing-.15);
        damp=(.21+.39*facing+.4*stain)*bagRain.x;
        drops=fabricRain(localPoint,P-eye,n,bagRain,damp*(code==24?.68:1.));
    }
    // Droplets stay in the same place on the clear coat as the car
    // steers. Keep the edge of each bead below the pixel Nyquist limit.
    float glaze=0.;
    if(weather==2 && ((coachwork==1 && (code==1||code==5)) ||
                      (coachwork==3 && code>=78 && code<=81))){
        vec3 axis=abs(transpose(mat3(model))*n);
        vec2 uv=axis.z>max(axis.x,axis.y)?localPoint.xy:
                axis.y>axis.x?localPoint.xz:localPoint.yz;
        float fine=1.-smoothstep(.0016,.009,length(fwidth(uv)));
        vec2 st=uv*vec2(79.,66.);
        vec2 cell=floor(st);
        vec2 pos=.23+.54*vec2(hash(cell+15.),hash(cell-12.8));
        vec2 d=fract(st)-pos;
        float radius=.083+.165*hash(cell+16.1);
        float cap=(1.-smoothstep(.47*radius,radius+.046,length(d)))*
           step(.51-.18*max(n.z,0.),hash(cell+8.25))*fine;
        vec3 q=axis.z>max(axis.x,axis.y)?vec3(d,0.):
               axis.y>axis.x?vec3(d.x,0.,d.y):vec3(0.,d);
        if(code==81 && coachwork==3)cap*=1.-windshield(localPoint);
        glaze=cap;
        n=normalize(n+mat3(model)*q*cap*2.87);
    }
    vec3 q=(light*vec4(P+.12*n,1.)).xyz*.5+.5;
    float lit=any(greaterThan(abs(q.xy-.5),vec2(.499)))?.65:texture(shadow,q-vec3(0,0,.00007));
    lit=closeSun(lit,P-eye,n)*skylightAt(P);
    if(contactCount>1)lit*=castVisibility(1,P-eye,n);
    vec3 r=reflect(-v,n),env=sky(r);
    float lod=code==5||(code>=28&&code<=31)?.6:code==1?1.1:2.6;
    if(coachwork==1&&code==1)lod=weather==2?.46:.73;
    if(coachwork==3&&code>=78&&code<=81)lod=code==81?.57:1.04;
    if(code==72 || code==74 || code==76)lod=coachwork==2?1.15+1.6*smoothstep(8.,35.,roadSpeed):1.37;
    if(code==22||code==60)
        lod=clamp(log2(max(1.,.5*float(textureSize(environment,0).x)*length(fwidth(r)))),.42,2.7);
    vec4 reflection=textureLod(environment,r,lod);
    env=env*(1.-clamp(reflection.a,0.,1.))+reflection.rgb;
    vec3 base=code==1?paint:pow(C,vec3(2.2))*clothTone;
    if(code==59)base=phoneTint;
    if(code==32)base*=canopyTint;
    if(code==27 && attendant==1)base=vec3(.019,.27,.30);
    if(code==22){
        // A curved, multi-coated element. Keep the reflected street
        // in world space, including the fainter return from the rear face.
        // Filter both images by their footprint on the cube map.
        float edge=pow(1.-clamp(dot(n,v),0.,1.),5.);
        float top=smoothstep(-.14,.88,U.y);
        float rim=smoothstep(.69,.97,length(U));
        float film=.036+top*.053+.48*edge;
        vec3 tint=mix(vec3(.64,.83,.93),vec3(.73,.68,.99),top);
        vec3 front=clamp(env,0.,2.8);
        vec3 axis=normalize(model[0].xyz);
        vec3 backRay=reflect(-v,normalize(mix(n,axis*sign(dot(axis,n)),.071)));
        vec4 back=textureLod(environment,backRay,max(1.35,lod));
        vec3 rear=clamp(back.rgb+sky(backRay)*(1.-back.a),0.,2.);
        vec3 reflected=tint*(front+.32*rear);
        if(fitting==1){
            float key=smoothstep(.08,.12,r.z)*(1.-smoothstep(.29,.31,r.z));
            reflected=tint*(.18+key*smoothstep(.17,.22,abs(r.y)));
        }
        float sunSpot=pow(clamp(dot(r,sun),.0,1.),1200.)*lit*float(fitting!=1 && weather<2);
        vec3 glint=.023*rim*tint*(.15+.85*top)+sunSpot*.69;
        frag=vec4(film*reflected+glint,.054+.058*top+.68*edge+.039*rim);
        return;
    }
    if(code==18){
        vec3 p=localPoint;
        float tuft=noise(p.yz*310.+p.x*83.);
        float wave=p.x*80.+p.z*24.+noise(p.xy*17.+p.z*7.)*4.;
        float stripe=smoothstep(.51,.85,sin(wave)+.18*tuft);
        vec3 ginger=mix(vec3(.80,.332,.096),vec3(.39,.114,.039),stripe*.81);
        vec3 ash=mix(vec3(.39,.38,.36),vec3(.066,.054,.06),stripe);
        vec3 charcoal=vec3(.038,.04,.052);
        vec3 cream=vec3(.89,.83,.69);
        float mask=noise(p.xz*11.+p.y*5.);
        base=catType==0?ginger:catType==1?ash:catType==2?mix(cream,charcoal,smoothstep(.25,.29,mask)):
             catType==3?mix(cream,ginger,smoothstep(.57,.63,mask)):
             mix(mix(charcoal,ginger,smoothstep(.28,.32,mask)),cream,smoothstep(.52,.56,mask));
        base*=.88+.22*tuft;
    }
    if(code==8){
        float folds=U.y*38.+.92*sin(6.28*U.x)+.27*sin(16.*U.x);
        float seam=abs(fract(U.y*7.+.13*sin(6.28*U.x))-.5);
        float fine=1.-smoothstep(.001,.006,length(fwidth(localPoint)));
        float fibres=(noise(U*vec2(264.,522.))-.5)*fine;
        float thread=step(.43,fract(U.x*144.))*(1.-smoothstep(.014,.021,seam))*fine;
        base*=.93+.055*sin(folds)+.025*sin(folds*2.4)+.22*thread;
        if(weave!=0){
            vec2 cloth=vec2(U.x*9.,U.y*7.);
            cloth.x+=mod(floor(cloth.y),2.)*.5;
            float swatch=mod(floor(cloth.x)+2.*floor(cloth.y),5.);
            vec3 teal=weave==2?vec3(.08,.22,.48):vec3(.035,.27,.27);
            vec3 rust=weave==2?vec3(.26,.39,.57):vec3(.81,.215,.117);
            vec2 hem=min(fract(cloth),1.-fract(cloth));
            base*=swatch<2.?teal:swatch<4.?rust:vec3(1.);
            if(min(hem.x,hem.y)<.021)base=vec3(.06);
        }
        base*=coatTint*(.76+.22*fibres+.24*smoothstep(.002,.033,seam));
    }
    if(code==9)base*=.59+1.8*trimTint;
    if(code==10)base*=.71+.45*trimTint.g;
    if(code==11)base*=.32+3.*trimTint.r;
    if(code==12)base=trimTint;
    bool skin=code==16 || (avatar==1 && code==10);
    if(skin)base=skinTint*(code==16?base:vec3(.90));
    if(code==17){
        float strands=sin(U.x*101.+U.y*18.)*.06+sin(U.x*51.-U.y*14.)*.055;
        base*=hairTint*(.96+strands);
    }
    if(witness==3){
        vec3 key=normalize(vec3(.48,.64,.77));
        float wrap=max(0.,.23+.77*dot(n,key));
        vec3 fill=vec3(.29,.34,.416)+vec3(.93,.65,.43)*wrap;
        float rim=pow(1.-max(0.,dot(n,v)),3.)*max(.0,n.x);
        float shine=pow(max(.0,dot(normalize(v+key),n)),31.);
        vec3 litColor=base*fill+vec3(.33,.51,.64)*rim+vec3(.06,.052,.043)*shine;
        litColor*=.44+.56*smoothstep(0.,.65,P.z);
        frag=vec4(litColor,1.);
        return;
    }
    if(witness==2){
        vec3 lamp=normalize(vec3(.48,.23,.85));
        float rim=pow(max(0.,1.-abs(dot(n,v))),3.);
        vec3 soft=vec3(.49,.56,.62)+vec3(.88,.75,.59)*max(0.,dot(n,lamp));
        frag=vec4(base*soft+.15*rim,1.);
        return;
    }
    if(fitting==1){
        float lamp=clamp(dot(n,normalize(vec3(-.85,.47,.82))),0.,1.);
        float edge=pow(max(0.,1.-abs(dot(n,v))),3.);
        vec3 litColor=base*(vec3(.39,.47,.57)+lamp*vec3(.96,.87,.76));
        litColor+=vec3(.21,.36,.48)*edge+.15*pow(max(0.,dot(n,normalize(vec3(.61,-.59,.53)))),4.);
        if(avatar==1){
            // Wrap the key around the cheek and put a narrow highlight in the hair.
            vec3 key=normalize(vec3(-.9,.46,.7));
            float shine=clamp(dot(normalize(key+v),n),0.,1.);
            if(skin)litColor+=base*vec3(.19,.112,.083)*(1.-lamp)+.035*pow(shine,24.);
            if(code==17)litColor+=vec3(.052,.049,.047)*pow(shine,13.);
            if(code==6)litColor+=vec3(.39,.38,.3)*pow(shine,56.);
            if(code==17)litColor-=vec3(.079,.13,.17)*edge;
            if(code==13)litColor=base*1.45;
        }
        if(contactCount>0){
            float vis=castVisibility(0,P-eye,n);
            float key=max(0.,dot(contactKey,n));
            float shine=clamp(dot(n,normalize(contactKey+v)),0.,1.);
            if(code==24 || code==23 || code==21 || code==26 || code==58){
                float metal=float(code==21);
                float fabric=code==58?.42:float(code==24);
                litColor=base*(vec3(.33,.37,.42)*(.90+.24*n.z)+vec3(.93,.84,.76)*key*vis);
                float lobe=(.092+.21*metal)*pow(shine,mix(73.,19.,fabric))*(1.-.83*fabric);
                litColor+=vec3(.052,.073,.091)*edge*clothTone;
                litColor+=vis*(lobe+.052*metal*smoothstep(.10,.26,r.z));
                litColor+=base*.34*float(code==26);
            }
            litColor*=.59+.41*vis;
        }
        frag=vec4(pow(max(vec3(0.),litColor),vec3(.4545)),1.);
        return;
    }

    float b=pow(1.-max(.0,dot(n,v)),4.);
    float diffuse=max(.0,dot(n,sun));
    vec3 key=weather==0?vec3(1.3,1.18,1.):weather==1?vec3(1.71,.8,.4):vec3(.31,.36,.48);
    vec3 color=base*(diffuse*lit*key+vec3(.25,.31,.39)*(.72+.35*n.z));
    if(weather==1)
        color+=.36*street(P,n,r,base,code==1?.98:.27);
    if(weather==3){
        key=vec3(.1,.16,.33);
        color=base*(vec3(.13,.19,.34)+diffuse*lit*key)+street(P,n,r,base,code==1?.98:.27);
    }
    if(code>=8 && code<70){
        // Soft fill from the street, with a rim on the shell and canopy.
        float rim=pow(1.-max(.0,dot(v,n)),2.7);
        color+=base*vec3(.29,.243,.22)*(weather==3?.45:1.)*(.84+.16*n.z);
        color+=vec3(.115,.13,.16)*rim*(.5+.5*n.z);
        if(code==10)color+=base*vec3(.19,.114,.082)*(.6+.4*dot(v,n));
    }
    // Indirect fill under the brow and a warm edge on the portrait meshes.
    if(code==14 || code==15 || code==16 || code==17){
        vec3 softbox=normalize(v+.74*cross(v,vec3(0,0,1))+vec3(0,0,.57));
        vec3 p=localPoint;
        float edge=pow(1.-max(0.,dot(n,v)),3.);
        float keyDot=max(0.,dot(n,softbox));
        float halfDot=max(0.,dot(n,normalize(softbox+v)));
        vec3 bounce=weather==1?vec3(1.08,.77,.59):weather==3?vec3(.52,.64,.84):vec3(.92,.94,1.);
        vec3 diffuseLight=key*lit*diffuse*.42+vec3(.135,.151,.19)+bounce*(.096+.58*keyDot);
        if(code==14||code==16){
            // Local facial landmarks remain fixed as the resident turns.
            vec2 y=vec2(abs(p.y),p.z);
            vec2 cheek=(y-vec2(.056,.009))/vec2(.031,.021);
            vec2 socket=(y-vec2(.038,.046))/vec2(.026,.018);
            float face=smoothstep(.066,.102,p.x);
            float redness=face*exp(-dot(cheek,cheek));
            float shade=face*exp(-dot(socket,socket));
            float pores=noise(p.yz*472.+p.x*53.)-.5;
            base*=1.+.056*pores;
            base*=vec3(1.09,.71,.76)*redness+vec3(1.-redness);
            base*=1.-.38*shade-.19*smoothstep(.054,.09,p.z)*face;
            float wrap=pow(1.-keyDot,2.);
            color=base*(diffuseLight+vec3(.19,.06,.037)*wrap);
            color+=vec3(.123,.068,.047)*edge+.064*pow(halfDot,26.)*(1.+.47*pores);
        }else{
            float fibre=noise(vec2(U.x*123.+p.z*19.,p.z*14.));
            float band=exp(-pow(abs(n.z-.29)*4.,2.));
            color=base*diffuseLight*(.69+.62*fibre);
            color+=bounce*(.021*pow(halfDot,27.)+.056*band*keyDot*(.21+fibre));
            color+=vec3(.115,.101,.092)*edge;
        }
    }
    if(code==21){
        float metal=pow(1.-clamp(dot(v,n),0.,1.),4.);
        float spec=pow(max(0.,dot(normalize(v+sun),n)),64.)*lit;
        color=base*(vec3(.37,.42,.5)+key*diffuse*lit*.63);
        color+=min(env,vec3(1.3))*(.057+.32*metal)+.29*spec;
    }
    if(code==58){
        float wet=float(weather==2)*smoothstep(-.22,.62,n.z);
        float lightDot=max(0.,dot(normalize(v+sun),n));
        float sheen=pow(lightDot,mix(52.,136.,wet));
        color*=1.-.21*wet;
        color+=clamp(env,0.,1.2)*(.016+.046*wet+.093*b)*clothTone;
        color+=key*lit*sheen*(.081+.24*wet);
    }
    if(code==23 || code==26 || code==27 || code==59){
        // Moulded PC shell, with a fine pebbled finish and polished edges.
        vec2 st=vec2(localPoint.y+.47*localPoint.x,localPoint.z-.67*localPoint.x);
        float sand=noise(st*685.);
        float wear=noise(st*131.+17.);
        float fleck=smoothstep(.74,.92,sand)*smoothstep(.57,.74,wear);
        float grazing=pow(1.-clamp(dot(v,n),0.,1.),4.);
        float wet=float(weather==2);
        float direct=pow(max(.0,dot(n,normalize(sun+v))),mix(104.,198.,wet));
        float scuff=1.-(.17*fleck+.06*sand);
        float tape=float(code==26);
        color=color*scuff+base*(.029*wear+.18*tape);
        if(contactCount>0){
            float occ=castVisibility(0,P-eye,n);
            color*=.55+.45*occ;
        }
        vec3 specular=clamp(env,0.,1.46)*(.046+.19*grazing+.03*wet);
        color+=scuff*(specular+key*direct*lit*(.68+.54*wet));
        color+=vec3(.076,.075,.066)*smoothstep(.57,.72,r.z);
    }
    if(code==30 || code==31){
        float edge=pow(1.-clamp(dot(n,v),0.,1.),4.);
        color=displayPanel(U,code==31)+clamp(env,0.,1.87)*(.041+.34*edge);
        color+=vec3(.036,.047,.059)*smoothstep(.14,.87,U.y);
    }
    if(code==28 || code==29){
        // Hard-coated smoked polycarbonate and a separately bevelled
        // convex optic. Recess the iris behind the cover using parallax.
        float fresnel=pow(1.-clamp(dot(n,v),0.,1.),4.);
        vec3 rays=clamp(env,0.,2.15);
        float line=smoothstep(.04,.08,r.z)-smoothstep(.14,.21,r.z);
        float direct=pow(max(.0,dot(n,normalize(v+sun))),266.)*lit;
        color=base*(.64+.27*key*diffuse*lit);
        if(code==29){
            vec2 pupil=U+.22*vec2(dot(v,model[1].xyz),dot(v,model[2].xyz));
            float h=length(pupil);
            float iris=(smoothstep(.35,.44,h)-smoothstep(.84,.91,h));
            float ring=smoothstep(.67,.70,h)-smoothstep(.73,.77,h);
            float radial=cos(h*68.);
            color=vec3(.002,.004,.007)+base*((.78+.39*radial)*iris+.89*ring);
            float pearl=length(U+vec2(.31,-.39));
            color+=vec3(.69,.75,.82)*(1.-smoothstep(.06,.16,pearl));
            color+=vec3(.07,.16,.21)*smoothstep(.54,.96,-U.y);
            line*=.27;
            rays*=.44;
        }
        color+=(.079+.53*fresnel)*rays+vec3(.05,.072,.088)*line+key*direct*.84;
    }
    if(code==24){
        color*=.86;
        color+=base*.12;
        float halfLight=clamp(dot(n,normalize(v+sun)),0.,1.);
        color+=key*lit*.027*clothTone*pow(halfLight,23.);
    }
    if(code==32){
        float through=1.-smoothstep(-.42,.07,n.z);
        float edge=pow(1.-clamp(dot(n,v),0.,1.),2.);
        float crown=max(0.,dot(n,normalize(v+vec3(-.26,-.39,.9))));
        color=base*(.44+.36*through+.19*n.z+.21*diffuse*lit);
        color+=env*(.033+.148*edge)*(.45+.55*n.z);
        color+=vec3(.108,.143,.186)*pow(crown,24.);
        color+=rainBeads*(vec3(.14,.19,.23)+.6*env);
        color+=base*through*(.084+.196*smoothstep(.46,1.,U.y));
    }
    if(code==33){
        float rim=pow(1.-min(1.,abs(dot(n,v))),2.);
        color=mix(vec3(.118,.189,.24),env*.88,rim)+vec3(.49)*pow(max(0.,n.z),21.);
    }
    if(portraitLight!=0){
        vec3 soft=normalize(v+.5*vec3(.5,-.28,.9));
        float fill=max(0.,dot(n,soft));
        float rim=pow(1.-abs(dot(v,n)),3.)*max(0.,n.z+.17);
        if(code==14||code==16||code==10){
            color=mix(color,base*vec3(1.02,.92,.87)*(.46+.57*fill),.24);
            color+=vec3(.135,.061,.043)*rim;
        }
        if(code==8||code==9||code==0||code==6)
            color+=vec3(.024,.032,.041)*fill+vec3(.18,.23,.28)*rim;
        if(code==15||code==17)
            color+=vec3(.21,.17,.15)*rim;
    }
    if(code==18){
        float rim=pow(1.-abs(dot(v,n)),3.);
        color+=base*.16+vec3(.14,.12,.082)*rim;
    }
    vec3 site=vaultLight(streetExposure(P,n),n);
    color*=mix(site,vec3(1.),weather>=2?.22:clamp(diffuse*lit*.82,.0,.82));
    if(contactCount>0){
        float hit=castVisibility(0,P-eye,n);
        color*=.63+.37*hit;
        color+=base*hit*(.16*max(0.,dot(contactKey,n)));
    }
    float spec=pow(max(.0,dot(r,sun)),370.);
    float gloss=code==5?.81:code==1?.48:code==6?.56:code>=8?.005:.018;
    if(code==1){
        color*=.71+.42*pow(1.-abs(dot(v,n)),2.);
        color+=paint*env*(.23+.42*b);
        if(rival==1&&abs(U.y-.5)<.018)color+=vec3(.54,.13,.024);
    }
    color+=gloss*(env*(.28+b*1.43)+key*lit*spec*9.);
    if(griddle!=0){
        vec3 q=localPoint;
        float pool=max(0.,1.-abs(q.y)*.78);
        color+=base*vec3(.93,.56,.245)*(.42+.52*pool)*(.81+.13*n.z);
        if(code==19){
            vec2 p=q.xy;
            float ring=length(p);
            float toasted=noise(p*47.)+.32*noise(p*128.);
            float crust=smoothstep(.51,.89,toasted)*(.4+.6*smoothstep(.048,.13,ring));
            float oil=max(.0,dot(n,normalize(v+vec3(-.21,.3,1.))));
            float bubbles=noise(p*225.+noise(p*137.));
            float edge=smoothstep(.114,.149,ring);
            color=base*vec3(1.43,1.14,.93)*(.72+.31*n.z)*(1.-.63*crust);
            color*=.77+.4*bubbles;
            color=mix(color,vec3(.82,.44,.13),edge*.41);
            color*=1.-.33*smoothstep(.69,.9,bubbles);
            if(C.r<.3)color*=.33;
            color+=vec3(.165,.106,.034)*pow(oil,28.)*noise(p*240.);
        }
        if(code==6&&q.z>.95&&q.z<1.006)color+=.048*noise(q.xy*184.);
    }
    if(bagRain.x>0.&&code!=13){
        float rim=pow(1.-clamp(dot(v,n),0.,1.),3.);
        float skyWeight=smoothstep(-.25,.54,r.z);
        float shine=pow(max(0.,dot(n,normalize(v+sun))),96.);
        vec3 vault=min(env,vec3(.85))*(.4+.6*skyWeight);
        color*=1.-damp*(code==24?.37:.19);
        color+=damp*(vault*(.031+.19*rim)+key*lit*shine*.18);
        color+=drops*(vault*.41+key*lit*(.013+.87*shine));
    }
    color+=shopFill(P,n,r,base,code==1?.129:.048,code==1?.071:.197);
    color+=concourseLight(P,n,r,base,code==1?.13:.042,.04);
    if(code==4) color=pow(texture(plate,U).rgb,vec3(2.2))*(weather==3?.31:.88);
    if(code==13) color=base*1.9;
    if(code==60){
        float facing=clamp(dot(n,v),0.,1.);
        float fresnel=.038+.47*pow(1.-facing,5.);
        vec3 display=transfers(localPoint.yz*1000.);
        color=display*(1.-fresnel)*(.64+.36*facing)+min(env,vec3(2.4))*fresnel;
        color+=key*lit*.33*spec;
    }
    if(code==2) color=vec3(4,6,8);
    if(code==3) color=vec3(1.,.002,.004)*(1.6+braking*9.);
    if(code==7) color=vec3(1.6,.52,.06);
    // Separate the pigment and neutral upper reflection. A low grazing
    // highlight crosses the shoulder without tinting the reflected sky.
    if(coachwork==1 && code==1){
        float facing=clamp(dot(n,v),0.,1.);
        float fresnel=.046+.77*pow(1.-facing,5.);
        float side=smoothstep(-.34,.07,r.z)*(1.-smoothstep(.07,.55,r.z));
        float edge=pow(clamp(dot(r,sun),.0,1.),1550.);
        float fine=1.-smoothstep(.0003,.0031,length(fwidth(localPoint)));
        vec2 st=localPoint.xy+localPoint.z*vec2(.47,1.35);
        float flake=pow(noise(st*1330.),4.)*fine;
        float pigment=(.039+.28*facing)*(.5+.5*max(n.z,.0));
        color=color*(1.-.51*fresnel)+paint*pigment*sqrt(max(env,vec3(0.)));
        color+=env*(fresnel+.038*side+flake*.29);
        color+=key*lit*(2.7*edge+flake*spec);
        color+=glaze*(vec3(.142,.166,.197)+env*.5);
    }
    if(coachwork==1 && code==5){
        float edge=pow(1.-clamp(dot(n,v),0.,1.),5.);
        vec3 glass=vec3(.011,.023,.047)+env*vec3(.55,.805,.94)*(.35+edge*.53);
        color=mix(color,glass,.51);
        color+=glaze*(vec3(.061,.082,.096)+env*.42);
    }
    if(code>=70 && code<=77){
        float shine=code==72?.73:code==73?.24:code==74?.48:code==75?.155:code==76?.316:.091;
        float rim=pow(1.-clamp(dot(n,v),.0,1.),4.);
        if(code==70){
            vec2 weave=localPoint.xy+localPoint.z*vec2(.33,1.);
            float fine=1.-smoothstep(.0006,.0039,length(fwidth(weave)));
            vec2 thread=vec2(weave.x+weave.y,weave.x-weave.y)*1050.;
            float stripe=sin(thread.x)*sin(thread.y);
            color*=1.+.61*fine*stripe;
            shine+=.036*fine*stripe;
        }
        if(code==71){
            float angle=atan(localPoint.z,localPoint.x);
            float tread=sin(angle*64.+abs(localPoint.y)*33.);
            float rotation=smoothstep(1.,8.,roadSpeed);
            float peel=noise(localPoint.xz*450.)-.5;
            float grain=(1.-rotation)*(1.-smoothstep(.0011,.006,length(fwidth(localPoint))));
            float radius=coachwork==3?.45:.355;
            float groove=smoothstep(radius-.006,radius,length(localPoint.xz))*smoothstep(.64,.97,tread);
            color*=1.+grain*(.64*peel-.65*groove);
            shine=weather==2?.093:.017;
        }
        if(coachwork==2 && (code==72||code==73||code==76)){
            // Moving silver faces pick up a broader band of the sky.
            float spinning=smoothstep(4.,31.,roadSpeed);
            float edge=length(localPoint.xz);
            float area=smoothstep(.062,.10,edge)*(1.-smoothstep(.245,.262,edge));
            shine*=1.-area*spinning*.24;
            if(code==73)color*=.87+.13*sin(1380.*edge);
        }
        vec3 plating=code==74?vec3(1.,.725,.414):vec3(.927,.964,1.);
        color+=shine*plating*(env*(.57+.82*rim)+key*lit*spec*2.36);
        color+=shine*plating*mix(.042,.196,smoothstep(-.48,.48,n.z));
    }
    // Small light guides break up the surface of the DRLs and tail bar.
    if(coachwork==1 && code==2){
        float d=abs(localPoint.y);
        float modules=1.-smoothstep(.17,.45,abs(fract(d*31.)-.5));
        float core=.64+.36*modules;
        color=vec3(3.3,5.5,7.8)*core;
    }
    if(coachwork==1 && code==3){
        float notch=smoothstep(.33,.48,abs(fract(localPoint.y*33.)-.5));
        float visibility=1.-smoothstep(.004,.019,fwidth(localPoint.y));
        color*=1.-.54*notch*visibility;
        color+=vec3(.082,.004,.004)*braking;
    }
    if(coachwork==3){
        frag=riverline(color,base,n,v,env,key*lit*spec,glaze);
        return;
    }
    float fog=1.-exp(-pow(length(P-eye)*.00065,1.8));
    frag=vec4(mix(ghost==1?vec3(.05,.84,1.)*(.24+.77*abs(n.z)):color,haze(),fog),1.);
}
