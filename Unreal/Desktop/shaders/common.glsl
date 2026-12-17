#version 330
uniform mat4 light;
uniform vec3 sun,eye;
uniform float time;
uniform int weather;
uniform int lampCount;
uniform vec3 lamps[16];
vec3 street(vec3 pos,vec3 n,vec3 r,vec3 base,float gloss){
    vec3 lightSum=vec3(0.);
    for(int i=0;i<lampCount;i++){
        vec3 delta=lamps[i]-pos;
        float d=dot(delta,delta);
        if(d>1156.||delta.z<0.)continue;
        vec3 l=delta*inversesqrt(d+.001);
        float falloff=(1.-smoothstep(340.,1156.,d))*smoothstep(.18,.55,l.z)*73./(d+18.);
        vec3 tone=mix(vec3(1.,.63,.31),vec3(.64,.83,1.),smoothstep(.25,.78,fract(lamps[i].x*.15)));
        lightSum+=tone*falloff*(base*max(.02,dot(n,l))+gloss*pow(max(0.,dot(l,r)),88.));
    }
    return lightSum;
}
// Three local fields on the same lattice. Use the diffuse receiver normal
// to keep points on the front and back of thin walls in different cells.
uniform sampler3D concourse;
uniform vec3 concourseDoor,clinicOrigin;
// The second field stores the clinic in (inward, right, up) metres.
// The world axes are east, south and up. Rotate into the probe grid
// for the lookup and transpose that basis for the light direction.
vec3 clinicFrame(vec3 d){
    return vec3(.93334448*d.x-.35898202*d.y,.35898202*d.x+.93334448*d.y,d.z);
}
vec3 clinicWorld(vec3 d){
    return vec3(.93334448*d.x+.35898202*d.y,-.35898202*d.x+.93334448*d.y,d.z);
}
vec3 clinicLight(vec3 pos,vec3 n,vec3 reflected,vec3 base,float gloss,float wrap){
    vec3 offset=pos-clinicOrigin;
    if(clinicOrigin.x==0.||dot(offset,offset)>241.)return vec3(0.);
    vec3 cell=(clinicFrame(offset+n*.092)+vec3(11.2,6.133333,.8))*7.5;
    const vec3 size=vec3(176.,92.,52.);
    vec3 edge=min(cell,size-cell);
    if(any(lessThanEqual(edge,vec3(0.))))return vec3(0.);
    float fade=smoothstep(.0,6.1,min(edge.x,edge.y))*smoothstep(.0,2.,edge.z);
    vec3 uv=(clamp(cell,vec3(.5),size-.5)+vec3(0.,0.,84.))/vec3(176.,92.,348.);
    vec4 lamp=textureLod(concourse,uv,0.);
    vec4 normal=textureLod(concourse,uv+vec3(0.,0.,52./348.),0.);
    vec3 bounce=textureLod(concourse,uv+vec3(0.,0.,104./348.),0.).rgb;
    vec3 moment=clinicWorld(normal.xyz*2.-1.);
    float strength=min(1.,length(moment));
    vec3 direction=moment/max(strength,.02);
    float facing=max(.0,(dot(n,direction)+wrap+.062)/(1.062+wrap));
    float beam=mix(.25,facing,strength);
    float occlusion=1.-.59*smoothstep(.13,.68,lamp.a);
    float spec=pow(clamp(dot(reflected,direction),.0,1.),16.+42.*strength)*strength;
    float sunlit=weather==0?.81:weather==3?1.03:.93;
    vec3 incident=8.*lamp.rgb*lamp.rgb;
    vec3 ambient=2.74*bounce*bounce;
    return fade*sunlit*occlusion*(1.-.47*normal.w)*(incident*(base*beam+gloss*spec)+base*ambient);
}
vec3 concourseVolume(vec3 pos,vec3 n,vec3 reflected,vec3 base,float gloss,float wrap){
    if(concourseDoor.x==0.)return vec3(0.);
    vec3 cell=(pos-concourseDoor+n*.137+vec3(11.2,8.,.6))*5.;
    const vec3 size=vec3(176.,92.,28.);
    vec3 edge=min(cell,size-cell);
    if(any(lessThanEqual(edge,vec3(0.))))return vec3(0.);
    float fade=smoothstep(.0,9.,min(edge.x,edge.y))*smoothstep(.0,2.,edge.z);
    vec3 uv=clamp(cell,vec3(.5),size-.5)/vec3(176.,92.,348.);
    vec4 direct=textureLod(concourse,uv,0.);
    vec4 bent=textureLod(concourse,uv+vec3(0.,0.,28./348.),0.);
    vec3 bounce=textureLod(concourse,uv+vec3(0.,0.,56./348.),0.).rgb;
    vec3 vector=bent.xyz*2.-1.;
    float length1=min(1.,length(vector));
    vec3 direction=vector/max(.02,length1);
    float facing=dot(n,direction);
    float spread=.10+wrap;
    float diffuse=.25*(1.-length1)+length1*max(0.,(facing+spread)/(1.+spread));
    float rim=max(0.,dot(reflected,direction));
    float glint=pow(rim,8.+36.*length1)*length1;
    float shadow=1.-.70*smoothstep(.18,.68,direct.a);
    float fixture=weather==3?2.1:weather==1?1.46:weather==2?1.27:1.04;
    float dim=weather==0?.6:weather==3?.08:.36;
    vec3 incident=direct.rgb*direct.rgb*8.;
    vec3 indirect=bounce*bounce*2.;
    return fade*shadow*fixture*(1.-bent.w*dim)*
           (incident*(base*diffuse+gloss*glint)+1.68*base*indirect);
}

