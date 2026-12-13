#version 330
uniform vec3 eye;
layout(location=0)in vec3 pos;
layout(location=1)in vec4 params;
uniform mat4 vp;
out vec4 Q;
out vec3 P;
void main(){
    P=pos;
    Q=params;
    gl_Position=vp*vec4(pos-eye,1.);
}
