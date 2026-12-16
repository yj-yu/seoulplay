#version 330
#include "face_pose.glsl"
uniform vec2 pixels;
out vec3 fibre;
uniform vec3 ends,part,flutter;
uniform mat4 vp,model;
uniform vec3 eye;
uniform vec2 eyeA,eyeB;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 tex;
layout(location=2)in vec3 normal;
layout(location=3)in vec3 material;
#include "drape.glsl"
out vec3 P,N,L,relative,hairAcross,hairAlong;
out vec2 U,irisRest;
out float ambient,rootDye;
flat out int kind;
void main(){
    kind=int(material.x+.5);
    ambient=material.y;
    fibre=vec3(0.);
    if(kind==11||kind==12){
        bool beard=kind==12;
        vec3 move=vec3(0.),slope=vec3(0.);
        if(beard)facePose(pos,kind,move,slope);
        L=pos+(beard?move/6400.:ends*smile.x+part*smile.y+flutter*smile.z);
        if(!beard)L=settle(pos,L);
        P=(model*vec4(L,1.)).xyz;
        relative=mat3(model)*L+(model[3].xyz-eye);
        hairAlong=normalize(mat3(model)*(beard?blink:drapeAxis(pos,normal)));
        vec3 d=cross(relative,hairAlong);
        vec3 wing=d*inversesqrt(max(1.e-12,dot(d,d)));
        vec3 surface=beard?normal+slope/63.:vec3(L.x+.006,L.y*1.12,(L.z-.041)*.87);
        N=normalize(mat3(model)*surface);
        // The real filament can be much narrower than a sample. Raster
        // at least one pixel on either side and integrate coverage below.
        gl_Position=vp*vec4(relative,1.);
        vec4 projected=vp*vec4(wing,0.);
        float scale=length(projected.xy*pixels)*.5/max(.022,gl_Position.w);
        float radius=(beard?material.z:blink.x)*length(model[0].xyz)*scale;
        float padded=radius+.93;
        gl_Position.xy+=tex.x*projected.xy*(padded/max(.1,scale));
        fibre=vec3(tex.x*padded,radius,beard?lidN.y:blink.y);
        U=tex;
        irisRest=tex;
        rootDye=beard?lidN.x:material.z;
        hairAcross=wing;
        return;
    }
    vec3 move=vec3(0.),slope=vec3(0.);
    if(kind!=6)facePose(pos,kind,move,slope);
    // Hair uses slots 4-7 for the strand frame, guide weights and root pigment.
    bool hair=kind==6;
    rootDye=hair?roundLips.x:(kind==10?-material.z:1.);
    if(hair)fibre.xy=roundLips.yz;
    hairAcross=hair?mat3(model)*drapeAxis(pos,blink):vec3(0.);
    hairAlong=hair?mat3(model)*drapeAxis(pos,jaw):vec3(0.);
    L=pos+(hair?ends*smile.x+part*smile.y+flutter*smile.z:move/6400.);
    if(hair)L=settle(pos,L);
    vec3 shade=normal+slope/63.;
    if(hair)shade=drapeAxis(pos,shade);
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
