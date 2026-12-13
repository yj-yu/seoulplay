#version 330
uniform vec3 eye;
uniform mat4 vp;layout(location=0)in vec3 pos;layout(location=1)in vec2 uv;layout(location=2)in vec3 col;
out vec3 P,C;out vec2 U;
void main(){P=pos;U=uv;C=col.bgr;gl_Position=vp*vec4(pos-eye,1);}
