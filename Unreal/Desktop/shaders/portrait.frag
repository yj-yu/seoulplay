in vec3 P,N,L,relative;
in vec2 U;
in float ambient;
flat in int kind;
uniform sampler2D atlas,pores;
uniform samplerCube environment;
uniform mat4 model;
uniform sampler2DShadow shadow;
uniform vec3 tone,dye,detail;
uniform int studio;
uniform float identity,ageMap;
out vec4 frag;
const int SKIN=0,EYE=1,BROW=2,LASH=3,TEETH=4,MOUTH=5,HAIR=6,NECK=7;

float patch2(vec2 p,vec2 size){
    vec2 q=p/size;
    return exp(-dot(q,q));
}
// Each microfacet lobe has a different radius. Widen the reflection as
// it moves below pixel resolution to keep daylight off the aliasing path.
float gloss(vec3 n,vec3 v,vec3 l,float rough){
    vec3 h=normalize(l+v);
    float a=rough*rough;
    float c=clamp(dot(h,n),0.,1.);
    float k=c*c*(a*a-1.)+1.;
    float d=a*a/max(.00001,3.14159*k*k);
    float rim=pow(1.-clamp(dot(h,v),0.,1.),5.);
    float lit=max(.0,dot(l,n));
    float vdot=max(.04,dot(n,v));
    float vis=.5/max(.066,lit*mix(vdot,1.,a)+vdot*mix(lit,1.,a));
    return d*(.029+.5*rim)*lit*vis;
}
vec3 microNormal(vec3 n,vec3 bump){
    vec3 a=dFdx(relative), b=dFdy(relative);
    vec2 c=dFdx(U), d=dFdy(U);
    vec3 right=cross(b,n),up=cross(n,a);
    vec3 x=right*c.x+up*d.x,y=right*c.y+up*d.y;
    float scale=inversesqrt(max(1e-22,max(dot(x,x),dot(y,y))));
    return normalize(n*max(.48,bump.z)+(x*bump.x-y*bump.y)*scale);
}
// Red light travels farther through tissue. Preserve a cool, narrower
// terminator in the other channels, with extra transmission through ears.
vec3 skinWrap(float nl){
    vec3 wrap=vec3(.39,.17,.097);
    return clamp((vec3(nl)+wrap)/(1.+wrap),0.,1.);
}
void main(){
    vec4 swatch=texture(atlas,U);
    if((kind==HAIR||kind==BROW||kind==LASH) && swatch.a<(kind==HAIR?.36:.23))discard;
    vec3 v=normalize(-relative);
    vec3 n=normalize(N);
    if(dot(n,v)<0.)n=-n;
    float fine=1.-smoothstep(.0011,.0035,length(fwidth(L)));
    bool indoor=studio!=0;
    bool sunset=weather==1&&!indoor, night=weather==3&&!indoor;
    bool rain=weather==2&&!indoor;
    // Broad lateral fill from the open street, with the cool sky above it.
    // Tie its position to a single direction for the whole subject.
    vec3 view=normalize(eye-model[3].xyz);
    vec3 side=cross(view,vec3(0.,0.,1.));
    vec3 soft=normalize(view*.72+side*(indoor?.84:.68)+vec3(0.,0.,.67));
    vec3 kicker=normalize(-.42*view-side*.73+vec3(0.,0.,.52));
    vec3 warm=night?vec3(.67,.78,.88):sunset?vec3(1.17,.853,.67):vec3(1.04,.967,.918);
    vec3 ambientSky=night?vec3(.066,.095,.17):sunset?vec3(.178,.207,.29):vec3(.225,.282,.367);
    vec3 lightColor=weather==0?vec3(.99,.902,.801):sunset?vec3(1.24,.69,.39):vec3(.164,.21,.28);
    vec3 back=night?vec3(.94,.46,.208):sunset?vec3(1.05,.54,.29):vec3(.51,.67,.85);
    vec3 q=(light*vec4(P+.046*n,1.)).xyz*.5+.5;
    float visibility=indoor||any(greaterThan(abs(q.xy-.5),vec2(.498)))?0.:texture(shadow,q-vec3(0,0,.00007));
    float shadowKey=castVisibility(0,relative,n);
    float shadowSun=castVisibility(1,relative,n);
    vec3 direct=visibility*lightColor*shadowSun;
    if(contactCount>0)soft=contactKey;
    if (indoor){
        ambientSky=vec3(.215,.26,.33);
        warm=studio==2?vec3(1.14,.78,.54):vec3(1.05,.89,.76);
    }
    // Eye-level bounce from the light pavement. Diffuse skin wraps around
    // the terminator, while the oily layer has its own, narrower highlight.
    float fill=night?.55:sunset?.78:indoor?.92:rain?.82:.754;
    fill*=.335+.665*shadowKey;
    vec3 skyLight=ambientSky*(.71+.41*n.z)+vec3(.048,.028,.017)*max(0.,-n.z);
    skyLight*=.916+.084*shadowKey;
    float key=max(0.,dot(n,soft)), daylight=max(0.,dot(n,sun));
    float contour=max(0.,dot(n,kicker));
    vec3 irradiance=skyLight+direct*daylight+warm*fill*key+.46*back*contour;
    vec3 refl=reflect(-v,n);
    float edge=pow(1.-min(1.,abs(dot(n,v))),3.);
    vec3 base=pow(swatch.rgb,vec3(2.2));
    vec3 color;
    vec3 relief=texture(pores,U).rgb*2.-1.;
    if(kind==SKIN||kind==NECK){
        vec2 face=vec2(abs(L.y),L.z);
        float front=smoothstep(.034,.084,L.x);
        float cheek=patch2(face-vec2(.043,.007),vec2(.023,.019))*front;
        float socket=patch2(face-vec2(.032,.039),vec2(.022,.011))*front;
        float mouth=patch2(face-vec2(0.,-.032),vec2(.022,.009))*front;
        float bridge=patch2(face-vec2(.002,.026),vec2(.012,.028))*front;
        float under=smoothstep(.015,.08,-L.z)*(1.-smoothstep(-.03,.07,L.x));
        float fringe=smoothstep(.062,.117,L.z);
        float pore=(noise(L.yz*1220.+L.x*537.)-.5)*fine;
        float old=step(1.5,ageMap);
        vec3 chart=mix(vec3(.74,.45,.32),vec3(.64,.38,.26),detail.z);
        chart=mix(chart,mix(vec3(.67,.36,.22),vec3(.56,.248,.12),detail.z),old);
        base=base*tone/chart*vec3(.696,.772,.86);
        base*=mix(vec3(1.),vec3(1.089,.79,.844),cheek*.73);
        base*=mix(vec3(1.),vec3(.98,.61,.66),mouth*(1.-.56*detail.z));
        // Pigmentation is fixed to the head, including in the dressing room.
        float freckles=noise(L.yz*483.+L.x*339.+identity);
        float dots=smoothstep(.80,.97,freckles)*cheek*hash(vec2(identity,4.));
        float beard=detail.z*(.2+.8*hash(vec2(identity,1.)))*front;
        float chin=(1.-smoothstep(-.058,.004,L.z))*(1.-mouth);
        float moustache=patch2(face-vec2(.0,-.018),vec2(.026,.006));
        float stubble=beard*max(chin,moustache)*(.17+.29*pore);
        base*=1.+pore*.095-.30*dots-stubble;
        base*=mix(vec3(1.),vec3(.79,.56,.47),.24*ageMap*dots);
        // The thinnest skin is below the lid and over the temples. Small
        // variations here matter at conversational distances.
        float tear=patch2(face-vec2(.031,.027),vec2(.018,.0042))*front;
        float temple=patch2(face-vec2(.06,.039),vec2(.009,.023))*front;
        float hollow=patch2(face-vec2(.036,.020),vec2(.023,.008))*front;
        float fleck=smoothstep(.63,.947,noise(L.yz*1156.+identity+L.x*413.));
        base*=mix(vec3(1.),vec3(.77,.695,.738),hollow*(.51+.11*ageMap));
        base*=mix(vec3(1.),vec3(1.074,1.09,1.12),tear*.81);
        base*=mix(vec3(1.),vec3(.82,.95,1.),temple*.36);
        base*=mix(vec3(1.),vec3(.63,.52,.43),fleck*fine*(.33*cheek+.17*front));
        float occlusion=ambient*(1.-.24*socket)*(1.-.29*under)*(1.-.18*fringe);
        float ear=smoothstep(.058,.075,face.x)*(1.-smoothstep(.043,.078,abs(L.x)));
        float knuckle=patch2(face-vec2(.018,.055),vec2(.027,.008))*front;
        vec3 bump=microNormal(n,vec3(relief.xy*(1.62+.14*old),relief.z));
        vec3 nd=normalize(mix(n,bump,.34));
        vec3 nn=normalize(mix(n,bump,.84));
        vec3 diffuse=skyLight+warm*fill*skinWrap(dot(nd,soft))+direct*skinWrap(dot(nd,sun));
        diffuse+=back*.50*skinWrap(dot(nd,kicker));
        diffuse+=vec3(.16,.043,.012)*ear*(.6+.4*max(.0,-dot(nd,sun)));
        float oil=.54*bridge+.37*knuckle+.77*mouth+.46*tear;
        float rough=clamp(.443+.105*pore-.11*oil+.051*(1.-fine)-.048*float(rain),.29,.6);
        vec3 shine=warm*fill*gloss(nn,v,soft,rough)+direct*gloss(nn,v,sun,rough);
        shine+=back*gloss(nn,v,kicker,rough+.055);
        vec3 broad=warm*fill*gloss(n,v,soft,.65)+direct*gloss(n,v,sun,.64);
        vec3 fuzz=back*pow(edge,1.3)*(.071+.06*contour)*(.33+.67*max(n.z,0.));
        vec3 lipid=shine*(.56+.33*oil+.19*float(rain))+.69*broad;
        color=base*diffuse*occlusion+(lipid+fuzz)*(occlusion*occlusion);
    }else if(kind==EYE){
        // The iris lives behind the cornea. Use a convex optical surface
        // for the broad window reflection and a small, moving catchlight.
        vec2 irisUV=(U*4096.-vec2(4.,2788.))/760.;
        vec2 p=irisUV-(L.y>0.?vec2(.295,.704):vec2(.704,.296));
        float radius=length(p);
        float s=L.y>0.?1.:-1.;
        vec2 curved=vec2(p.x-.13*s*p.y,-p.y-.13*s*p.x);
        vec3 lens=vec3(sqrt(max(.02,1.-dot(curved,curved)*25.)),curved.x*5.18,curved.y*4.84);
        vec3 cornea=normalize(mat3(model)*lens);
        vec3 reflected=reflect(-v,cornea);
        float lid=.39+.61*smoothstep(-.084,.031,p.y);
        float iris=1.-smoothstep(.093,.113,radius);
        float pupil=1.-smoothstep(.038,night?.063:.051,radius);
        float ring=smoothstep(.033,.058,radius)*(1.-smoothstep(.080,.106,radius));
        vec2 azimuth=p/max(radius,.00005);
        float ray=noise(azimuth*24.+radius*63.);
        float fibre=noise(azimuth*73.+radius*14.);
        vec3 pigment=base*vec3(.37,.48,.53)+vec3(.046,.022,.009)*(.19+.72*ray+.42*fibre)*ring;
        pigment=mix(pigment,vec3(.0018,.0011,.0014),pupil);
        vec3 sclera=base*vec3(.79,.712,.676)*(.28+.72*ambient);
        base=mix(sclera,pigment,iris);
        vec3 windowDir=normalize(.83*view+.47*side+vec3(0.,0.,.40));
        // Window highlights and street reflections belong to the cornea.
        // The iris itself receives a warm crescent along its lower edge.
        float spec=pow(max(0.,dot(cornea,normalize(v+windowDir))),489.);
        float caustic=ring*smoothstep(-.03,.066,p.y);
        base+=caustic*vec3(.074,.032,.014)*(.33+.77*ray);
        float secondary=pow(max(0.,dot(cornea,normalize(v+view-.39*side+vec3(0.,0.,.16)))),955.);
        float rim=pow(1.-clamp(dot(cornea,v),.0,1.),4.);
        vec3 lit=base*(.46+.62*irradiance)*lid;
        vec4 streetImage=indoor?vec4(0.):textureLod(environment,reflected,.9);
        vec3 window=mix(vec3(.032,.031,.031),ambientSky,smoothstep(.05,.44,reflected.z));
        vec3 film=clamp(window*(1.-streetImage.a)+streetImage.rgb,0.,1.7);
        float gleam=patch2(p-vec2(.027,-.017),vec2(.012,.0061))*iris;
        float dew=patch2(p+vec2(.032,-.004),vec2(.004,.005))*iris;
        color=lit+film*(.038+.11*rim)+warm*(.64+.36*shadowKey)*(.86*spec+.17*secondary);
        color+=vec3(.94,.90,.86)*(.22*gleam+.13*dew);
    }else if(kind==HAIR||kind==BROW||kind==LASH){
        float ao=ambient*(.6+.4*smoothstep(-.089,.14,L.z));
        float luminance=swatch.r;
        float alpha=swatch.a;
        if(kind==HAIR){
            // A soft, broad anisotropic band follows the UV flow of the cards.
            vec3 dx=dFdx(relative),dy=dFdy(relative);
            vec3 flow=dx*dFdy(U.x)-dy*dFdx(U.x);
            vec3 tangent=flow*inversesqrt(max(dot(flow,flow),1.e-20));
            vec3 scalp=normalize(mat3(model)*vec3((L.x+.006)*.94,L.y*1.13,(L.z-.036)*.78));
            vec3 nh=normalize(mix(n,scalp,.63));
            float h=dot(tangent,normalize(v+soft));
            float lobe=exp(-19.*h*h)+.26*exp(-76.*(h-.24)*(h-.24));
            float strand=noise(vec2(dot(L,vec3(117.,1367.,179.)),L.z*97.));
            float strands=.24+2.54*luminance*luminance;
            base=dye*strands*(1.+fine*.29*(strand-.5));
            float band=exp(-29.*pow(abs(nh.z-.23),2.));
            vec3 spec=warm*(.033*lobe+.071*band+.014*pow(key,10.))*luminance;
            spec+=back*pow(contour,2.)*(.045+.053*lobe)*(.39+luminance);
            vec3 bounce=skyLight+direct*max(0.,dot(nh,sun))+warm*fill*max(0.,dot(nh,soft));
            float silk=pow(1.-clamp(dot(v,nh),0.,1.),3.);
            color=ao*(base*(bounce*.79+.15)+spec*(.30+.70*key*shadowKey)+.06*silk*smoothstep(.015,.16,L.z));
            if(U.y>.963&&U.x<.52){
                // Thin, partly covered locks transmit more light than the base mass.
                float transmission=.067*(1.-alpha)+.059*contour;
                color+=transmission*back*(.48+.35*fine)*luminance;
            }
        }else{
            base=kind==LASH?vec3(.047,.026,.019):mix(dye,vec3(.048,.029,.022),.79);
            if(kind==LASH)base+=detail.z*vec3(.058,.034,.022);
            color=mix(tone*.57,base,pow(alpha,kind==BROW?.88:.55))*(.25+.75*irradiance)*ambient;
        }
    }else{
        base=kind==TEETH?base*vec3(.93,.81,.70):vec3(.095,.023,.022);
        color=base*(.23+.29*irradiance)*(.68+.32*shadowKey);
    }
    if((night||sunset)&&kind!=EYE)color+=.32*street(P,n,refl,base,.08);
    frag=vec4(studio==1?pow(max(color,vec3(0.)),vec3(1./2.2)):color,1.);
}