// Third brick, in bridge station/outward/up metres. The horizontal
// transform is orthogonal and symmetric in the renderer's east/south frame.
uniform vec3 hanOrigin;
vec3 hanFrame(vec3 d){
    return vec3(-.59579375*d.x-.80313748*d.y,-.80313748*d.x+.59579375*d.y,d.z);
}
vec3 hanLight(vec3 pos,vec3 n,vec3 ray,vec3 base,float gloss,float wrap){
    vec3 d=pos-hanOrigin;
    if(dot(d,d)>1264.)return vec3(0.);
    vec3 cell=(hanFrame(d+n*.152)+vec3(23.1,3.7,.53))/.2625;
    const vec3 size=vec3(176.,92.,36.);
    vec3 edge=min(cell,size-cell);
    if(any(lessThanEqual(edge,vec3(0.))))return vec3(0.);
    float fade=smoothstep(0.,5.,min(edge.x,edge.y))*smoothstep(.0,2.,edge.z);
    vec3 uv=(clamp(cell,vec3(.5),size-.5)+vec3(0.,0.,240.))/vec3(176.,92.,348.);
    vec4 lamps=textureLod(concourse,uv,0.);
    vec4 moment=textureLod(concourse,uv+vec3(0.,0.,36./348.),0.);
    vec3 ambient=textureLod(concourse,uv+vec3(0.,0.,72./348.),0.).rgb;
    vec3 direction=hanFrame(moment.xyz*2.-1.);
    float len=min(1.,length(direction));
    direction/=max(.02,len);
    float facing=max(.0,(dot(n,direction)+.092+wrap)/(1.092+wrap));
    float soft=mix(.295,facing,len);
    float spec=pow(clamp(dot(direction,ray),0.,1.),9.+40.*len)*len;
    vec3 indirect=2.48*ambient*ambient;
    vec3 direct=8.*lamps.rgb*lamps.rgb;
    float occlusion=1.-.58*smoothstep(.19,.72,lamps.a);
    float gain=weather==3?1.43:weather==2?1.12:weather==1?.88:.27;
    return fade*gain*occlusion*(base*(direct*soft+indirect)+direct*(gloss*spec));
}

// White-balance the apron for the cool river facing the warm soffit.
// The reflected wash is the integrated solid angle of the light bank.
// Keep the effect off characters seen through the deck or across the road.
uniform vec3 stageIrradiance;
vec3 apronLight(vec3 lit,vec3 pos,vec3 n,vec3 v,vec3 albedo,float sheen){
    if(hanOrigin.x==0.||weather==0)return lit;
    vec3 p=hanFrame(pos-hanOrigin);
    float footprint=(1.-smoothstep(11.,19.,abs(p.x)))*
            (1.-smoothstep(9.,13.,abs(p.y-9.)))*(1.-smoothstep(2.9,5.1,abs(p.z-1.4)));
    if(footprint<.001)return lit;
    float strength=weather==3?1.:weather==1?.31:.61;
    vec3 gaze=hanFrame(n);
    float soft=clamp(.16+.84*dot(gaze,vec3(-.63,.70,.338)),0.,1.);
    float foil=clamp(dot(gaze,vec3(.59,-.78,.18)),0.,1.);
    float edge=pow(max(.0,1.-clamp(dot(n,v),0.,1.)),2.);
    float gloss=pow(max(.0,dot(hanFrame(reflect(-v,n)),vec3(-.32,.905,.28))),19.);
    vec3 lamp=stageIrradiance*vec3(2.14,6.8,13.66);
    vec3 result=lit*vec3(.45,.588,.796);
    result+=lamp*(albedo*soft+sheen*(.062*gloss+.097*edge));
    result+=vec3(1.,.534,.22)*foil*(.084*albedo+.108*edge*sheen);
    return mix(lit,result,footprint*strength);
}

