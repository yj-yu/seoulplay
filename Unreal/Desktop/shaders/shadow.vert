#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec2 uv;
layout(location=3)in vec3 material;
layout(location=2)in vec4 partUV;
#include "canopy.glsl"
uniform int cutout;
out float leafCover;
#include "coach_pose.glsl"
#include "drape.glsl"
#include "face_pose.glsl"
out vec2 U;
uniform vec3 ends,part,flutter;
uniform mat4 light,model;
uniform int posed;
uniform vec3 origin;
void main(){
    U=uv;
    vec3 p=pos,auxNormal=vec3(0.);
    leafCover=1.;
    if(cutout==2)leafCover=crown(p,uv,partUV.w);
    else poseCoach(partUV.x,p,auxNormal);
    if(posed==2){
        p=settle(pos,p+ends*smile.x+part*smile.y+flutter*smile.z);
    }else if(posed==1){
        vec3 move,slope;
        facePose(pos,int(material.x+.5),move,slope);
        p+=move/6400.;
        if(material.z>0.)p=mix(p,p*mat3(neck),material.z);
    }
    gl_Position=light*vec4(mat3(model)*p+(model[3].xyz-origin),1.);
}
