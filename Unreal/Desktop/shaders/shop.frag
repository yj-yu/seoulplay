in vec3 relativePos;
in vec2 paneUV;
flat in vec3 storeCode;
uniform int captureEnv;
uniform sampler2D rooms,mirrorFilm;
uniform vec3 mirrorFrame,mirrorPlane;
uniform samplerCube environment;
out vec4 frag;

uniform int workerCount;
uniform sampler2D workers;
uniform vec3 workOrigin[4],workShift[4];

// Sample the current view after tracing the rear wall but before the
// till and display. Refraction, trim and street reflections stay in front.
vec3 behindCounter(vec3 background,vec2 spot,vec2 slope,float endAt,vec3 normal,float wallFoot,float distanceToGlass){
    for(int j=0;j<workerCount;++j){
        vec3 origin=workOrigin[j];
        vec3 local=relativePos-origin;
        vec3 delta=workShift[j];
        vec3 test=local-vec3(normal.y,-normal.x,0.)*spot.x-vec3(0.,0.,spot.y-1.59);
        if(dot(test,test)>.004)continue;
        vec2 station=vec2(delta.x,1.05);
        vec2 hit=spot+slope*delta.z;
        vec2 uv=(hit-station)/vec2(1.72,2.28)+.5;
        vec2 wall=spot+slope*endAt;
        // Contact pools under the feet and a soft interruption of the
        // display light on the shelving behind the staff member.
        float shade=exp(-2.3*pow(abs(wall.x-station.x),2.)-1.82*pow(abs(wall.y-1.19),2.))*.18;
        shade+=.74*exp(-6.8*pow(abs(wall.x-station.x),2.)-8.1*pow(abs(endAt-delta.z),2.))*(1.-smoothstep(.0,.12,wall.y));
        background*=1.-delta.y*shade;
        if(endAt<=delta.z||any(lessThan(uv,vec2(.0)))||any(greaterThan(uv,vec2(1.))))break;
        vec2 cell=vec2(j%2,j/2);
        // 288 texels across 1.72 m, relative to 1008 across 8.48 m.
        float lod=clamp(log2(wallFoot*(1.+delta.z/distanceToGlass)*1.41),.0,4.);
        vec2 guard=vec2(8./288.,8./384.);
        vec4 actor=textureLod(workers,(cell+clamp(uv,guard,1.-guard))*.5,lod);
        float cover=clamp(actor.a,0.,1.);
        float trim=smoothstep(.0,.06,min(uv.x,1.-uv.x));
        vec3 lighting=vec3(1.76,1.66,1.59)*(.45+.55*smoothstep(.58,1.61,hit.y));
        return background*(1.-cover*trim*delta.y)+actor.rgb*lighting*trim*delta.y;
    }
    return background;
}
#define SHOP_WORKERS

#define SHOP_FINISH vec4
#define READ_SHOP(uv,mip) textureLod(rooms,uv,mip)
vec4 arcade(vec2 Pane,vec3 Store,vec3 Sight,float Night,float Rain,float DistanceM,float WetClock,vec3 PaneNormal){
#include "shoproom.glsl"
}

void main(){
    vec3 n=normalize(cross(dFdx(relativePos),dFdy(relativePos)));
    float dist=length(relativePos);
    vec3 v=-relativePos/max(.001,dist);
    if(dot(n,v)<0.)n=-n;
    vec3 sight=vec3(dot(v.xy,vec2(n.y,-n.x)),v.z,dot(n,v));
    float night=weather==3?1.:weather==1?.37:weather==2?.21:0.;
    vec4 finish=arcade(paneUV,storeCode,sight,night,weather==2?1.:0.,dist,time,n);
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