// Near-field emitters in the timber seat. The two long lamps are
// integrated along the closest part of the rail. Their falloff reaches
// the actor's coat, the pavement and the curved lid of each deck.
uniform vec3 listening,benchOrigin;
vec3 benchAccent(){
    return listening.y>1.5?vec3(1.,.49,.13):listening.y>.5?vec3(.20,.76,1.):vec3(.29,1.,.82);
}
vec3 benchLamp(vec3 d,vec3 n,vec3 ray,vec3 base,float gloss,float spread,float power){
    float q=dot(d,d);
    vec3 toward=d*inversesqrt(.0001+q);
    float soft=(max(0.,dot(n,toward)+spread)+.068)/(1.+spread);
    float spec=.67*pow(max(0.,dot(ray,toward)),18.);
    return power*(base*soft+spec*gloss)/(q+.31);
}
vec3 concourseLight(vec3 pos,vec3 n,vec3 reflected,vec3 base,float gloss,float wrap){
    vec3 result=concourseVolume(pos,n,reflected,base,gloss,wrap);
    if(hanOrigin.x!=0.)result+=hanLight(pos,n,reflected,base,gloss,wrap);
    if(clinicOrigin.x!=0.)result+=clinicLight(pos,n,reflected,base,gloss,wrap);
    vec3 local=pos-benchOrigin;
    if(concourseDoor.x==0.||dot(local,local)>64.)return result;
    const vec3 u=vec3(.8660254,-.5,0.), back=vec3(-.5,-.8660254,0.);
    float along=dot(u,local);
    vec3 foot=u*clamp(along,-1.12,3.1)-.28*back+vec3(0.,0.,.19)-local;
    vec3 rim=u*clamp(along,-1.1,3.)+.072*back+vec3(0.,0.,1.43)-local;
    vec3 d=-.38*u-.08*back+vec3(0.,0.,2.15)-local;
    float light=weather==3?.82:weather==1?.61:weather==2?.54:.24;
    float beat=1.-listening.z;
    float pulse=.89+.11*sin(listening.x*2.12-3.*along)+beat;
    vec3 gold=vec3(1.,.625,.366);
    vec3 glow=gold*benchLamp(foot,n,reflected,base,gloss,wrap,.61);
    glow+=gold*benchLamp(rim,n,reflected,base,gloss,.34,.48);
    glow+=benchAccent()*benchLamp(d,n,reflected,base,gloss,.16,.85)*pulse;
    return result+light*glow*(1.-smoothstep(28.,64.,dot(local,local)));
}

// Window form factors. An oriented, metre-wide emitter stays soft across
// the body instead of jumping from one nearest point light to the next.
uniform int displayCount;
uniform vec3 displayOrigin[6], displayFace[6], displayLight[6];
vec3 solidEdge(vec3 a,vec3 b){
    vec3 axis=cross(a,b);
    float s=max(.0001,length(axis));
    return axis*(atan(s,dot(a,b))*(.159154943/s));
}
vec3 shopFill(vec3 pos,vec3 n,vec3 r,vec3 base,float gloss,float roughness){
    vec3 sum=vec3(0.);
    for(int i=0;i<displayCount;++i){
        vec3 org=displayOrigin[i]-pos;
        vec3 outward=vec3(displayFace[i].xy,0.);
        float forward=-dot(outward,org);
        float d2=dot(org,org);
        if(forward<=.024||d2>=190.)continue;

        float w=displayFace[i].z;
        vec3 u=vec3(outward.y,-outward.x,0.);
        vec3 span=u*w, high=vec3(0.,0.,1.408);
        vec3 a=normalize(org-span-high), b=normalize(org+span-high);
        vec3 c=normalize(org+span+high), d=normalize(org-span+high);
        // Normalised first moment of the solid angle subtended by the glass.
        vec3 l=solidEdge(a,b)+solidEdge(b,c)+solidEdge(c,d)+solidEdge(d,a);
        float area=length(l);
        float incident=dot(n,l);
        // Smoothly light the portion of a wide emitter above the local horizon.
        float width=.011+.59*area*min(1.,2.*sqrt(area));
        float direct=incident>width?incident:pow(max(0.,incident+width),2.)/(4.*width);

        // Project the reflection cone onto the same rectangle. The transom
        // and door jambs make a distinct catchlight on a wet surface.
        float q=-dot(r,outward);
        float spec=0.;
        if(q>.016&&gloss>0.){
            float travel=forward/q;
            vec3 plane=travel*r-org;
            vec2 local=abs(vec2(dot(plane,u),plane.z));
            float band=.016+travel*roughness;
            vec2 overlap=1.-smoothstep(vec2(w,1.41)-band,vec2(w,1.41)+band,local);
            float tail=min(1.,(w*1.41)/max(.005,band*band));
            float bar=min(abs(local.x-.947),min(local.x,abs(plane.z-.935)));
            float fall=1.-.77*(1.-smoothstep(.02,.052,bar))*(1.-smoothstep(.02,.19,band));
            spec=gloss*overlap.x*overlap.y*tail*fall*smoothstep(.016,.34,q);
        }
        float depth=(1.-smoothstep(39.,190.,d2))*smoothstep(.024,.214,forward);
        float day=weather==3?1.42:weather==1?1.12:weather==2?1.05:.98;
        sum+=displayLight[i]*(day*depth)*(base*(direct+.039*area)+spec);
    }
    return sum;
}

