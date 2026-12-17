#include "coach_light.glsl"
in vec3 relative,N,rest;
in vec2 U;
in float ambient,dyeAmount,forearm,handSide,sleeve;
flat in int kind;
uniform sampler2D fabric,relief;
uniform sampler2DShadow shadow;
uniform vec3 pigment,skinTone,wash;
uniform int pattern,studio,casting,weave,hiddenHands;
out vec4 frag;
uniform vec3 coatRain;
uniform vec3 weatherFilm;
#include "fabric_rain.glsl"
#include "shift_kit.glsl"

// Cotangent frame from the deformed garment. All UV seams and mirrored
// panels retain their own tangent, including on a bent elbow or raised arm.
vec3 mapped(vec3 n,vec3 bump){
    vec3 a=dFdx(relative), b=dFdy(relative);
    vec2 c=dFdx(U),d=dFdy(U);
    vec3 right=cross(b,n),up=cross(n,a);
    vec3 x=right*c.x+up*d.x,y=right*c.y+up*d.y;
    float scale=inversesqrt(max(1e-22,max(dot(x,x),dot(y,y))));
    return normalize(n*max(.44,bump.z)+(x*bump.x-y*bump.y)*scale);
}
void main(){
    // A removable prosthesis, raised palm or finger pose replaces only the
    // underlying hand. Bits 0 and 1 suppress palms, bit 2 opens the left cuff.
    if(kind==2 && (hiddenHands & (handSide<0.?1:2))!=0)discard;
    if(kind==0 && (hiddenHands & 4)!=0 && forearm>.60 && rest.z<1.044)discard;
    if(kind==8 && (hiddenHands & 4)==0)discard;
    if(casting!=0){frag=vec4(1.);return;}
    vec3 pos=relative+eye;
    vec3 v=normalize(-relative);
    vec3 n=normalize(N);
    if(dot(v,n)<0.)n=-n;
    // Edges of straps, metal chips, lenses and individual ceramic plates
    // can all point to one solid swatch. An anisotropic sample over an
    // ellipse with zero area can yield NaN and pollute the lens mip chain.
    vec2 du=dFdx(U),dv=dFdy(U);
    float area=abs(du.x*dv.y-du.y*dv.x);
    bool swatch=area<1.e-12;
    vec3 source=(swatch?textureLod(fabric,U,0.):textureGrad(fabric,U,du,dv)).rgb;
    vec3 bump=swatch?vec3(0.,0.,1.):textureGrad(relief,U,du,dv).rgb*2.-1.;
    float near=1.-smoothstep(.002,.006,length(fwidth(rest)));
    float rough=.71;
    float fuzz=1.;
    vec3 base;
    float tape=0.;
    vec3 lamp=vec3(0.);
    float kitAA=clamp(.48*length(fwidth(rest)),.00028,.013);
    if(kind<=1){
        vec3 yarn=pow(source,vec3(2.2));
        float luma=dot(yarn,vec3(.2126,.7152,.0722));
        float neutral=pattern==0?.064:pattern==1?.047:pattern==2?.065:pattern==3?.019:.098;
        float response=clamp(luma/neutral,.036,3.6);
        vec3 panel=pigment*response;
        float mask=dyeAmount;
        if(pattern==1&&mask<.5)mask*=.34;
        if(pattern==3)mask*=1.-smoothstep(.23,.48,max(source.r,source.b));
        if(pattern==2)mask*=.79;
        base=mix(yarn,panel,mask);
        // On the new cuts, only the trouser panels sample the upper
        // 3584 rows of the main fabric map without receiving coat dye.
        if(pattern>=4&&kind==0&&mask<.01&&U.y<.875&&wash.x>0.)
            base=wash*sqrt(max(.001,luma/(pattern==6?.015:.089)));
        if(weave!=0&&mask>.27){
            vec2 cell=rest.yz*vec2(14.,11.)+rest.x*vec2(5.,0.);
            cell.x+=mod(floor(cell.y),2.)*.5;
            vec2 border=abs(fract(cell)-.5);
            float edge=smoothstep(.46,.492,max(border.x,border.y));
            float id=mod(floor(cell.x)+2.*floor(cell.y),5.);
            vec3 other=weave==2?vec3(.047,.135,.264):vec3(.043,.21,.19);
            base*=1.-.25*edge;
            base=mix(base,other*(.61+.33*response),.49*step(id,2.)*mask);
        }
        // Weft and warp are subtle at normal play distance.
        float grain=(noise(U*4800.)-.5)*near;
        base*=1.+.18*grain;
        float depth=1.25;
        if(kind==1){rough=.43;fuzz=.18;}
        else if(pattern==3&&U.x>.875&&U.y>.125&&U.y<.25){
            rough=.37;fuzz=.54;
            depth=.86;
        }
        else if(mask>.12){
            if(pattern==5){rough=.34;fuzz=.2;depth=.73;}
            if(pattern==6){rough=.44;fuzz=.24;depth=.84;}
            if(pattern==7){rough=.81;fuzz=1.32;depth=1.05;}
        }
        if(shiftKit.x>.5&&kind==0&&mask>.42)
            tape=workPanels(base,rough,fuzz,response,kitAA);
        bump.xy*=depth;
        n=mapped(n,bump);
    }else if(kind==2){
        float t=U.x*4.14;
        float seam=1.-smoothstep(.064,.166,abs(fract(t+.5)-.5));
        float pad=smoothstep(3.34,3.5,t)*(1.-smoothstep(3.86,4.0,t));
        if(handSide<0. && (hiddenHands & 4)!=0){
            vec3 ceramic=vec3(.57,.58,.55);
            float joint=seam*smoothstep(.78,1.,t);
            float insert=1.-smoothstep(.008,.014,abs(rest.x-.005));
            insert*=smoothstep(.78,.797,rest.z)*(1.-smoothstep(.82,.831,rest.z));
            base=mix(ceramic,vec3(.027,.046,.056),max(joint,insert));
            base=mix(base,vec3(.123,.158,.17),pad*.72);
            rough=.33;fuzz=.02;
        }else{
            // The nail plate is fitted to the dorsal surface in bind space.
            // Its short ivory edge follows the last joint as it curls.
            float glow=smoothstep(1.04,3.92,t);
            float width=smoothstep(3.28,3.58,t)*(1.-smoothstep(3.91,4.02,t));
            float nail=smoothstep(.37,.64,U.y*width);
            float tip=smoothstep(3.78,3.9,t);
            float cuticle=1.-smoothstep(.04,.26,abs(U.y*width-.52));
            float fold=seam*smoothstep(.55,1.12,t);
            float grain=(noise(rest.xy*657.+rest.z*521.)-.5)*near;
            base=skinTone*vec3(.635,.648,.716);
            base*=mix(vec3(1.),vec3(1.078,.894,.877),glow);
            base*=1.-.089*fold-.051*cuticle+.065*grain;
            vec3 plate=mix(vec3(.58,.337,.273),base,.51);
            plate=mix(plate,vec3(.7,.571,.478),.52*tip);
            base=mix(base,plate,nail);
            rough=mix(.52,.25,nail);
            fuzz=.27*(1.-nail);
        }
    }else if(kind>=4){
        base=pow(source,vec3(2.2));
        rough=kind==4?.70:kind==5||kind==8?.35:kind==6?.16:.56;
        fuzz=kind==4?.35:.02;
        if(shiftKit.x>.5&&kind==8)
            lamp=loadCell(base,rough,kitAA);
        if(shiftKit.x<-.5&&kind==4)
            base=mix(base,vec3(.019,.084,.079),.8);
    }else{
        // The return under the neckline is part of the same fabric.
        // The U channel is the reflectance profile around the rolled
        // edge. V crosses the row of stitches and the inner facing.
        float a=atan(rest.y,rest.x-.0105);
        float arc=101.*a+1.5*sin(4.*a);
        float thread=exp(-34.*abs(U.y-.51))+exp(-44.*abs(U.y-.76));
        float stitch=thread*(.58+.42*cos(arc*1.44))*near;
        float ribs=cos(arc*1.26+.48*U.y)*(.5+.5*smoothstep(.28,.49,U.y));
        vec3 cotton=pattern==3?vec3(.67,.678,.733):pattern==0?vec3(.088,.106,.118):vec3(.051,.062,.076);
        float fibre=(noise(rest.yz*1045.+rest.x*312.)-.5)*near;
        if(pattern==3){
            // A smooth poplin facing tucked behind the formal collar.
            // Only the turn of the fabric should show next to the tie.
            ribs*=.11;
            stitch*=.28;
            fibre*=.63;
        }
        base=cotton*(1.1*U.x)*(.91+near*.117*ribs+.42*stitch+.17*fibre);
        rough=.76-.08*thread;
        fuzz=.82+.51*thread;
    }
    vec3 atSeat;
    float booth=fittingRoom(relative,atSeat);
    float coach=headliner(relative);
    bool inside=studio!=0 || coach>.8;
    // Damp fabric darkens between the exposed yarns. A waxed seam
    // returns sharper points of light. Anchor the pattern on the bind
    // pose so sleeves carry the wet patches through an elbow bend.
    float wet=0., film=0.;
    if(weatherFilm.x>0.&&!inside){
        vec2 chart=vec2(rest.y+.413*rest.x,rest.z-.61*rest.x);
        float rainSide=mix(coatRain.x,coatRain.y,smoothstep(-.16,.16,rest.y));
        float shoulder=smoothstep(1.07,1.41,rest.z);
        float facing=max(0.,dot(n,normalize(vec3(-.116,-.031,1.))));
        float dampness=.61*noise(18.*chart+weatherFilm.y*.39)+.39*noise(chart*vec2(66.,21.));
        float grit=noise(chart*287.+weatherFilm.y*.78);
        float splash=1.-smoothstep(.115,.418,rest.z-.171*(dampness-.5)-.043*grit);
        float shadowing=(.17+.29*shoulder+.53*facing)*rainSide;
        shadowing+=coatRain.z*splash*.83;
        float saturation=smoothstep(.19,.95,shadowing+.58*(dampness-.37)+.17*(grit-.5));
        wet=clamp(.53*shadowing+.52*saturation,0.,1.)*(1.-booth);
        float repel=kind==2?.29:kind>3?.91:pattern==7?.27:pattern==3?.47:.77;
        if(kind==2)wet*=.57;
        film=fabricRain(rest,relative,n,weatherFilm,wet*repel);
        rough=clamp(rough*(1.-.31*wet)-.33*film,.095,.95);
        fuzz*=1.-.68*wet;
        base*=1.-wet*(.033+.088*dampness);
    }
    bool late=weather==3&&!inside, gold=weather==1&&!inside;
    vec3 q=(light*vec4(pos+.048*n,1.)).xyz*.5+.5;
    float lit=inside||any(greaterThan(abs(q.xy-.5),vec2(.498)))?0.:texture(shadow,q-vec3(0,0,.00007));
    vec3 sunRGB=weather==0?vec3(1.27,1.15,1.01):gold?vec3(1.62,.75,.36):vec3(.26,.34,.42);
    vec3 skyLight=late?vec3(.082,.125,.218):gold?vec3(.235,.27,.355):vec3(.31,.375,.47);
    vec3 soft=normalize(v+(inside?vec3(.69,.45,.64):vec3(.56,-.31,.63)));
    vec3 key=late?vec3(.41,.36,.32):gold?vec3(.69,.46,.35):vec3(.63,.587,.56);
    if(inside)key=studio==2?vec3(.91,.62,.43):vec3(.77,.65,.56);
    if(contactCount>0)soft=contactKey;
    vec3 field=streetExposure(pos,n);
    vec3 daylight=vaultLight(field,n);
    skyLight*=daylight;
    key*=mix(daylight,vec3(1.),.29);
    if(weather>=2)sunRGB*=daylight;
    if(contactCount==0)soft=normalize(soft+vec3(1.17*field.yz,0.));
    float shadowKey=castVisibility(0,relative,n);
    key*=.27+.73*shadowKey;
    skyLight*=.86+.14*shadowKey;
    if(!inside)lit=closeSun(lit,relative,n)*skylightAt(eye+relative);
    lit*=castVisibility(1,relative,n);
    if(booth>0.)soft=normalize(mix(soft,doorway(atSeat),booth));
    float diffuse=max(0.,dot(n,soft));
    float sheen=pow(1.-clamp(abs(dot(n,v)),0.,1.),3.);
    float grazing=pow(max(0.,dot(n,normalize(v+soft))),mix(93.,15.,rough));
    float fibre=.045*fuzz*sheen;
    vec3 bounce=skyLight*(.72+.41*n.z)+vec3(.057,.04,.023)*max(0.,-n.z);
    bounce+=pavementLight(field,n,v,1.-shadowKey)*.68;
    if(hasBounce!=0){
        float near=1.-smoothstep(3.,15.,length(relative));
        vec4 indirect=streetIrradiance(n);
        vec3 walls=indirect.rgb*(.74+.22*shadowKey);
        bounce=mix(bounce,mix(walls,skyLight,.25),near*(late?.39:.57));
        if(gold){
            sunRGB*=mix(vec3(1.),vec3(.78,1.02,1.23),near);
            key*=mix(vec3(1.),vec3(.68,1.02,1.39),near);
        }
    }
    if(coach>0.){
        bounce=mix(bounce,vec3(.25,.278,.335)*(.94+.53*n.z),coach);
        key=mix(key,vec3(.78,.685,.573)*(.34+.66*shadowKey),coach);
        lit*=1.-coach;
    }
    if(booth>0.){
        lit*=1.-booth;
        key=mix(key,doorColour()*(.21+.727*shadowKey),booth);
        vec3 wall=vec3(.071,.105,.104)*(.89+.37*n.z);
        float rib=max(.0,dot(n,haloLight(atSeat)));
        bounce=mix(bounce,wall+vec3(.45,.291,.176)*rib,booth);
    }
    vec3 energy=bounce+lit*sunRGB*max(0.,dot(n,sun))+key*diffuse;
    float contact;
    vec3 oled=screenBounce(relative,n,contact);
    energy=energy*contact+oled;
    vec3 shade=base*energy*(1.-.34*wet)+key*(fibre+(.018+.16*wet)*grazing);
    shade+=(1.-booth)*contact*shopFill(pos,n,reflect(-v,n),base,.013+.038*grazing+.058*wet,.37-.149*wet);
    if(wet>0.){
        vec3 ray=reflect(-v,n);
        float skyBand=smoothstep(.03,.56,ray.z);
        float rim=.18+.82*sheen;
        // A drop has a broad reflected vault and a tight moving highlight.
        float highlight=pow(max(0.,dot(n,normalize(soft+v))),132.);
        vec3 top=skyLight*(.37+skyBand)*(.18+.82*shadowKey);
        shade+=wet*rim*(.074*top+.026*key);
        shade+=film*(top*.183+key*(.012+.75*highlight));
    }
    if(kind!=2&&length(relative)<7.)
        shade+=windowRim(pos,n,v,vec3(0.),.0)*(.28+.19*fibre)*(1.-smoothstep(5.,7.,length(relative)));
    if(studio==4)shade+=contact*concourseLight(pos,n,reflect(-v,n),base,.024+.052*grazing,.068)*.72;
    if(!inside)shade+=mix(1.,.46,booth)*contact*concourseLight(pos,n,reflect(-v,n),base,.024+.052*grazing+.082*wet,.068);
    if(late||gold)shade+=.32*(1.-booth)*street(pos,n,reflect(-v,n),base,.15);
    if(kind==5||kind==6||kind==8){
        vec3 sky=skyLight*(.22+1.2*smoothstep(-.2,.54,reflect(-v,n).z));
        shade+=sky*(.048+.28*sheen)+key*grazing*(kind==6?.57:.17);
    }
    if(kind==2&&!(handSide<0.&&(hiddenHands&4)!=0)){
        // Soft transmission on thin fingertips and a tighter highlight on the nail.
        float wrap=clamp(.225-.7*abs(dot(n,soft)),0.,1.);
        shade+=base*key*vec3(.87,.37,.29)*wrap;
        shade+=key*pow(max(0.,dot(n,normalize(v+soft))),121.)*.37*(.52-rough);
    }
    if(tape>0.){
        float retro=pow(max(dot(v,soft),0.),9.)*smoothstep(.1,.59,dot(n,v));
        shade+=tape*(key*(.45+2.7*retro)+vec3(.527,.592,.564)*(.36+.41*grazing));
    }
    shade=shade*ambient+lamp;
    if(studio==0)shade=apronLight(shade,pos,n,v,base,.22);
    frag=vec4(studio==1?pow(max(shade,vec3(0.)),vec3(1./2.2)):shade,1.);
}
