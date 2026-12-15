#version 330
uniform float pressLips;
uniform mat4 vp,model;
uniform vec3 eye,action,detail;
uniform vec2 eyeA,eyeB;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tex;
layout(location=2)in vec3 normal;
layout(location=3)in vec2 material;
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
out vec3 P,N,L,relative;
out vec2 U,irisRest;
out float ambient;
flat out int kind;
void main(){
    kind=int(material.x+.5);
    ambient=material.y;
    vec3 move=blink*action.x+jaw*action.y+smile*action.z+roundLips*detail.x+brows*detail.y+press*pressLips;
    vec3 slope=lidN*action.x+jawN*action.y+smileN*action.z+lipsN*detail.x+browN*detail.y+pressN*pressLips;
    L=pos+move/6400.;
    P=(model*vec4(L,1.)).xyz;
    N=mat3(model)*(normal+slope/63.);
    irisRest=tex;
    U=tex+(kind==1?(L.y>0.?eyeB:eyeA):vec2(0.));
    // Preserve sub-millimetre face detail in districts far from world zero.
    relative=mat3(model)*L+(model[3].xyz-eye);
    gl_Position=vp*vec4(relative,1.);
}