// Low angle transmission through fine strands and the thin pile of a
// fabric. The lobe follows each window as the head turns. No camera light.
vec3 windowRim(vec3 pos,vec3 n,vec3 view,vec3 axis,float wrap){
    float edge=1.-clamp(dot(view,n),0.,1.);
    vec3 sum=vec3(0.);
    for(int i=0;i<displayCount;++i){
        vec3 dir=displayOrigin[i]-pos;
        float outM=-dot(dir.xy,displayFace[i].xy);
        if(outM<.024||dot(dir,dir)>130.)continue;
        vec2 u=vec2(displayFace[i].y,-displayFace[i].x);
        float width=displayFace[i].z;
        dir.xy-=u*clamp(.72*dot(dir.xy,u),-width,width);
        dir.z+=.52;
        float d2=dot(dir,dir);
        vec3 l=normalize(dir);
        float behind=smoothstep(-.21,.79,-dot(l,view));
        float side=smoothstep(-.69,.51,dot(l,n));
        float angle=dot(axis,normalize(l+view+vec3(0.,0.,.0001)));
        float anisotropy=.29+.71*exp(-12.*angle*angle);
        float through=side*(.023+.41*behind)*(.14+edge*edge);
        float veil=(.096+.45*side)*wrap*behind;
        float falloff=(1.-smoothstep(25.,108.,d2))*(width*2.)/(d2+width*2.+1.);
        sum+=displayLight[i]*falloff*smoothstep(.024,.26,outM)*(through+veil)*anisotropy;
    }
    return sum*(weather==3?1.6:weather==1?1.31:1.04);
}
float hash(vec2 p){
 vec3 k=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
 k+=dot(k,k.yzx+33.33);return fract((k.x+k.y)*k.z);
}
float noise(vec2 p){
 vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
vec3 haze(){
 return weather==3?vec3(.061,.073,.128):weather==0?vec3(.72,.815,.94):
        weather==1?vec3(.62,.59,.58):vec3(.38,.48,.53);
}
uniform sampler2D cloudDeck;
uniform vec3 skyGrid,skyWarp,nextWarp;
vec4 cloudAt(vec3 d,vec3 warp,float page){
    vec3 v=vec3(d.xy,0.)+warp*max(d.z,0.);
    float l1=max(.00001,abs(v.x)+abs(v.y)+v.z);
    vec2 p=vec2(v.x-v.y,v.x+v.y)*(.5/l1)+.5;
    p=clamp(p,vec2(.5*skyGrid.x),vec2(1.-.5*skyGrid.x));
    return textureLod(cloudDeck,vec2(p.x,(4./9.)*(p.y+page)),0.);
}
uniform vec3 cloudCentre,nextCentre;
float projectedCloud(vec2 ground,vec2 centre,float page){
    vec2 p=(ground-centre)/6400.;
    float edge=1.-smoothstep(.41,.494,max(abs(p.x),abs(p.y)));
    vec2 uv=clamp(p+.5,vec2(2.*skyGrid.x),vec2(1.-2.*skyGrid.x));
    float t=textureLod(cloudDeck,vec2((page+uv.x)*.25,(8.+uv.y)/9.),0.).r;
    return mix(1.,t,edge);
}
float skylightAt(vec3 world){
    if(skyGrid.x==0.||weather>=2)return 1.;
    vec2 ground=world.xy-world.z*sun.xy/max(.05,sun.z);
    float t=projectedCloud(ground,cloudCentre.xy,skyGrid.y);
    if(skyGrid.z>0.)t=mix(t,projectedCloud(ground,nextCentre.xy,1.-skyGrid.y),skyGrid.z);
    // Indirect scattering keeps a soft light even in dense cloud shadow.
    return mix(.39,1.06,sqrt(max(.0,t)));
}
// Seoul's city glow washes out the faint stars. Keep the moon behind
// the volume and model a gibbous phase on a small sphere, not a flare.
float moonlight(vec3 ray,float mu){
    if(mu<.99990)return 0.;
    vec3 right=normalize(cross(vec3(0.,0.,1.),sun));
    vec2 p=vec2(dot(ray,right),dot(ray,cross(sun,right)))/.0066;
    float r2=dot(p,p);
    float rim=1.-smoothstep(.846,1.16,r2);
    vec3 n=vec3(p,sqrt(max(.0,1.-r2)));
    float phase=smoothstep(-.03,.36,dot(n,vec3(-.66,.26,.71)));
    float maria=.63*noise(p*2.3+19.)+.37*noise(p*5.8+3.4);
    return rim*(.041+phase*(1.84-.89*smoothstep(.29,.68,maria)));
}
vec3 sky(vec3 d){
    float y=max(.0,d.z);
    bool dusk=weather==1,wet=weather==2,night=weather==3;
    vec3 zenith=night?vec3(.002,.005,.019):dusk?vec3(.021,.068,.172):
                wet?vec3(.115,.174,.249):vec3(.019,.142,.414);
    float mu=clamp(dot(sun,d),0.,1.);
    vec3 horizon=haze();
    if(dusk)horizon+=vec3(1.27,.38,.035)*pow(mu,4.);
    vec3 clear=mix(horizon,zenith,1.-exp(-y*(dusk?4.28:4.46)));
    vec4 clouds=vec4(0.,0.,0.,1.);
    if(skyGrid.x>0.&&y>.01){
        clouds=cloudAt(d,skyWarp,skyGrid.y);
        if(skyGrid.z>0.)clouds=mix(clouds,cloudAt(d,nextWarp,1.-skyGrid.y),skyGrid.z);
    }
    vec3 tint=night?vec3(.58,.75,.98):dusk?vec3(1.,.561,.226):vec3(1.,.912,.8);
    float power=night?.022:wet?.033:dusk?1.34:.72;
    float disc=wet?0.:night?moonlight(d,mu):27.*smoothstep(.999934,.99997,mu);
    float halo=.33*pow(mu,5.5)+.89*pow(mu,42.)+4.1*pow(mu,542.);
    vec3 space=clear+tint*(power*halo+disc);
    if(night)space+=vec3(.063,.075,.09)*pow(mu,3300.);
    return clouds.rgb+space*clouds.a;
}



// Mip-filtered land use from the same measured ten-metre survey as
// the walkable street. Four channels represent roofs, foliage, water
// and the road network. Keeping the signal continuous avoids a bright
// line at the boundary where individual street lamps drop out.
uniform sampler2D districtMap;
uniform int hasDistricts;
vec4 district(vec2 p,float lod){
    if(hasDistricts==0)return vec4(0.);
    vec2 uv=((p+vec2(19000.,15000.))*.1+.5)/vec2(3800.,3200.);
    return textureLod(districtMap,uv,lod);
}
vec3 streetGrid(vec2 p,vec4 land){
    float group=noise(p*.002);
    float lamps=pow(noise(p*.21),3.);
    float occupancy=smoothstep(.012,.063,land.r);
    float avenue=smoothstep(.058,.42,land.a);
    float primary=smoothstep(.32,.77,land.a);
    vec3 lit=mix(vec3(.75,.58,.404),vec3(1.,.495,.166),primary);
    lit*=avenue*(.019+.15*lamps+primary*(.054+.265*lamps))*(.37+.68*group);
    return (lit+vec3(1.,.81,.62)*occupancy*lamps*.064)*(weather==3?1.:.17);
}
vec3 shoreLight(vec3 p,vec3 r,float range){
    // Follow the water reflection across the street atlas. Short trails
    // below the bridge line and longer, cooler ones below bank towers.
    vec2 ray=r.xy/max(.14,r.z);
    float glitter=noise(p.xy*.41);
    float lod=clamp(range*.00016,.0,2.1);
    float roads=0.,towers=0.;
    for(int i=0;i<6;++i){
        float h=6.+float(i)*(4.+float(i));
        vec4 v=district(p.xy+ray*h,lod+.21*float(i));
        roads=max(roads,v.a*v.b*(1.-.133*float(i)));
        towers=max(towers,v.r*.86+v.a*(1.-v.b)*.19);
    }
    vec3 lamp=vec3(1.,.558,.227)*roads*roads*.34;
    vec3 windows=vec3(.804,.807,.888)*towers*.079;
    return (lamp+windows)*(.18+2.*glitter*glitter);
}
// Both depth ranges sample this surface in world metres. Let the wind
// turn the sky reflection, widening it as finer ripples become sub-pixel.
// The river must retain its radiance as a high-resolution tile streams in.
vec3 hanRiver(vec3 p,vec3 view,float range,float visibility,bool lights){
    float fine=1.-smoothstep(115.,634.,range);
    vec2 wind=vec2(.918,.397);
    vec2 grid=mat2(wind,vec2(-wind.y,wind.x))*p.xy;
    float swell=noise(grid*vec2(.037,.143)+vec2(.018,-.114)*time);
    float crest=noise(grid*vec2(.21,.59)+vec2(-.074,.207)*time);
    float chop=0.;
    if(fine>0.)chop=fine*(noise(grid*vec2(.83,2.72)+vec2(.037,-.54)*time)-.5);
    vec2 tilt=vec2(.016,-.031)*(swell-.5)+
              vec2(.042,.022)*(crest-.5)*(.38+.62*fine)+vec2(.049,-.082)*chop;
    if(weather==2)tilt*=1.46;
    vec3 n=normalize(vec3(tilt,1.));
    vec3 r=reflect(-view,n);
    float facing=clamp(dot(n,view),0.,1.);
    float rim=pow(1.-facing,4.);
    float light=mix(visibility,1.,smoothstep(230.,615.,range));
    vec3 fill=weather==3?vec3(.053,.066,.111):weather==2?vec3(.23,.302,.386):
              weather==1?vec3(.298,.286,.32):vec3(.41,.52,.68);
    vec3 water=vec3(.021,.067,.078)*fill*(.78+.34*swell)*(.49+.51*light);
    vec3 reflection=sky(normalize(vec3(r.xy,abs(r.z))));
    // Integrate the disc over a footprint instead of blinking single pixels.
    float alignment=clamp(dot(r,sun),0.,1.);
    float streak=pow(alignment,mix(196.,696.,fine));
    vec3 glint=weather==3?vec3(.182,.188,.268):weather==1?vec3(2.8,1.38,.46):
               weather==0?vec3(2.14,1.95,1.62):vec3(0.);
    reflection=min(reflection,vec3(1.59+fine*1.46));
    water+=reflection*(.085+.61*rim)*(.85+.26*crest+.17*chop)*(.46+.54*light);
    water+=glint*light*streak*(.22+crest*crest+chop*.32);
    if(lights&&(weather==3||weather==1)){
        vec3 bank=shoreLight(p,r,range);
        water+=bank*(weather==3?1.86:.42)*(.53+.81*crest+.42*chop);
    }
    return water;
}
// A shallow, denser layer at street level and a long falloff over
// elevated ground. The foreground, shop glass and far survey share it.
vec3 aerial(vec3 color,vec3 d){
    float dist=length(d);
    if(dist<11.)return color;
    float height=max(0.,eye.z+d.z*.5-55.);
    float air=exp(-height*.0013);
    float lower=weather==2?.00116:weather==3?.00057:weather==1?.000417:.00029;
    float upper=weather==2?.000512:weather==3?.000144:weather==1?.000123:.000099;
    float depth=upper*max(0.,dist-11.)*(.49+.51*air)+lower*air*420.*(1.-exp(-max(.0,dist-11.)/420.));
    float extinction=exp(-depth)*(1.-smoothstep(24400.,31500.,dist));
    float mu=clamp(dot(d,sun)/dist,0.,1.);
    vec3 mist=haze();
    if(weather==1)mist+=vec3(1.16,.39,.038)*pow(mu,4.);
    if(weather==0)mist+=vec3(.242,.179,.128)*pow(mu,9.);
    float below=clamp(-d.z/dist,0.,1.);
    if(weather<2)mist*=mix(vec3(1.),vec3(.53,.64,.77),smoothstep(.01,.42,below));
    // Deepen the blue at longer range under a clear sky, leaving
    // the lower, warm layer of suspended dust close to the street.
    if(weather==0)mist*=mix(vec3(1.),vec3(.74,.867,1.),smoothstep(1300.,7000.,dist));
    return mix(mist,color,extinction);
}

// Local soft shadows across a face or a fold. The wide city map still
// decides whether a facade blocks the sun. One texel here spans 1-4 mm.
// Do the division by eight only at the depth comparison (a 4 m half span).
uniform vec3 contactKey;
uniform mat4 contactLight[2];
uniform sampler2D contactMap;
uniform float contactRadius;
uniform int contactCount;

float castVisibility(int layer,vec3 relativePos,vec3 n){
    if(layer>=contactCount)return 1.;
    float texels=float(textureSize(contactMap,0).y);
    float mm=2.*contactRadius/texels;
    vec3 l=layer==0?contactKey:sun;
    float side=1.-abs(dot(n,l));
    vec3 biased=relativePos+n*(mm*(.71+.48*side)+.00041);
    vec3 q=(contactLight[layer]*vec4(biased,1.)).xyz*.5+.5;
    float bounds=max(max(abs(q.x-.5),abs(q.y-.5)),abs(q.z-.5));
    if(bounds>.478)return 1.;
    vec2 coord=vec2((q.x+float(layer))*.5,q.y);
    vec2 scale=vec2(.5,1.)/texels;
    // Average separation from the occluder controls penumbra width.
    float sum=0.,weight=.01;
    for(int i=0;i<7;i++){
        float a=2.399963*float(i);
        vec2 xy=vec2(cos(a),sin(a))*sqrt(float(i))*(layer==0?1.57:.84);
        float delta=8.*(q.z-textureLod(contactMap,coord+scale*xy,0.).x);
        float hit=smoothstep(.0,mm*1.4,delta);
        sum+=hit*clamp(delta,.0,.15);
        weight+=hit;
    }
    if(weight<.011)return 1.;
    float penumbra=layer==0?.18:.057;
    float radius=clamp(.98+penumbra*(sum/weight)/mm,1.,layer==0?9.:5.);
    float filtered=0.;
    for(int j=0;j<18;j++){
        float t=(float(j)+.5)/18.;
        float a=2.399963*float(j);
        float r=radius*sqrt(t);
        vec2 xy=vec2(cos(a),sin(a))*r;
        float delta=8.*(q.z-textureLod(contactMap,coord+scale*xy,0.).x);
        float bias=mm*(.38+r*side*.83);
        filtered+=smoothstep(bias,bias+.00094+mm*1.5,delta);
    }
    return 1.-filtered*(1.-smoothstep(.36,.478,bounds))/18.;
}

// Sunlight on close pavements. The wide cascade covers the skyline and
// the moving 32 m cascade resolves a boot, the bag in a hand and railings.
uniform sampler2D streetDepth;
uniform mat4 streetLight;
uniform float streetSpan, streetRange;

float streetSample(vec2 px,vec2 offset,float z,vec2 slope){
    ivec2 tap=ivec2(px+offset);
    float dz=(z-texelFetch(streetDepth,tap,0).x)*streetRange;
    // Correct the receiver plane at the *texel centre*, even on an incline.
    return dz+dot(vec2(tap)+.5-px,slope);
}

float closeSun(float wide,vec3 relative,vec3 n){
    if(streetSpan==0.)return wide;
    vec3 q=(streetLight*vec4(relative,1.)).xyz*.5+.5;
    float edge=max(abs(q.x-.5),abs(q.y-.5));
    float blend=(1.-smoothstep(.375,.48,edge))*(1.-smoothstep(18.,26.,length(relative)));
    if(blend<=0.)return wide;
    float count=float(textureSize(streetDepth,0).x);
    float pitch=2.*streetSpan/count;
    vec2 px=q.xy*count;
    float facing=dot(n,sun);
    vec2 slope=(mat3(streetLight)*n).xy;
    slope*=streetSpan*pitch/((facing>=0.?1.:-1.)*max(.28,abs(facing)));
    float bias=.003+pitch*mix(.99,.24,abs(facing));
    // Search for a blocker in the neighbourhood. Sun angular radius
    // controls the penumbra as the occluder separates from its shadow.
    float sum=0.,weight=.001;
    for(int i=0;i<9;i++){
        float a=2.399963*float(i);
        vec2 o=vec2(cos(a),sin(a))*sqrt(float(i))*1.16;
        float gap=streetSample(px,o,q.z,slope);
        float hit=smoothstep(bias,bias+pitch*.7,gap);
        sum+=hit*clamp(gap,0.,24.);
        weight+=hit;
    }
    if(weight<.01)return mix(wide,1.,blend);
    float radius=clamp(1.22+.0051*sum/(weight*pitch),1.22,8.);
    float covered=0.;
    for(int i=0;i<22;i++){
        float a=2.399963*float(i);
        float r=radius*sqrt((float(i)+.5)/22.);
        vec2 o=vec2(cos(a),sin(a))*r;
        float gap=streetSample(px,o,q.z,slope);
        float shift=bias+max(0.,.32-abs(facing))*pitch*r;
        covered+=smoothstep(shift,shift+pitch*.62,gap);
    }
    return mix(wide,1.-covered/22.,blend);
}

// R holds open sky, GB the horizontal first moment of the visible
// hemisphere. Interpolate from pavement level to an adult's eye line.
uniform vec3 skyOrigin;
uniform sampler2D skyField;
vec3 streetExposure(vec3 p,vec3 n){
    if(skyOrigin.z==0.)return vec3(1.,0.,0.);
    vec2 away=(p.xy+.44*n.xy-skyOrigin.xy)*skyOrigin.z;
    vec2 range=abs(p.xy-eye.xy)*skyOrigin.z;
    float blend=smoothstep(.23,.42,max(range.x,range.y));
    if(blend>=1.)return vec3(1.,0.,0.);
    vec2 at=(away+.5)*vec2(1.,.5);
    vec4 ground=textureLod(skyField,at,0.);
    vec4 head=textureLod(skyField,at+vec2(0.,.5),0.);
    float z=p.z-ground.w;
    blend=max(blend,smoothstep(4.,13.,z));
    return mix(mix(ground.rgb,head.rgb,smoothstep(.21,1.69,z)),vec3(1.,0.,0.),blend);
}
vec3 vaultLight(vec3 field,vec3 normal){
    // Warm bounce from neighbouring walls is most visible when the
    // sky is narrow. Retain a minimum diffuse component on the pavement.
    float sky=clamp(field.x+1.28*dot(field.yz,normal.xy),0.,1.12);
    float night=float(weather==3);
    return mix(vec3(.41,.345,.285)+night*.11, vec3(1.), sky);
}

// A wet path returns a broader, cooler reflection than dry concrete.
// The brighter surface below the umbrella is also visible under a hat brim.
vec3 pavementLight(vec3 field,vec3 n,vec3 view,float shade){
    if(skyOrigin.z==0.)return vec3(0.);
    float wet=float(weather==2);
    vec3 bounce=weather==1?vec3(.28,.16,.097):weather==3?vec3(.076,.066,.061):
                mix(vec3(.20,.155,.11),vec3(.315,.34,.36),wet);
    vec3 forward=normalize(view+vec3(field.yz*.75,-.52));
    float facing=clamp(.29+.71*dot(n,forward),0.,1.);
    float energy=.52+.48*field.x;
    return bounce*energy*(.42+.21*shade)*facing;
}

// Three-band diffuse irradiance, signed before reconstruction. The DC
// term and directional moments use the same order as irradiance.frag.
uniform sampler2D irradianceField;
uniform int hasBounce;
vec4 streetIrradiance(vec3 n){
    vec4 value=texelFetch(irradianceField,ivec2(0,0),0)
              +texelFetch(irradianceField,ivec2(1,0),0)*n.x
              +texelFetch(irradianceField,ivec2(2,0),0)*n.y
              +texelFetch(irradianceField,ivec2(0,1),0)*n.z
              +texelFetch(irradianceField,ivec2(1,1),0)*(n.x*n.y)
              +texelFetch(irradianceField,ivec2(2,1),0)*(n.y*n.z)
              +texelFetch(irradianceField,ivec2(0,2),0)*(n.z*n.x)
              +texelFetch(irradianceField,ivec2(1,2),0)*(n.x*n.x-n.y*n.y)
              +texelFetch(irradianceField,ivec2(2,2),0)*(3.*n.z*n.z-1.);
    return max(vec4(0.),value);
}

// The only local screen light in this batch belongs to the wearer.
// Axes carry the walking scale. W stores the dimmer, zero for an empty palm.
uniform mat4 passLight;
vec3 screenBounce(vec3 relativePos,vec3 normal,out float contact){
    contact=1.;
    if(passLight[3].w<=0.)return vec3(0.);
    vec3 d=relativePos-passLight[3].xyz;
    float inv=1./dot(passLight[0].xyz,passLight[0].xyz);
    vec3 local=(d*mat3(passLight))*inv;
    vec3 extent=max(abs(local)-vec3(.00465,.035,.074),vec3(0.));
    // Between a fingertip and the chassis there is very little open sky.
    contact=1.-.44*exp(-128.*length(extent));
    vec3 toLight=-d-.00465*passLight[0].xyz;
    vec2 nearest=clamp(local.yz,vec2(-.031,-.069),vec2(.031,.069));
    toLight+=mat3(passLight)*vec3(0.,nearest);
    float range2=dot(toLight,toLight)*inv;
    vec3 l=toLight*inversesqrt(max(1.e-10,dot(toLight,toLight)));
    float back=smoothstep(.002,.007,-local.x);
    float visible=clamp(.16+.84*dot(l,normal),0.,1.);
    float offAxis=max(.0,dot(l,passLight[0].xyz)*sqrt(inv));
    float exposure=weather==3?.052:weather==2?.039:weather==1?.034:.022;
    // Bound the near end of the falloff at the physical panel scale.
    return vec3(.704,.947,1.)*(visible*back*offAxis*passLight[3].w*exposure/(.063+range2));
}
