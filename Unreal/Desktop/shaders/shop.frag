in vec3 relativePos;
in vec2 paneUV;
flat in vec3 storeCode;
uniform int captureEnv;
uniform sampler2D rooms,mirrorFilm;
uniform vec3 mirrorFrame,mirrorPlane;
uniform samplerCube environment;
out vec4 frag;

#define SHOP_FINISH vec4
#define READ_SHOP(uv,mip) textureLod(rooms,uv,mip)
vec4 arcade(vec2 Pane,vec3 Store,vec3 Sight,float Night,float Rain,float DistanceM,float WetClock){
#include "shoproom.glsl"
}

void main(){
    vec3 n=normalize(cross(dFdx(relativePos),dFdy(relativePos)));
    float dist=length(relativePos);
    vec3 v=-relativePos/max(.001,dist);
    if(dot(n,v)<0.)n=-n;
    vec3 sight=vec3(dot(v.xy,vec2(n.y,-n.x)),v.z,dot(n,v));
    float night=weather==3?1.:weather==1?.37:weather==2?.21:0.;
    vec4 finish=arcade(paneUV,storeCode,sight,night,weather==2?1.:0.,dist,time);
    vec3 frame=finish.rgb;
    if(!gl_FrontFacing)frame=vec3(.028,.04,.055);
    else if(captureEnv==0){
        // The sky completes missing pixels in the local street capture.
        vec3 ref=reflect(-v,n);
        float width=float(textureSize(environment,0).x);
        float lod=clamp(log2(1.+width*.5*length(fwidth(ref))),.45,3.);
        vec4 film=textureLod(environment,ref,lod);
        vec3 reflected=film.rgb+max(0.,1.-film.a)*sky(ref);
        // The glossy face receives an oblique street view. Match
        // the plane in camera space so an adjacent facade cannot borrow it.
        float gap=abs(dot(relativePos.xy,mirrorPlane.xy)+mirrorPlane.z);
        if(mirrorFrame.z>0.&&paneUV.x<1.5&&gap<.058&&dot(n.xy,mirrorPlane.xy)>.99994){
            vec2 screen=gl_FragCoord.xy*mirrorFrame.xy;
            vec4 actor=textureLod(mirrorFilm,screen,0.);
            float weight=mirrorFrame.z*(1.-smoothstep(.02,.058,gap));
            reflected*=1.-clamp(actor.a,0.,1.)*weight;
            reflected+=actor.rgb*weight;
        }
        frame=mix(frame,reflected,clamp(finish.a,0.,1.));
    }
    float fog=1.-exp(-pow(max(0.,dist-55.)*(weather==2?.00108:weather==3?.00142:.000365),1.96));
    fog=max(fog,smoothstep(1280.,1910.,dist));
    fog=max(fog,1.-exp(-max(0.,dist-11.)*(weather==2?.00176:weather==1?.00071:weather==3?.00087:.00056)));
    vec3 mist=haze();
    if(weather==1)mist+=vec3(1.16,.39,.038)*pow(max(0.,dot(-v,sun)),4.);
    frag=vec4(mix(frame,mist,fog),1.);
}
