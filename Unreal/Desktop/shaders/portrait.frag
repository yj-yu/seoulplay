#include "coach_light.glsl"
in vec3 fibre;
in vec3 P,N,L,relative,hairAcross,hairAlong;
in vec2 U,irisRest;
in float ambient,rootDye;
flat in int kind;
uniform float lidRise;
uniform sampler2D atlas,pores,epidermis;
uniform samplerCube environment;
uniform mat4 model;
uniform sampler2DShadow shadow;
uniform vec3 crease,corners;
uniform vec3 tone,dye,detail,action,skinStyle,mark,sourceSkin;
uniform int studio,fringePass,softLocks;
uniform float identity,ageMap;
out vec4 frag;
uniform int optical;
uniform sampler2D opaqueDepth;
uniform vec2 edgeOrigin;
uniform vec3 weatherFilm;
vec3 freshRain(vec2 FilmUV,float FilmSeed,float FilmClock,float FilmGain){
    const bool FilmVertical=true;
#include "droplets.glsl"
}

// The focused crop has no depth attachment. Use the exact opaque
// supersample at the corresponding sensor pixel. Delay the comparison
// until after texture gradients and strand derivatives have been used.
vec4 composite(vec4 sampleColor){
    if(optical==0)return sampleColor;
    ivec2 px=ivec2(gl_FragCoord.xy+edgeOrigin);
    if(gl_FragCoord.z>=texelFetch(opaqueDepth,px,0).x)discard;
    return vec4(sampleColor.rgb*sampleColor.a,sampleColor.a);
}
const int SKIN=0,EYE=1,BROW=2,LASH=3,TEETH=4,MOUTH=5,HAIR=6,NECK=7,TONGUE=8,TEAR=9,BRISTLE=10;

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
    if(kind==11||kind==12){
        float h=max(.47,.51*length(vec2(dFdx(fibre.x),dFdy(fibre.x))));
        float a=max(0.,min(fibre.x+h,fibre.y)-max(fibre.x-h,-fibre.y))/(2.*h);
        a*=smoothstep(.0,.123,U.y)*(1.-smoothstep(.82,1.,U.y));
        if(a<.008)discard;
        vec3 axis=normalize(hairAlong),v=normalize(-relative),normal=normalize(N);
        vec3 atSeat;
        float booth=fittingRoom(relative,atSeat);
        bool interior=studio!=0||booth>.5;
        bool sunset=weather==1&&!interior;
        bool night=weather==3&&!interior;
        vec3 view=normalize(eye-model[3].xyz);
        vec3 side=cross(view,vec3(0.,0.,1.));
        vec3 key=contactCount>0?contactKey:normalize(view*.72+side*(interior?.84:.68)+vec3(0.,0.,.67));
        vec3 back=normalize(-.42*view-side*.73+vec3(0.,0.,.52));
        if(booth>0.){
            key=normalize(mix(key,doorway(atSeat),booth));
            back=normalize(mix(back,haloLight(atSeat),booth));
        }
        vec3 sky=normalize(vec3(0.,0.,1.)+.13*view-.37*side);
        float k=dot(axis,normalize(v+key));
        float r=dot(axis,normalize(v+back));
        float t=dot(axis,normalize(v+sky));
        vec3 fill=sunset?vec3(1.2,.83,.62):night?vec3(.54,.65,.83):vec3(1.,.96,.94);
        vec3 edge=sunset?vec3(1.1,.62,.35):night?vec3(.98,.47,.28):vec3(.59,.73,.91);
        fill=mix(fill,doorColour(),booth);
        edge=mix(edge,vec3(1.2,.92,.6),booth);
        float top=clamp(.43+.57*normal.z,.0,1.);
        float factor=.27+.73*max(.0,dot(key,normal));
        float rim=.13+.87*max(.0,dot(back,normal));
        float bright=fibre.z*(.66+.34*ambient);
        vec3 body=mix(dye,vec3(.018,.015,.014),rootDye)*(.226+bright*.63)*(.46+.46*top+.24*factor);
        vec3 glint=fill*(.006+.141*exp(-105.*k*k))*factor;
        glint+=edge*(.011+.132*exp(-43.*r*r))*rim;
        glint+=vec3(.046,.068,.089)*exp(-46.*t*t)*(.21+.79*top);
        glint+=edge*rim*.021;
        if(kind==12){
            // Melanin darkens the shaft, while the rougher grey strands
            // catch the key. Facial hair is independent of salon dye.
            vec3 tint=mix(vec3(.021,.013,.010),vec3(.34,.318,.29),rootDye);
            float lift=.48+.52*smoothstep(.01,.82,U.y);
            body=tint*(.29+.49*factor+.36*top)*fill*lift*bright;
            glint*=vec3(.43,.39,.36)*(.58+.42*lift);
            a*=.91*(1.-smoothstep(2.6,5.45,length(relative)));
        }
        body*=1.-.23*weatherFilm.x;
        glint*=1.+.36*weatherFilm.x;
        vec3 result=(body+glint*bright*vec3(1.,.936,.825))*ambient*(night?.65:1.);
        result*=mix(vaultLight(streetExposure(P,normal),normal),vec3(1.),.32);
        if(!interior)result+=windowRim(P,normal,v,axis,.93)*bright*ambient;
        frag=composite(vec4(studio==1?pow(result,vec3(1./2.2)):result,clamp(a*.94,0.,1.)));
        return;
    }
    vec4 swatch=texture(atlas,U);
    float coverage=1.;
    if(kind==HAIR){
        // The opaque pass supplies the depth of the clumps. Let the
        // second pass resolve more of the thin, dark hairline as coverage.
        vec2 texel=U*4096.;
        bool fineLock=texel.y>3946.&&texel.x<2065.;
        float threshold=.53+.29*smoothstep(.04,.85,1.-rootDye);
        if(fibre.x>0.){
            float threads=noise(vec2((L.y*sign(L.y)-L.x*.72)*1827.,L.z*44.));
            // Resolve the diagonal temple edge as a continuous taper.
            // A vertical strand mask here leaves a row of disconnected dots.
            float temple=smoothstep(.001,.033,L.z)*smoothstep(.036,.054,L.x);
            float ends=fibre.x*mix(.63+.98*threads,1.18+.156*threads,temple);
            swatch.a*=1.-smoothstep(.18,1.17,ends);
        }
        if(fineLock){
            // Thin the stock at the free end of a lock. Mipmapping a very
            // narrow card otherwise bleeds neighbouring dark texels into it.
            float t=clamp((texel.y-3948.5)/127.,0.,1.);
            float along=fract((texel.x-16.)/128.);
            float edge=min(along,1.-along);
            float profile=smoothstep(.00,.15,edge)*smoothstep(.00,.079,t)
                *(1.-smoothstep(.64,.987,t));
            swatch.a*=profile;
            threshold=texel.x<1040.?.46:.62;
        }
        if(fineLock && softLocks!=0){
            // A partially covered sensor sample must not promote a far
            // wall to the focus distance. Resolve the whole fine card
            // in the transparent pass over the filtered background.
            if(fringePass!=2 || swatch.a<.006)discard;
            coverage=1.-pow(max(1.-swatch.a,0.),1.78);
        }else if(fringePass==2){
            if(swatch.a>=threshold||swatch.a<.016)discard;
            coverage=smoothstep(.0,threshold+.2,swatch.a)*.96;
        }else if(swatch.a<threshold)discard;
    }else if(kind==BROW||kind==LASH){
        // The low contrast hair beneath the guard hairs should not vanish
        // as soon as the camera loses the individual tips.
        if(kind==BROW)swatch.a=1.-pow(max(0.,1.-swatch.a),1.40);
        if(swatch.a<(fringePass!=0?.018:.23))discard;
    }
    vec3 v=normalize(-relative);
    vec3 n=normalize(N);
    if(dot(n,v)<0.)n=-n;
    float fine=1.-smoothstep(.0011,.0035,length(fwidth(L)));
    float coach=headliner(relative);
    vec3 atSeat;
    float booth=fittingRoom(relative,atSeat);
    bool indoor=studio!=0 || coach>.8;
    bool sunset=weather==1&&!indoor, night=weather==3&&!indoor;
    bool rain=weather==2&&!indoor&&booth<.5;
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
    if(!indoor)visibility=closeSun(visibility,relative,n)*skylightAt(eye+relative);
    float shadowKey=castVisibility(0,relative,n);
    float shadowSun=castVisibility(1,relative,n);
    vec3 direct=visibility*lightColor*shadowSun;
    if(contactCount>0)soft=contactKey;
    if (indoor){
        ambientSky=vec3(.215,.26,.33);
        warm=studio==2?vec3(1.14,.78,.54):vec3(1.05,.89,.76);
    }
    vec3 field=streetExposure(P,n);
    vec3 siteLight=vaultLight(field,n);
    ambientSky*=siteLight;
    warm*=mix(siteLight,vec3(1.),rain?.66:.49);
    back*=mix(vaultLight(field,kicker),vec3(1.),.25);
    if(weather>=2)direct*=siteLight;
    if(contactCount==0)soft=normalize(soft+vec3(1.17*field.yz,0.));
    // Eye-level bounce from the light pavement. Diffuse skin wraps around
    // the terminator, while the oily layer has its own, narrower highlight.
    // A cool, broad key from the shop opening and two warm pendants.
    // Keep the window fixed in world space across the dialogue cuts.
    bool diner=studio==4;
    if(diner){
        warm=vec3(.81,.923,1.035)*vec3(weather==3?.77:.95);
        ambientSky*=.62;
        kicker=normalize(vec3(1.15,-.16,.96));
        back=vec3(.93,.52,.24);
    }
    float fill=night?.55:sunset?.78:indoor?.92:rain?.82:.754;
    fill*=mix(rain?.447:.335,1.,shadowKey);
    vec3 skyLight=ambientSky*(.71+.41*n.z)+vec3(.048,.028,.017)*max(0.,-n.z);
    skyLight*=.916+.084*shadowKey;
    skyLight+=pavementLight(field,n,view,1.-shadowKey);
    if(hasBounce!=0){
        // The skyline field still controls distant figures. On the near
        // side of the street use the colour of the actual open sky and
        // facing walls. Keep sunset off the blue skylight in the shade.
        vec4 reflected=streetIrradiance(n);
        float near=1.-smoothstep(3.,15.,length(relative));
        float local=near*(night?.44:.71);
        float openness=clamp(reflected.a,0.,1.);
        vec3 walls=mix(reflected.rgb*(.60+.32*shadowKey),ambientSky,.16+.095*(1.-openness));
        skyLight=mix(skyLight,walls,local);
        if(sunset){
            float sunlit=max(.0,dot(n,sun))*visibility*shadowSun;
            direct*=mix(vec3(1.),vec3(.722,.94,1.21),near);
            vec3 cool=mix(vec3(.845,.851,.923),vec3(.66,.756,.91),openness);
            warm=mix(warm,cool*mix(siteLight,vec3(1.),.72),near);
            fill*=1.-near*(.022+.43*sunlit);
        }
    }
    if(coach>0.){
        warm=mix(warm,vec3(1.18,.99,.805),coach);
        direct*=1.-.94*coach;
        back=mix(back,vec3(.448,.582,.85),coach);
        ambientSky=mix(ambientSky,vec3(.245,.294,.398),coach);
        skyLight=mix(skyLight,ambientSky*(.81+.55*n.z)+vec3(.071,.044,.032),coach);
        fill=mix(fill,1.16*(.31+.69*shadowKey),coach);
    }
    if(booth>0.){
        // The street key can only enter through the low front portal.
        // The static volume already contains light reflected from the walls.
        direct*=1.-booth;
        ambientSky=mix(ambientSky,vec3(.104,.136,.154),booth);
        vec3 high=ambientSky*(.557+.317*n.z)+vec3(.035,.022,.016)*max(.0,-n.z);
        skyLight=mix(skyLight,high*(.84+.16*shadowKey),booth);
        warm=mix(warm,doorColour(),booth);
        fill=mix(fill,(night?.872:1.053)*(.139+.861*shadowKey),booth);
        soft=normalize(mix(soft,doorway(atSeat),booth));
        kicker=normalize(mix(kicker,haloLight(atSeat),booth));
        back=mix(back,vec3(1.183,.881,.517),booth);
    }
    float key=max(0.,dot(n,soft)), daylight=max(0.,dot(n,sun));
    float contour=max(0.,dot(n,kicker));
    vec3 irradiance=skyLight+direct*daylight+warm*fill*key+.46*back*contour;
    vec3 refl=reflect(-v,n);
    float edge=pow(1.-min(1.,abs(dot(n,v))),3.);
    vec3 base=pow(swatch.rgb,vec3(2.2));
    vec3 color;
    float tissue=0.;
    vec3 relief=texture(pores,U).rgb*2.-1.;
    if(kind==SKIN||kind==NECK){
        vec2 face=vec2(abs(L.y),L.z);
        float front=smoothstep(.034,.084,L.x);
        float cheek=patch2(face-vec2(.043,.007),vec2(.023,.019))*front;
        float socket=patch2(face-vec2(.032,.039),vec2(.022,.011))*front;
        // Stable atlas coordinates (vertical, horizontal). Evaluate the
        // folds on the animated lip margin rather than a sphere in space.
        vec2 st=U*4096.-vec2(736.*ageMap,1392.*detail.z+696.5);
        float pixel=length(fwidth(st));
        float lipX=st.y/42.;
        float arch=lipX*lipX;
        float upper=530.+23.*arch-5.*exp(-pow(abs(abs(lipX)*4.-1.),2.));
        float lower=586.-26.*arch;
        float mouth=smoothstep(upper-4.,upper+3.,st.x)*(1.-smoothstep(lower-3.,lower+4.,st.x))*front;
        float wet=smoothstep(562.,571.,st.x)*(1.-smoothstep(576.,588.,st.x))*mouth;
        float unit=abs(st.y);
        float pole=clamp((unit-70.)/16.,-1.6,1.6);
        float lidTop=404.4-1.51*pole+5.46*pole*pole;
        float lidRim=418.0-.4*pole-1.54*pole*pole;
        float widthMask=(1.-smoothstep(12.,18.,abs(unit-70.)))*front;
        float margin=exp(-pow(abs(st.x-lidRim)*.69,2.))*widthMask;
        float liner=exp(-pow(abs(st.x-lidTop)*.36,2.))*widthMask;
        float fold=exp(-pow(abs(st.x-lidTop+9.-2.6*pole)*.47,2.))*widthMask;
        float corner=patch2(vec2(unit-53.5,st.x-413.),vec2(3.,4.))*front;
        float bridge=patch2(face-vec2(.002,.026),vec2(.012,.028))*front;
        float under=smoothstep(.015,.08,-L.z)*(1.-smoothstep(-.03,.07,L.x));
        float fringe=smoothstep(.062,.117,L.z);
        // About 90 mm per repeat on a cheek. The atlas follows all facial
        // motion. Ordinary trilinear mip filtering averages the signed
        // slopes to zero before they get smaller than a screen pixel.
        vec2 sampleAt=st*(6./1024.)+identity*vec2(.43438,.71932);
        vec4 micro=texture(epidermis,sampleAt)-.5;
        float poresVisible=(1.-.83*mouth)*(1.-.68*socket);
        float grain=poresVisible*mix(.66,1.,max(cheek,bridge))*(1.+.115*ageMap);
        float pore=micro.b*grain;
        float capillary=micro.a*(.38+.48*cheek+.33*bridge+.18*socket);
        float speckle=noise(st*.218+vec2(identity,-identity))-.5;
        float pigment=(speckle-.23*micro.a)*(.135+.083*ageMap)*fine;
        // At a lip the furrows run across the vermilion. Bend their axes
        // as they approach the corners. Fade before the striae alias.
        float archPhase=st.y*2.44+.72*sin(st.x*.44)+.029*st.y*(st.x-555.);
        float striae=mouth*(1.-smoothstep(.61,1.51,pixel));
        float filmLine=sin(archPhase+1.49*micro.a)*striae;
        float lipEdge=exp(-.27*abs(st.x-upper+1.))*(1.-smoothstep(.68,.99,abs(lipX)))*front;
        float noseWing=patch2(vec2(st.x-487.,unit-28.),vec2(13.,10.))*front;
        float lipCorner=patch2(vec2(st.x-554.,unit-41.),vec2(8.,5.))*front;
        // Dynamic folds. The baked mask encodes narrow creases only.
        // The forehead, lip and eye areas respond to different channels.
        float side=smoothstep(-.021,.021,L.y);
        float pull=corners.z*(side*2.-1.);
        float inner=patch2(vec2(unit-10.,st.x-369.),vec2(17.,24.));
        float knit=crease.x*(1.+.38*pull);
        float lowerEye=crease.z*(1.-action.x)*(1.+.23*pull);
        float smileLine=corners.y*(1.+.8*pull)+.32*corners.x*(1.-.22*pull);
        float forehead=detail.y+crease.y*(.41-.21*pull);
        float nearLip=smoothstep(500.,528.,st.x)*(1.-smoothstep(35.,54.,unit));
        float squint=action.x*.42+action.z*.97+lowerEye*.84;
        float muscle=mix(squint,forehead,1.-smoothstep(352.,388.,st.x));
        muscle=mix(muscle,knit+.39*crease.y,inner);
        muscle=mix(muscle,.58*action.z+.24*action.y+smileLine,smoothstep(452.,497.,st.x));
        muscle=mix(muscle,detail.x+.37*action.y+.51*corners.x,nearLip);
        float foldWeight=(1.-swatch.a)*2.318*min(1.2,muscle)*front;
        float contraction=foldWeight*(.095+.052*ageMap);
        float old=step(1.5,ageMap);
        vec3 albedo=base/sourceSkin;
        // Preserve small scale contrast in pale skin without blowing out
        // the forehead when sunlight and the open sky hit the same plane.
        albedo=mix(albedo,min(albedo,vec3(1.24)),.58);
        base=albedo*tone*vec3(.579,.643,.734);
        base*=1.+vec3(.031,-.109,-.084)*capillary+vec3(.18,.234,.27)*pigment;
        base*=1.-.124*smoothstep(.25,.58,tone.g)*(.41+.59*visibility);
        base*=mix(vec3(1.),vec3(.93,.817,.788),noseWing);
        base*=1.-.31*lipCorner+.047*lipEdge-.034*filmLine;
        base*=mix(vec3(1.),vec3(1.039,.836,.864),cheek*(.54+.25*skinStyle.z));
        float lipFibre=noise(vec2(st.x*.174,st.y*.78+.51*sin(st.x*.28)+.043*lipX*st.x));
        float seam=exp(-pow(abs(st.x-555.)*.088,2.));
        vec3 lipColor=mix(vec3(.989,.905,.887),vec3(1.027,.552,.658),skinStyle.z);
        // Transparent tint on the inner lip thins toward its outer contour.
        float stain=smoothstep(.0,.89,1.-abs(lipX))*(.08+.72*skinStyle.z)*(.52+.48*hash(vec2(identity,47.)));
        lipColor*=mix(vec3(1.),vec3(1.075,.81,.865),stain);
        lipColor*=.956+.099*(lipFibre-.5)*fine-.22*seam+.094*wet;
        base*=mix(vec3(1.),lipColor,mouth);
        base*=mix(vec3(1.),vec3(.77,.43,.42),corner*.62+.41*margin);
        // The swept lash line thins at the tear duct. A narrow trough
        // below the lower rim catches a softer reflected highlight.
        float outside=smoothstep(55.,86.,unit);
        float tail=(1.-smoothstep(85.,92.,unit))*smoothstep(76.,83.,unit);
        float wing=exp(-.186*pow(abs(st.x-lidTop+18.*tail*outside),2.))*tail*front;
        base*=1.-(.24+.246*skinStyle.z)*max(liner*(.74+.51*outside),wing)
                  -(.082+.026*ageMap)*fold;
        // Scattered macules are locked to each person's cheek and nose.
        // Frequency rolloff prevents distant marks turning to moving grit.
        vec2 seed=vec2(identity*11.7,identity*7.43);
        vec2 patches=st*mat2(.38,.212,-.21,.384)+seed;
        float freckles=noise(patches+.32*noise(st.yx*.66+seed));
        float cloud=noise(st*.066-seed);
        float dots=smoothstep(.75,.985,freckles)*(.22+.91*cloud)*max(cheek,.78*bridge)*skinStyle.x;
        float distanceToMark=length(st-mark.xy);
        float edgeSize=max(.47,pixel*.41);
        float mole=(1.-smoothstep(mark.z*.32,mark.z+edgeSize,distanceToMark))*step(.2,mark.z);
        mole*=1.-smoothstep(1.3,6.5,pixel);
        float softness=.43+.57*fine;
        base*=mix(vec3(1.),vec3(.16,.082,.049),clamp(.78*mole+.76*softness*dots,0.,.95));
        float chin=patch2(vec2(st.x-611.,st.y),vec2(33.,69.));
        float jawline=patch2(vec2(st.x-551.,unit-105.),vec2(54.,56.));
        float moustache=patch2(vec2(st.x-518.,st.y),vec2(9.,38.));
        float growth=max(chin,max(jawline,moustache))*(1.-mouth)*skinStyle.y*front;
        float whisker=noise(vec2(st.x*.77,st.y*1.45+st.x*.17*sign(st.y))+seed);
        float root=smoothstep(.57,.96,whisker)*fine;
        base*=mix(vec3(1.),vec3(.67,.76,.82),growth*(.70+.34*cloud));
        base*=1.-pore*.122-.52*growth*root-contraction;
        // The thinnest skin is below the lid and over the temples. Small
        // variations here matter at conversational distances.
        float tear=patch2(face-vec2(.031,.027),vec2(.018,.0042))*front;
        float temple=patch2(face-vec2(.06,.039),vec2(.009,.023))*front;
        float hollow=patch2(face-vec2(.036,.020),vec2(.023,.008))*front;
        float fleck=smoothstep(.63,.947,noise(L.yz*1156.+identity+L.x*413.));
        base*=mix(vec3(1.),vec3(.88,.847,.86),hollow*(.42+.104*ageMap));
        base*=mix(vec3(1.),vec3(1.105,1.105,1.122),tear*.87);
        base*=mix(vec3(1.),vec3(.82,.95,1.),temple*.36);
        base*=mix(vec3(1.),vec3(.72,.57,.49),fleck*fine*(.18*cheek+.068*front));
        // Medium scale pigmentation survives the normal map mip filter.
        float bloom=noise(st*.18+identity*.19)-.5;
        float mottled=(.78*bloom+.22*speckle)*fine*(.052+.032*cheek+.017*ageMap);
        base*=1.+vec3(.69,1.13,1.18)*mottled*(1.-.75*mouth);
        float occlusion=ambient*(1.-.159*socket)*(1.-.29*under)*(1.-.18*fringe);
        float creaseAla=patch2(vec2(st.x-486.,unit-32.+.017*(st.x-484.)*(st.x-484.)),vec2(10.8,3.75))*front;
        float notch=patch2(vec2(st.x-493.5-.125*(unit-16.),unit-16.),vec2(6.13,7.45))*front;
        occlusion*=1.-.18*creaseAla-.37*notch;
        float ear=smoothstep(.058,.075,face.x)*(1.-smoothstep(.043,.078,abs(L.x)));
        float knuckle=patch2(face-vec2(.018,.055),vec2(.027,.008))*front;
        // Distinct oil film on the T-zone, cheekbones and lower eyelid.
        // Evaluate the broad lobe on filtered normals. The narrow lobe
        // follows the pores while the projected area is large enough.
        float ridge=patch2(vec2(st.x-465.,unit-6.),vec2(29.,11.))*front;
        float highCheek=patch2(face-vec2(.044,.016),vec2(.021,.011))*front;
        float templeOil=patch2(vec2(st.x-340.,unit-13.),vec2(31.,62.))*front;
        float oil=.51*bridge+.43*knuckle+.44*mouth+.59*wet+.48*tear+.51*margin;
        oil+=.285*ridge+.565*highCheek+.365*templeOil;
        oil-=.41*growth;
        oil+=.18*lipEdge+.097*filmLine-.23*noseWing;
        // Fine relief changes specular lobes more strongly than the
        // dermal bounce. Retain a soft sheen along the skin underneath.
        vec2 slope=relief.xy*(1.23+.06*old+.83*foldWeight)+micro.rg*(.945*grain);
        slope.y+=.081*filmLine-.045*lipX*lipEdge;
        slope.x+=.069*lipEdge;
        // The head atlas has its vertical axis along +U, down the face.
        // Use its neutral chart to keep the drops under the moving brow.
        vec2 rainChart=vec2(st.y,-st.x)*vec2(.000698,.000508);
        float spray=weatherFilm.x*(.43+.57*smoothstep(-.29,.53,n.z))*float(rain);
        vec3 bead=freshRain(rainChart,weatherFilm.y,weatherFilm.z,spray);
        bead*=1.-.75*mouth-.53*socket;
        float coat=clamp(.67*bead.z+.78*length(bead.xy),0.,1.);
        slope-=bead.yx*1.38;
        vec3 bump=microNormal(n,vec3(slope,relief.z));
        vec3 nd=normalize(mix(n,bump,.38));
        vec3 nn=normalize(mix(n,bump,.93));
        vec3 diffuse=skyLight+warm*fill*skinWrap(dot(nd,soft))+direct*skinWrap(dot(nd,sun));
        // Reflected sky across the forehead and upper cheek falls off
        // towards the chin. Preserve the direction of the bounce when
        // the subject turns away from the opening.
        float lift=hasBounce!=0?1.-smoothstep(3.,15.,length(relative)):0.;
        diffuse+=back*(.50-.18*lift)*skinWrap(dot(nd,kicker));
        float downward=1.-smoothstep(-.43,.35,nd.z);
        float occlusionByGlass;
        diffuse*=1.-downward*lift*.151;
        diffuse+=screenBounce(relative,nd,occlusionByGlass);
        diffuse+=vec3(.16,.043,.012)*ear*(.6+.4*max(.0,-dot(nd,sun)));
        float oilLayer=clamp(oil+.09*capillary-.16*pore,0.,1.);
        float rough=clamp(.46+.371*pore-.135*oilLayer+.041*(1.-fine)-.06*spray-.128*coat,.234,.64);
        vec3 shine=warm*fill*gloss(nn,v,soft,rough)+direct*gloss(nn,v,sun,rough);
        shine+=back*gloss(nn,v,kicker,rough+.055);
        vec3 broad=warm*fill*gloss(nd,v,soft,.643)+direct*gloss(nd,v,sun,.657);
        vec3 fuzz=back*pow(edge,1.3)*(.061+.054*contour)*(.33+.67*max(n.z,0.));
        vec3 lipid=shine*(.48+.62*oilLayer+.32*spray+.155*lift)+(.485+.167*lift)*broad;
        // The open sky is an area light. Model the bright upper edge of
        // the street as one wide reflection, fixed in the subject frame.
        vec3 skyWindow=normalize(soft+vec3(0.,0.,.27));
        vec3 pane=reflect(-v,nn);
        vec3 along=normalize(vec3(skyWindow.y+.0001,-skyWindow.x,0.));
        vec3 top=cross(along,skyWindow);
        vec2 d=vec2(dot(pane,along),dot(pane,top));
        float breadth=1.+rough*1.88;
        float reflection=patch2(d,vec2(.43,.15)*breadth)*max(.0,dot(pane,skyWindow));
        float specMask=clamp((.13+.87*oilLayer)*(.74+.5*grain)-1.39*pore,.0,1.5);
        float loose=pow(max(.0,dot(pane,normalize(view+vec3(0.,0.,.325)))),5.);
        float streak=reflection*(.018+.06*shadowKey)*(.65+.79*spray) +
                     loose*(.028+.029*shadowKey)*(.42+.65*highCheek);
        float finish=.75+.42*hash(vec2(identity,5.149));
        lipid+=warm*streak*specMask*(.46+.54*fine)*finish*(1.+.53*lift);
        float line=dot(pane,normalize(view+vec3(0.,0.,1.28)));
        float vault=pow(max(0.,line),7.)*(.82+.18*smoothstep(.03,.51,pane.z));
        float schlick=.022+.109*edge;
        lipid+=ambientSky*(.32+vault)*schlick*(1.+.49*oil-.82*pore);
        // Thin moisture picks up the long open-sky reflection. Break the
        // line near creases and fade it when the upper lid closes.
        float water=(margin+.46*corner)*(1.-action.x)*(.18+.82*widthMask);
        water*=.25+.75*pow(clamp(dot(v,nd),.0,1.),2.);
        float gleam=.018+.17*pow(max(.0,dot(nn,normalize(v+soft))),25.);
        float sheen=(.061+.046*skinStyle.z)*wet*pow(max(.0,dot(nd,normalize(v+soft))),8.);
        sheen*=.44+.93*lipFibre*lipFibre+.158*filmLine;
        vec3 ripple=vec3(.11,.17,.23)*(.35+.65*smoothstep(-.08,.61,pane.z));
        ripple+=warm*reflection*.76;
        lipid+=ripple*coat*(.37+.63*shadowKey);
        base*=1.-.064*spray-.071*coat;
        color=base*diffuse*occlusion+(lipid+fuzz)*(occlusion*occlusion);
        color+=warm*(gleam*water+sheen)*(.46+.54*shadowKey);
        // Values above one in the HDR material channel are reserved for
        // diffusion. Suppress the kernel on wet highlights and lip folds.
        float dielectric=max(lipid.r,max(lipid.g,lipid.b))+.06*creaseAla+.09*notch;
        tissue=(1.-.92*coat)*(1.-.59*mouth)*(1.-smoothstep(.019,.104,dielectric))*(1.-.64*margin);
    }else if(kind==EYE){
        // A 12 mm globe under a tighter corneal cap. The original UVs
        // stay attached to the lids, the other pair follows the gaze.
        float s=L.y>0.?1.:-1.;
        vec2 center=s>0.?vec2(.295,.704):vec2(.704,.296);
        vec2 rest=(irisRest*4096.-vec2(4.,2788.))/760.-center;
        vec2 shift=(U-irisRest)*(4096./760.);
        mat2 orient=mat2(1.,-.13*s,-.13*s,-1.);
        vec2 position=orient*(rest+shift)*vec2(1.,.914);
        vec2 axis=-orient*shift*5.0;
        float r=length(position);
        float aa=min(.041,.36*length(fwidth(position)));
        vec2 bend=position*mix(7.15,5.05,smoothstep(.044,.193,r))+axis;
        // Ease the cap into the sphere outside the limbus.
        vec3 lens=vec3(sqrt(max(.066,1.-dot(bend,bend))),bend);
        vec3 cornea=normalize(mat3(model)*lens);
        vec3 reflected=reflect(-v,cornea);
        vec3 localEye=normalize(v*mat3(model));
        // Apparent displacement through the fluid in front of the iris.
        // Keep the pupil behind the same convex interface in both eyes.
        vec2 p=position-.019*(localEye.yz-axis)*(1.-smoothstep(.019,.18,r));
        float radius=length(p);
        float hue=hash(vec2(identity,6.94));
        float irisSize=.100+.0055*hash(vec2(identity,18.));
        float iris=1.-smoothstep(irisSize-.004-aa,irisSize+.004+aa,radius);
        float pupilSize=(night?.059:rain?.052:sunset?.048:indoor?.045:.039)+.004*(hue-.5);
        float pupil=1.-smoothstep(pupilSize-.003-aa,pupilSize+.003+aa,radius);
        float ring=(1.-pupil)*(1.-smoothstep(irisSize-.022-aa,irisSize-.005+aa,radius));
        float irisWidth=clamp((radius-pupilSize)/max(.01,irisSize-pupilSize),0.,1.);
        vec2 azimuth=p/max(radius,.00005);
        float spokes=noise(azimuth*22.+irisWidth*2.26+identity);
        float fineRay=noise(azimuth*81.+irisWidth*3.+identity*.76);
        float detailFade=1.-smoothstep(.003,.013,aa);
        float fibre=.535+.94*spokes+detailFade*(.71*fineRay-.392);
        float collarette=1.-smoothstep(.04,.21,abs(irisWidth-.34+.22*spokes));
        vec3 umber=mix(vec3(.032,.014,.008),vec3(.088,.037,.019),hue);
        float caustic=smoothstep(-.025,.065,-p.y-.31*p.x);
        vec3 pigment=base*vec3(.23,.26,.31);
        pigment+=umber*(fibre+.27*collarette+.64*caustic)*ring;
        pigment+=vec3(.012,.006,.004)*(1.-ring);
        pigment=mix(pigment,vec3(.0019,.00125,.0014),pupil);
        // The sclera is shaded under the upper lid. Its colour returns
        // gradually where the iris has rotated away from the socket.
        float corner=smoothstep(.1,.224,abs(rest.x-.13*s*rest.y));
        float vessel=noise(rest*vec2(32.,81.)+identity);
        float vein=1.-smoothstep(.006,.074,abs(vessel-.51));
        vec3 sclera=mix(vec3(.426,.393,.364),base*vec3(.853,.831,.842),.315);
        sclera*=vec3(.95,.97,1.)*(.36+.64*ambient);
        sclera*=mix(vec3(.977,.97,.978),vec3(.254,.139,.134),corner*(.93+.20*vein*detailFade));
        float limbus=smoothstep(irisSize-.003-aa,irisSize+.006+aa,radius)*
            (1.-smoothstep(irisSize+.007,irisSize+.034+aa,radius));
        sclera*=1.-vec3(.32,.26,.218)*limbus;
        // A soft upper-lid shadow follows the socket, independent of iris rotation.
        float socketY=rest.y+.13*s*rest.x-.12*abs(rest.x);
        float upper=.155+.845*smoothstep(-.068,.039,socketY-.054*action.x+.142*lidRise);
        float lower=1.-.27*smoothstep(.038,.125,rest.y+.09*s*rest.x);
        float nasal=smoothstep(.129,.205,-s*(rest.x-.13*s*rest.y));
        sclera*=mix(vec3(1.),vec3(.78,.518,.502),nasal);
        float lid=upper*lower*(1.-.62*smoothstep(.19,.9,action.x));
        vec3 lit=mix(sclera,pigment,iris)*(.587+.609*irradiance)*lid;
        // Sample the same street that reflects in glass and wet asphalt.
        vec4 streetImage=indoor?vec4(0.):textureLod(environment,reflected,1.06);
        vec3 window=mix(vec3(.067,.042,.025),ambientSky*1.11,smoothstep(-.28,.57,reflected.z));
        vec3 film=clamp(window*(1.-streetImage.a)+streetImage.rgb,0.,1.65);
        float fresnel=.021+.42*pow(1.-clamp(dot(cornea,v),.0,1.),4.);
        float filmMask=(1.-smoothstep(.18,.26,r))*(1.-action.x);
        float skyRef=smoothstep(-.05,.53,reflected.z);
        float visibilityFilm=.53+.47*smoothstep(-.088,.006,rest.y);
        if(diner)film+=concourseLight(P,cornea,reflected,vec3(0.),1.16,0.)*lid;
        if(booth>0.){
            film=mix(film,vec3(.033,.074,.068)+vec3(.156,.13,.095)*skyRef,booth);
            lit*=1.-.174*booth;
        }
        if(!indoor){
            film+=shopFill(P,cornea,reflected,vec3(0.),1.32,.016)*lid;
            film+=concourseLight(P,cornea,reflected,vec3(0.),.94,0.)*lid;
        }
        color=lit+film*filmMask*(fresnel+.038*skyRef)*visibilityFilm;
        // Broaden an unresolved reflection and preserve its energy. A
        // secondary pinpoint sits on the shaded side of the wet cornea.
        vec3 east=normalize(side+vec3(.0001,0.,0.));
        vec3 high=cross(east,view);
        vec3 windowDir=normalize(view+.265*east+.302*high);
        windowDir=normalize(mix(windowDir,soft,.75*booth));
        vec3 difference=cornea-normalize(v+windowDir);
        vec2 frame=vec2(dot(difference,east),dot(difference,high));
        float pixel=min(.25,aa*5.72);
        vec2 delta=vec2(.062,.048);
        vec2 size=sqrt(delta*delta+pixel*pixel);
        float pin=patch2(frame,size)*delta.x*delta.y/(size.x*size.y);
        vec2 edge2=abs(frame+vec2(.028,-.043));
        float pane=1.-smoothstep(.061-pixel,.12+pixel,max(edge2.x*.76,edge2.y));
        pane*=.37+.63*skyRef;
        pane*=.29+.71*smoothstep(.013,.031+pixel,abs(frame.x+.066));
        vec3 other=cornea-normalize(v+view-.59*east+.11*high);
        float spread2=.00093+pixel*pixel;
        float second=exp(-dot(other,other)/spread2)*(.00093/spread2);
        float opening=smoothstep(-.1,-.052,rest.y+.142*lidRise)*(1.-.84*corner);
        vec3 reflectedLight=warm*(.76+.24*shadowKey)*(2.21*pin+.125*pane)+vec3(.47,.631,.768)*second;
        color+=filmMask*opening*reflectedLight;
    }else if(kind==TEAR){
        // A convex meniscus follows the actual rim as the eye closes.
        float t=clamp((U.x*4096.-2100.)/64.,0.,1.);
        float inner=1.-smoothstep(0.,.34,t);
        vec3 moist=mix(vec3(.40,.17,.127),vec3(.532,.181,.175),inner);
        float a=1.-smoothstep(.54,.99,action.x);
        float streak=pow(max(0.,dot(n,normalize(soft+v))),26.);
        float curl=pow(1.-abs(dot(v,n)),2.);
        float roll=.45+.55*smoothstep(.05,.32,t)*(1.-smoothstep(.68,.94,t));
        base=mix(moist*.69,tone*.56,.47);
        vec3 scatter=warm*(.13+.12*shadowKey)+ambientSky*.63;
        color=base*(scatter+.24*irradiance)*(.84+.16*a);
        float pin=patch2(vec2(t-.69-.018*sin(L.y*314.),0.),vec2(.032,1.));
        color+=a*roll*((.088+.09*curl)*ambientSky+warm*(.16*streak+.21*pin+.048)*shadowKey);
        if(U.y*4096.<3000.){
            float h=clamp((4096.*U.y-2968.)/28.16,0.,1.);
            float pocket=smoothstep(.01,.49,t)*(1.-smoothstep(.61,1.,t));
            float seam=1.-smoothstep(.03,.13,abs(t+.14*(h-.5)-.63));
            float ridge=1.-smoothstep(.02,.15,abs(t+.19*(h-.5)-.815));
            vec3 mucosa=mix(vec3(.335,.119,.102),tone*vec3(1.,.57,.64),.27);
            mucosa+=ridge*vec3(.051,.048,.041);
            float fold=(.62+.24*pocket-.137*seam)*(.63+.37*sin(h*3.14159));
            color=mucosa*(.36*ambientSky+.53*irradiance+.18*warm)*fold;
            float bead=pow(max(.0,dot(n,normalize(soft+v))),44.);
            color+=a*(.192*bead*warm+.036*ambientSky)*(.47+.53*shadowKey);
        }
    }else if(kind==BRISTLE||(kind==LASH&&U.x>.5)){
        float tip=clamp((U.x*4096.-2100.)/64.,0.,1.);
        float lightness=smoothstep(.01,.9,tip);
        float down=step(3000.,U.y*4096.);
        float spread=mix(.0,.22,down);
        // Integrate a subpixel strand across the actual pixel footprint
        // instead of sampling a single dark point along its centreline.
        float axis=(U.y*4096.-2968.-down*64.)/22.;
        float girth=.235+.135*fract(rootDye*13.93);
        float radius=(kind==BRISTLE?girth: .386-.102*down)*(1.-.83*pow(tip,1.38));
        float dx=clamp(.52*fwidth(axis),.22,2.4);
        coverage=clamp((min(axis+dx,radius)-max(axis-dx,-radius))/(2.*dx),0.,1.);
        coverage*=1.-smoothstep(.64,1.,abs(axis))*.69;
        if(kind==BRISTLE){
            // Distinct dark and depigmented strands catch a broad sky glint.
            // Salon tint has only a small influence on the natural brow.
            float ash=clamp((dye.g-.055)*3.25,0.,1.);
            float silver=ageMap>1.5?.075+.31*ash:ash*(.015+.04*ageMap);
            float lightHair=1.-step(silver,rootDye);
            base=(.081*dye+vec3(.024,.014,.009))*(.62+.98*rootDye);
            base=mix(base,vec3(.308,.276,.235)*(.67+.35*rootDye),lightHair);
            base+=tone*(.031*tip);
            float glint=pow(max(.0,dot(n,normalize(v+soft))),9.);
            vec3 sheen=(.012+.026*lightHair)*glint*warm*shadowKey;
            color=(base*(.29+.71*irradiance)+sheen)*(.74+.26*lightness);
        }else{
            base=vec3(.017,.010,.009)+.053*detail.z;
            base=mix(base,tone*.7,spread+(.077+.058*down)*lightness);
            color=base*(.41+.59*irradiance)*(.77+.23*lightness);
        }
    }else if(kind==HAIR||kind==BROW||kind==LASH){
        float ao=ambient*(.6+.4*smoothstep(-.089,.14,L.z));
        float luminance=swatch.r;
        float alpha=swatch.a;
        if(kind==HAIR){
            vec2 texel=U*4096.;
            bool root=texel.x>2220.&&texel.y>940.&&texel.y<1026.;
            bool lock=U.y>.963&&U.x<.52;
            // Resolve an unoriented strand axis in UV space. The fitted
            // cards are already aligned with V. The broad sheets carry
            // the smoothed double-angle field in the spare GB channels.
            vec2 field=(lock||root)?vec2(1.,0.):(swatch.gb*2.-1.);
            float coherence=min(1.,length(field));
            float angle=.5*atan(field.y,field.x+.0001);
            vec2 across=vec2(cos(angle),sin(angle));
            vec3 flow=hairAlong*across.x-hairAcross*across.y;
            vec3 tangent=flow*inversesqrt(max(dot(flow,flow),1.e-20));
            // Below the ears the curtain hangs down the back. Its
            // outward direction stays lateral past the base of the skull.
            vec3 scalp=normalize(mat3(model)*vec3((L.x+.006)*.94,L.y*1.13,max(-.045,(L.z-.036)*.78)));
            vec3 macro=normalize(mix(n,scalp,.62));
            vec3 nh=normalize(macro*max(.48,relief.z)+hairAcross*relief.x-hairAlong*relief.y);
            // Use the measured contrast across a bundle rather than painting a bright
            // strip along the entire head. Mip levels blend to mean fibre response.
            vec2 footprint=fwidth(texel);
            float resolve=1.-smoothstep(2.,7.,length(footprint));
            vec2 stepUV=across*(2.1/4096.);
            float around=.5*(texture(atlas,U-stepUV).r+texture(atlas,U+stepUV).r);
            float ridge=resolve*(smoothstep(-.19,.19,luminance-around)-.5);
            float grain=noise(vec2(dot(L,vec3(117.,1367.,179.)),L.z*97.));
            vec3 pigment=mix(dye,vec3(.018,.015,.014),fibre.y);
            float silver=smoothstep(.105,.35,pigment.r);
            float bright=mix(luminance,smoothstep(.22,.91,luminance),.42*silver);
            // Light loses saturation between fibres. Leave the salon tint in the
            // thinner, well-lit lengths instead of tinting every shaded recess.
            float luma=dot(pigment,vec3(.2126,.7152,.0722));
            float thin=smoothstep(.36,.98,bright);
            vec3 dusk=luma*vec3(1.036,.988,.959);
            pigment=mix(dusk,pigment,.41+.52*thin+.07*silver);
            float depth=mix(.135+1.69*bright*bright,.138+2.29*bright*bright,silver);
            float undercoat=mix(.53,1.,smoothstep(.44,.97,ambient));
            base=pigment*depth*undercoat*(1.+fine*.23*(grain-.5)+.34*ridge);
            vec3 bounce=skyLight+direct*max(0.,dot(nh,sun))+warm*fill*max(0.,dot(nh,soft));
            // Spherical lobes are too uniform for a field of cylinders.
            // Vary the azimuth across the curved cards. Spread the two
            // longitudinal reflections as the pixel footprint grows.
            float silk=pow(1.-clamp(dot(v,nh),0.,1.),3.);
            vec3 keyHalf=normalize(v+soft);
            float split=dot(tangent,keyHalf);
            float offset=.119+dot(nh,keyHalf)*.034;
            float filament=(noise(vec2(U.x*4273.,U.y*77.))-.5)*min(fine,resolve);
            float striation=filament*.63+ridge*.82;
            float width=1.+.57*(1.-fine)+.54*(1.-coherence)-.36*ridge;
            // Water groups neighbouring fibres. The secondary reflection travels
            // through a strand and takes a muted tint from the shaft.
            float saturation=weatherFilm.x*smoothstep(-.029,.086,L.z);
            float lockBand=noise(U*vec2(760.,363.)+weatherFilm.y*.236);
            width*=1.-.31*saturation;
            float tilt=.092*(lockBand-.5)+.073*striation;
            float curve=split+tilt+.051*saturation*(lockBand-.5);
            float primary=exp(-86.*curve*curve/width);
            float secondary=exp(-63.*pow(abs(abs(curve)-offset),2.)/width);
            float sheen=(.23+.91*luminance)*(.42+.58*coherence)*(.98+.73*striation);
            float lit=max(0.,dot(nh,soft));
            float street=max(0.,dot(nh,kicker));
            float keyMask=.11+.89*lit*shadowKey;
            vec3 returnTint=mix(vec3(1.),min(pigment/max(luma,.004),vec3(1.6)),.48);
            vec3 broad=warm*(.063*primary+.014*secondary*returnTint+.004*pow(lit,10.));
            float solar=dot(tangent,normalize(v+sun))+tilt;
            vec3 highlight=direct*exp(-93.*solar*solar/width)*(.067+.081*bright)*max(0.,dot(nh,sun));
            vec3 vault=normalize(vec3(.0,.0,1.)+.13*view-.37*side);
            float dome=dot(tangent,normalize(v+vault))+tilt;
            float window=exp(-38.*dome*dome/width);
            float band=dot(tangent,normalize(v+kicker));
            float scatter=exp(-26.*band*band/width);
            // Sky and storefronts stay visible in the dark shoulder of
            // each lock, even when the key is hidden by a neighbouring one.
            vec3 sky=ambientSky*(.012+.135*window)*(.11+.89*max(.0,dot(nh,vault)));
            vec3 spec=(broad*keyMask+highlight+sky)*sheen*inversesqrt(width);
            float rim=pow(street,2.)*(.041+.182*scatter)*(.38+luminance);
            vec3 glint=(spec+back*rim)*(1.-.52*silver);
            vec3 diffuse=base*(bounce*.79+.21)*(.971+.32*striation);
            diffuse*=1.-saturation*(.19+.224*lockBand);
            if(!indoor){
                // A fibre reflects a cone around its long axis. Sample two sides of
                // that cone in the live street probe, broadening the lobe on dry
                // hair. Only the vertical component of the fallback sees the sky.
                vec3 radial=nh-tangent*dot(nh,tangent);
                vec3 reflection=reflect(-v,radial*inversesqrt(max(dot(radial,radial),1.e-7)));
                vec3 pole=tangent*dot(reflection,tangent);
                vec3 spoke=reflection-pole;
                vec3 crossRay=cross(tangent,reflection)*mix(.32,.19,saturation);
                vec3 center=pole+spoke*mix(.947,.982,saturation);
                float mip=4.97-.84*saturation+.62*(1.-fine);
                vec4 scene=(textureLod(environment,center+crossRay,mip)+
                            textureLod(environment,center-crossRay,mip))*.5;
                vec3 dawn=mix(vec3(.052,.04,.035),ambientSky*1.42,smoothstep(-.23,.68,center.z));
                vec3 streetLight=min(vec3(1.96),scene.rgb+(1.-scene.a)*dawn);
                float grazing=pow(1.-clamp(dot(nh,v),0.,1.),4.);
                float splitWeight=(.35+.65*shadowKey)*(.52+.48*max(.0,nh.z));
                glint+=streetLight*(.058+.106*grazing)*sheen*splitWeight*(1.-.51*silver);
            }
            glint*=1.+saturation*(.07+.62*lockBand);
            color=ao*(diffuse+glint+.014*silk*smoothstep(.015,.16,L.z));
            if(!indoor){
                float strandWrap=lock?.41*(1.-alpha):.077;
                color+=windowRim(P,nh,v,tangent,strandWrap)*ao*(.64+.42*striation);
            }
            if(root){
                // A few short, differently pigmented fibres bridge the
                // exposed scalp and the denser brushed-back hair.
                float t=clamp((texel.y-944.)/80.,0.,1.);
                float weight=smoothstep(.09,.58,t)*(.39+.61*alpha);
                vec3 skin=tone*(.52+.06*shadowKey)*(.31+.62*irradiance);
                color=mix(skin,color*(.79+.21*t),.22+.78*weight);
            }else if(lock){
                float transmission=.058*(1.-alpha)+.051*contour;
                color+=transmission*back*(.48+.35*fine)*luminance;
            }
            // Fine hairs rising from the skin transmit more bounce than
            // an overlapping curtain. This is measured in the rest groom.
            float contact=(1.-rootDye);
            vec3 scalpLight=tone*(.34+.18*shadowKey)*(.24+.62*irradiance);
            color=mix(color,scalpLight,.69*contact);
        }else{
            base=kind==LASH?vec3(.047,.026,.019):mix(dye,vec3(.038,.024,.016),.95);
            if(kind==LASH)base+=detail.z*vec3(.058,.034,.022);
            float density=kind==BROW?pow(alpha,.76)*(.86+.14*swatch.r):pow(alpha,.55);
            color=mix(tone*.68,base,density)*(.25+.75*irradiance)*ambient;
            if(fringePass!=0){
                coverage=kind==BROW?pow(alpha,.81)*.864:pow(alpha,.93)*.88;
                color=base*(.26+.74*irradiance)*ambient;
            }
        }
    }else if(kind==TEETH){
        // Thin incisal edges cool as the dentin tapers. Pale translucency
        // across the face of a tooth gives way to a warmer gum shadow.
        float gap=smoothstep(.005,.86,action.y);
        float front=smoothstep(.059,.086,L.x);
        float middle=1.-smoothstep(.007,.025,abs(L.y));
        float faceOn=smoothstep(.13,.94,dot(v,n));
        float arch=(.235+.765*middle)*(.31+.69*front)*(.52+.48*faceOn);
        float access=arch*(.65+.35*gap)*(.86+.14*shadowKey);
        vec3 lamp=ambientSky*.32+warm*fill*(.29+.176*key)+direct*(.21+.25*daylight);
        lamp+=vec3(.114,.073,.056);
        float enamel=smoothstep(.40,.86,swatch.g/max(.01,swatch.r));
        float edgeThickness=smoothstep(.16,.75,abs(dot(n,normalize(model[2].xyz))));
        vec3 ivory=mix(vec3(.928,.873,.795),vec3(.856,.745,.548),.32*ageMap);
        vec3 dentin=mix(vec3(.764),base,.5)*ivory;
        dentin=mix(dentin,dentin*vec3(.88,.935,1.067),edgeThickness);
        float shade=pow(1.-clamp(dot(v,n),.0,1.),2.);
        dentin*=1.-.21*shade;
        color=dentin*(.018+arch*(.089+.024*(1.-gap))+lamp*access);
        float glint=pow(max(.0,dot(n,normalize(v+soft))),91.);
        color+=.061*warm*glint*access;
        color=mix(base*vec3(.49,.46,.4)*(.12+.38*lamp*arch),color,enamel);
        // Output alpha is 1 + tissue. Reserve [2.25,3] for enamel.
        tissue=1.25+.75*enamel;
    }else if(kind==TONGUE){
        float depth=smoothstep(.042,.086,L.x);
        float cavity=smoothstep(.01,.89,action.y);
        color=base*vec3(.27,.21,.19)*(.12+(.32+.33*cavity)*depth)*(.36+.64*irradiance);
        float wet=pow(max(.0,dot(n,normalize(v+soft))),49.);
        color+=vec3(.088,.046,.033)*depth*wet;
    }else{
        color=vec3(.018,.003,.004)*(.5+.5*shadowKey);
    }
    if((night||sunset)&&(kind==SKIN||kind==NECK||kind==HAIR||kind==BROW))color+=.32*(1.-booth)*street(P,n,refl,base,.08);
    if(!indoor&&(kind==SKIN||kind==NECK||kind==HAIR||kind==BROW||kind==BRISTLE)){
        bool strand=kind==HAIR||kind==BROW||kind==BRISTLE;
        color+=(1.-booth)*shopFill(P,n,refl,base,strand?.045+.083*edge:.032+.03*edge,strand?.21:.247);
        vec3 reflected=concourseLight(P,n,refl,base,strand?.052+.083*edge:.03+.024*edge,strand?.24:.19);
        float self=ambient*(.72+.28*shadowKey);
        color+=reflected*mix(1.,(strand?.54:.47)*self,booth);
    }
    if(diner&&(kind==SKIN||kind==NECK||kind==HAIR||kind==BROW||kind==BRISTLE)){
        bool strand=kind==HAIR||kind==BROW||kind==BRISTLE;
        vec3 tableside=concourseLight(P,n,refl,base,strand?.067+.085*edge:.031+.025*edge,.17);
        // The broad pendant should not overpower the window on the cheek.
        // The opposite temple still catches light from the tiled wall.
        float wrap=.5-.5*dot(n,soft);
        vec3 enamel=vec3(.66,.856,.828);
        vec3 bounced=mix(vec3(1.),enamel,.25+.36*wrap);
        color+=tableside*bounced*(strand?.90:.453)*(.38+.62*shadowKey);
    }
    if(studio==0&&(kind==SKIN||kind==NECK||kind==HAIR||kind==BROW||kind==BRISTLE||kind==LASH))
        color=apronLight(color,P,n,v,base,kind==SKIN?.75:.47);
    vec3 sensor=studio==1?pow(max(color,vec3(0.)),vec3(1./2.2)):color;
    frag=composite(vec4(sensor,fringePass!=0?coverage:studio==1?1.:1.+tissue));
}
