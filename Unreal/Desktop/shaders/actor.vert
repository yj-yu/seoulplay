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
void main(){
    code=int(tint.a*255.+.5);
    localPoint=pos;
    P=(model*vec4(pos-vec3(code==4?.007:0.,0.,0.),1)).xyz;
    N=mat3(model)*normal;
    C=tint.rgb;
    U=uv;
    gl_Position=vp*vec4(P-eye,1.);
}
