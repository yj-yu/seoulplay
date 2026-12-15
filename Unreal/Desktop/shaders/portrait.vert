#version 330
uniform float pressLips;
uniform vec2 tongue;
uniform vec3 ends,part,flutter;
uniform mat4 vp,model;
uniform vec3 eye,action,detail;
uniform vec2 eyeA,eyeB;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tex;
layout(location=2)in vec3 normal;
layout(location=3)in vec3 material;
uniform mat4 neck;
layout(location=4)in vec3 blink;
layout(location=5)in vec3 jaw;
layout(location=6)in vec3 smile;
layout(location=7)in vec3 roundLips;
layout(location=8)in vec3 brows;
layout(location=9)in vec3 press;
layout(location=10)in vec3 lidN;
layout(location=11)in vec3 jawN;
layout(location=12)in vec3 smileN;
layout(location=13)in vec3 lipsN;
layout(location=14)in vec3 browN;
layout(location=15)in vec3 pressN;
out vec3 P,N,L,relative,hairAcross,hairAlong;
out vec2 U,irisRest;
out float ambient,rootDye;
flat out int kind;
void main(){
    kind=int(material.x+.5);
    ambient=material.y;
    float opening=action.y;
    if(kind==8){
        float tip=smoothstep(.054,.077,pos.x);
        float arch=(1.-tip)*smoothstep(.026,.048,pos.x);
        opening-=(opening+.116)*dot(tongue,vec2(tip,arch));
    }
    vec3 move=blink*action.x+jaw*opening+smile*action.z+roundLips*detail.x+brows*detail.y+press*pressLips;
    vec3 slope=lidN*action.x+jawN*opening+smileN*action.z+lipsN*detail.x+browN*detail.y+pressN*pressLips;
    // Hair uses slots 4-7 for the strand frame, guide weights and root pigment.
    bool hair=kind==6;
    rootDye=hair?roundLips.x:1.;
    hairAcross=hair?mat3(model)*blink:vec3(0.);
    hairAlong=hair?mat3(model)*jaw:vec3(0.);
    L=pos+(hair?ends*smile.x+part*smile.y+flutter*smile.z:move/6400.);
    vec3 shade=normal+slope/63.;
    if(material.z>0.){
        L=mix(L,L*mat3(neck),material.z);
        shade=mix(shade,shade*mat3(neck),material.z);
    }
    P=(model*vec4(L,1.)).xyz;
    N=mat3(model)*shade;
    irisRest=tex;
    U=tex+(kind==1?(L.y>0.?eyeB:eyeA):vec2(0.));
    // Preserve sub-millimetre face detail in districts far from world zero.
    relative=mat3(model)*L+(model[3].xyz-eye);
    gl_Position=vp*vec4(relative,1.);
}
