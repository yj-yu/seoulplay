#version 330
in vec3 light;
out vec4 frag;
void main(){frag=vec4(light,1.);}
