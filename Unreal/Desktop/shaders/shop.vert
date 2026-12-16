#version 330
uniform vec3 eye;
uniform mat4 vp;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 uv;
layout(location=2)in vec3 code;
out vec3 relativePos;
out vec2 paneUV;
flat out vec3 storeCode;
void main(){
    paneUV=uv;
    storeCode=code.bgr;
    relativePos=pos-eye;
    gl_Position=vp*vec4(relativePos,1.);
}
