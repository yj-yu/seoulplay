#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 uv;
layout(location=3)in vec4 tint;
uniform mat4 vp;
uniform vec3 eye;
uniform float vigor,time;
out vec3 P,N,C;
out vec2 U;
flat out int code;
void main(){
    P=pos; N=normal; C=tint.rgb; U=uv;
    code=int(tint.a*255.+.5);
    if(code==26)P.x+=.095*(2.1-P.z)*sin(time*1.74+.24*P.y);
    if(code==11 || code==12){
        P.z=.97+(P.z-.97)*vigor;
        float height=max(0.,P.z-1.);
        P.x+=.012*height*sin(time*1.8+P.y*3.);
        N.z/=vigor;
    }
    gl_Position=vp*vec4((P-eye)*vec3(1,-1,1),1);
}
