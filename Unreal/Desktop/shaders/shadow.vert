#version 330
layout(location=1)in vec2 uv;out vec2 U;
layout(location=0)in vec3 pos;
uniform mat4 light,model;
void main(){U=uv;gl_Position=light*model*vec4(pos,1.);}
