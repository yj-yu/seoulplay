#version 330
uniform vec3 eye;
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 uv;
layout(location=3)in vec4 tint;
uniform mat4 vp,model;
out vec3 P,N,C,localPoint;
out vec2 U;
flat out int code;
#include "coach_pose.glsl"
void main(){
    code=int(tint.a*255.+.5);
    localPoint=pos;
    vec3 norm=normal;
    poseCoach(uv.x,localPoint,norm);
    P=(model*vec4(localPoint-vec3(code==4?.007:0.,0.,0.),1)).xyz;
    N=mat3(model)*norm;
    if((code>=21 && code<=24)||code==58){
        // Inverse transpose for orthogonal axes with unequal scale.
        vec3 axisScale=vec3(dot(model[0].xyz,model[0].xyz),dot(model[1].xyz,model[1].xyz),
                            dot(model[2].xyz,model[2].xyz));
        N=mat3(model)*(normal/max(axisScale,vec3(.00001)));
    }
    C=tint.rgb;
    U=uv;
    gl_Position=vp*vec4(P-eye,1.);
}
