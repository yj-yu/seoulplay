#version 330
layout(location=0)in vec2 p;
layout(location=1)in vec2 uv;
layout(location=2)in vec4 color;
uniform vec2 canvas;
out vec4 tint;
out vec2 U;
void main(){
    U=uv;tint=color;
    gl_Position=vec4(2.*p.x/canvas.x-1.,1.-2.*p.y/canvas.y,0.,1.);
}
