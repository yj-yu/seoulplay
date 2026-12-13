#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 uv;
layout(location=3)in vec4 tint;
uniform mat4 vp;
uniform vec3 eye;
out vec3 P,N,C;
out vec2 U;
flat out int code;
void main(){
    P=pos; N=normal; C=tint.rgb; U=uv;
    code=int(tint.a*255.+.5);
    gl_Position=vp*vec4((P-eye)*vec3(1,-1,1),1);
}
