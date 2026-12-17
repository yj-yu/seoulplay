#version 330
uniform mat4 vp;
uniform vec3 eye;
uniform vec3 hit,activeNotes;
uniform float seconds;
layout(location=0) in vec3 pos;
layout(location=1) in vec2 uv;
layout(location=2) in vec3 paint;
out vec3 P,Color;
out vec2 T;
flat out int material,track;
void main(){
    material=int(floor(uv.x/16.));
    track=int(uv.x)-16*material;
    T=vec2(fract(uv.x)*4.,uv.y);
    Color=paint.bgr;
    P=pos;
    if(material==12){
        float wave=.5+.5*sin(19.*(P.x+.13)+26.*P.y-seconds*4.);
        float level=activeNotes[track]*(.48+hit[track]);
        P.z+=(P.z-.982)*level*(.51+wave*1.88);
    }
    gl_Position=vp*vec4(P-eye,1.);
}
