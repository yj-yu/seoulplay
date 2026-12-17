#version 330
#include "canopy.glsl"
uniform vec3 eye;
uniform mat4 vp;
uniform int layer;
uniform vec3 served,pot;
layout(location=0)in vec3 pos;
layout(location=1)in vec2 uv;
layout(location=2)in vec4 col;
flat out int scheme;
out vec3 P,C,relativePos;
out vec2 U;
out float leafCover;

vec3 serve(vec3 p){
    float side=sign(p.x-pot.x);
    vec2 centre=pot.xy+vec2(.19*side,-1.96-.244*side);
    vec2 local=p.xy-centre;
    if(uv.x<108.){
        // Follow the profile of the glazed bowl as the stock level rises.
        float f=smoothstep(0.,.265,served.x);
        float height=.071*(1.-f);
        float radius=height>.018?.134-.852*(height-.018):.141-.389*height;
        p.xy+=local*(radius/.141-1.);
        p.z-=height;
    }else if(uv.x<110.){
        // The long strands are released from one end. Gravity takes over
        // as each part clears the skimmer, then the strand sinks and rises.
        float index=fract(uv.x);
        float lag=.076*uv.y+.046*index;
        float t=max(0.,served.y-lag);
        float start=.132+.042*sin(index*46.+side);
        float travel=sqrt(start/4.905);
        float height=max(0.,start-4.905*t*t);
        float wet=max(0.,t-travel);
        p.xy-=local*.61*height/start;
        p.xy+=.10*height*vec2(cos(index*38.),sin(index*29.));
        p.z+=height-.007*sin(33.*wet)*exp(-10.*wet);
    }else{
        // Rigid egg, spring onion rings and strips of seaweed. The pieces
        // have separate release times; none stretch as they fall.
        float t=max(0.,served.z-.084*uv.y);
        float start=uv.y<.001?.075:.113+.069*uv.y;
        float height=max(0.,start-4.905*t*t);
        float wet=max(0.,t-sqrt(start/4.905));
        vec2 drift=uv.y<.001?vec2(-.20,.085):vec2(.25*cos(uv.y*41.),.22*sin(uv.y*44.));
        p.xy+=drift*height;
        p.z+=height-.0045*sin(40.*wet)*exp(-13.*wet);
    }
    return p;
}

void main(){
    P=pos;
    leafCover=1.;
    if(layer==7)leafCover=crown(P,uv,col.w);
    if(layer==3&&uv.x>=106.&&uv.x<112.&&min(served.x,min(served.y,served.z))<1.5)
        P=serve(pos);
    U=uv;
    // Apparent depth of the top layer beneath the stock. Keep deep
    // sections behind the opaque surface; fade the rest into the liquid.
    if(layer==3&&uv.x>=108.&&uv.x<109.&&pot.x!=0.){
        float h=P.z-pot.z-.932;
        U.y=h;
        if(h<.0035)P.z+=.734*(.0035-h);
    }
    C=col.bgr;
    scheme=int(round(col.a*255.));
    relativePos=P-eye;
    gl_Position=vp*vec4(relativePos,1);
}
