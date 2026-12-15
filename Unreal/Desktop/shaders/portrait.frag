in vec3 P,N,L,relative;
in vec2 U;
in float ambient;
flat in int kind;
uniform sampler2D atlas;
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
float gloss(vec3 n,vec3 v,vec3 l,float rough){
    vec3 h=normalize(l+v);
    float a=rough*rough;
    float c=clamp(dot(h,n),0.,1.);
    float k=c*c*(a*a-1.)+1.;
    float d=a*a/max(.00001,3.14159*k*k);
    float rim=pow(1.-clamp(dot(h,v),0.,1.),5.);
    return d*(.029+.55*rim)*max(0.,dot(n,l))*.24;
}
void main(){
    vec4 swatch=texture(atlas,U);
    if((kind==HAIR||kind==BROW||kind==LASH) && swatch.a<(kind==HAIR?.36:.23))discard;
    vec3 v=normalize(-relative);
    vec3 n=normalize(N);
    if(dot(n,v)<0.)n=-n;
    float dist=length(relative);
    float fine=1.-smoothstep(.0011,.0035,length(fwidth(L)));
    bool indoor=studio!=0;
    bool sunset=weather==1&&!indoor, night=weather==3&&!indoor;
    vec3 soft=normalize(v+vec3(.56,-.31,.63));
    vec3 warm=night?vec3(.76,.72,.65):sunset?vec3(1.13,.844,.69):vec3(1.04,.955,.876);
    vec3 ambientSky=night?vec3(.082,.125,.218):sunset?vec3(.235,.27,.355):vec3(.31,.375,.47);
    vec3 lightColor=weather==0?vec3(1.27,1.15,1.01):sunset?vec3(1.62,.75,.36):vec3(.26,.34,.42);
    vec3 q=(light*vec4(P+.046*n,1.)).xyz*.5+.5;
    float visibility=indoor||any(greaterThan(abs(q.xy-.5),vec2(.498)))?0.:texture(shadow,q-vec3(0,0,.00007));
    vec3 direct=visibility*lightColor;
    if (indoor){
        soft=normalize(v+vec3(.69,.45,.64));
        ambientSky=vec3(.34,.39,.47);
        warm=studio==2?vec3(1.14,.78,.54):vec3(1.05,.89,.76);
    }
    // Eye-level bounce from the light pavement. Diffuse skin wraps around
    // the terminator, while the oily layer has its own, narrower highlight.
    float fill=night?.47:sunset?.57:indoor?.82:.64;
    vec3 skyLight=ambientSky*(.71+.41*n.z)+vec3(.048,.028,.017)*max(0.,-n.z);
    float key=max(0.,dot(n,soft)), daylight=max(0.,dot(n,sun));
    vec3 irradiance=skyLight+direct*daylight+warm*fill*key;
    vec3 refl=reflect(-v,n);
    float edge=pow(1.-min(1.,abs(dot(n,v))),3.);
    vec3 base=pow(swatch.rgb,vec3(2.2));
    vec3 color;
    if(kind==SKIN||kind==NECK){
        vec2 face=vec2(abs(L.y),L.z);
        float front=smoothstep(.034,.084,L.x);
        float cheek=patch2(face-vec2(.043,.007),vec2(.023,.019))*front;
        float socket=patch2(face-vec2(.032,.039),vec2(.022,.011))*front;
        float mouth=patch2(face-vec2(0.,-.032),vec2(.024,.010))*front;
        float bridge=patch2(face-vec2(.002,.026),vec2(.012,.028))*front;
        float under=smoothstep(.015,.08,-L.z)*(1.-smoothstep(-.03,.07,L.x));
        float fringe=smoothstep(.062,.117,L.z);
        float pore=(noise(L.yz*1220.+L.x*537.)-.5)*fine;
        float old=step(1.5,ageMap);
        vec3 chart=mix(vec3(.74,.45,.32),vec3(.64,.38,.26),detail.z);
        chart=mix(chart,mix(vec3(.67,.36,.22),vec3(.56,.248,.12),detail.z),old);
        base=base*tone/chart*vec3(.84,.879,.93);
        base*=mix(vec3(1.),vec3(1.10,.81,.82),cheek*.83);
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
        float occlusion=ambient*(1.-.18*socket)*(1.-.29*under)*(1.-.18*fringe);
        vec3 diffuse=irradiance+vec3(.126,.045,.024)*(1.-key)*(.3+.7*front);
        float wrap=max(0.,(.27+dot(n,sun))/1.27);
        diffuse+=direct*(wrap-daylight)*vec3(.82,.45,.31);
        float rough=.48+pore*.143-.089*bridge-.069*mouth;
        vec3 shine=warm*fill*gloss(n,v,soft,rough)+direct*gloss(n,v,sun,rough);
        vec3 fuzz=vec3(.105,.067,.045)*edge*(.24+.76*max(n.z,0.));
        color=(base*diffuse+shine+fuzz)*occlusion;
    }else if(kind==EYE){
        // The iris lives behind the cornea. Use a convex optical surface
        // for the broad window reflection and a small, moving catchlight.
        vec2 irisUV=(U*4096.-vec2(4.,2788.))/760.;
        vec2 p=irisUV-(L.y>0.?vec2(.295,.704):vec2(.704,.296));
        float radius=length(p);
        vec3 cornea=normalize(mat3(model)*vec3(sqrt(max(.01,1.-dot(p,p)*14.8)),p.x*3.85,-p.y*3.85));
        vec3 reflected=reflect(-v,cornea);
        float lid=1.-.45*(1.-smoothstep(-.08,.021,p.y));
        float iris=1.-smoothstep(.104,.12,radius);
        base=mix(base*vec3(.93,.85,.84),base*vec3(.52,.77,.98),iris);
        base+=iris*vec3(.065,.033,.016)*smoothstep(.044,.075,radius)*(1.-smoothstep(.072,.12,radius));
        float spec=pow(clamp(dot(cornea,normalize(v+soft)),0.,1.),280.);
        float secondary=pow(clamp(dot(cornea,normalize(v+vec3(-.24,-.16,.087))),0.,1.),730.);
        float window=smoothstep(.11,.4,reflected.z)*(1.-smoothstep(.48,.8,reflected.z));
        vec3 lit=base*(.58+.6*irradiance)*lid;
        color=lit+vec3(.079,.088,.105)*window+warm*(.93*spec+.41*secondary);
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
            float band=exp(-19.*pow(abs(nh.z-.18),2.));
            vec3 spec=warm*(.019*lobe+.055*band+.016*pow(key,10.))*luminance;
            vec3 bounce=skyLight+direct*max(0.,dot(nh,sun))+warm*fill*max(0.,dot(nh,soft));
            float silk=pow(1.-clamp(dot(v,nh),0.,1.),3.);
            color=ao*(base*(bounce*.71+.14)+spec*(.38+.62*key)+.041*silk*smoothstep(.015,.16,L.z));
        }else{
            base=kind==LASH?vec3(.055,.031,.025):mix(dye,vec3(.034,.019,.014),.79);
            color=mix(tone*.84,base,sqrt(alpha))*(.28+.75*irradiance)*ambient;
        }
    }else{
        base=kind==TEETH?base*vec3(.93,.81,.70):vec3(.095,.023,.022);
        color=base*(.27+.35*irradiance);
    }
    if((night||sunset)&&kind!=EYE)color+=.32*street(P,n,refl,base,.08);
    frag=vec4(studio==1?pow(max(color,vec3(0.)),vec3(1./2.2)):color,1.);
}
