#version 330
#include "face_pose.glsl"
uniform vec3 ends,part,flutter;
uniform mat4 vp,model;
uniform vec3 eye;
uniform vec2 eyeA,eyeB;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tex;
layout(location=2)in vec3 normal;
layout(location=3)in vec3 material;
uniform mat4 neck;
out vec3 P,N,L,relative,hairAcross,hairAlong;
out vec2 U,irisRest;
out float ambient,rootDye;
flat out int kind;
void main(){
    kind=int(material.x+.5);
    ambient=material.y;
    vec3 move=vec3(0.),slope=vec3(0.);
    if(kind!=6)facePose(pos,kind,move,slope);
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
