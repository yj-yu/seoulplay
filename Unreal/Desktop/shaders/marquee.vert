#version 330
uniform mat4 vp;
uniform vec3 eye;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 uv;
out vec2 U;
out vec3 ray;
void main(){
    U=uv;
    ray=pos-eye;
    gl_Position=vp*vec4(ray,1.);
}
