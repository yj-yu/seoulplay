#version 330
out vec2 U;
void main(){U=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(U*2.-1.,0.,1.);}
