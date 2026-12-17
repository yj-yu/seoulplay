#version 330
in vec3 point,light,chart;
in float intensity;
flat in int part;
uniform float seconds;
uniform vec3 eye;
out vec4 frag;
#include "brine.glsl"

void main(){
    float h=chart.z;
    float t=seconds;
    vec3 view=normalize(eye-point);
    vec3 n=normalize(cross(dFdx(point),dFdy(point)));
    float fresnel=1.-abs(dot(view,n));
    float shine=pow(max(0.,fresnel),3.7);
    vec3 glow=light;
    float brightness=.0;
    if(part==0){
        float a=atan(chart.y,chart.x);
        float branch=.69*sin(h*4.558+.24*sin(3.*a));
        float vein=abs(sin(6.*a+branch));
        float trace=sin(h*39.-2.2*t);
        float radial=abs(sin(12.*a-branch+.29*trace));
        float channel=1.-smoothstep(.01,.113,vein);
        float glowRing=exp(-52.*abs(h-.879));
        float lace=exp(-115.*abs(h-.991));
        vec2 ripple=chart.xy*h*14.;
        float dots=smoothstep(.67,.89,noise(ripple+noise(ripple*2.6)));
        float lid=1.-smoothstep(.06,.473,h);
        brightness=.049+.496*shine+.102*lid;
        brightness+=channel*(.46+.19*trace)*smoothstep(.0,.23,h);
        brightness+=.21*(1.-smoothstep(.0,.11,radial))*smoothstep(.43,.91,h);
        brightness+=.463*glowRing+lace*.94+.18*dots;
        glow=mix(light,vec3(.769,.902,1.),.27*shine+.39*lace+.26*channel);
    }else if(part==1){
        float thread=abs(sin(10.*h+6.28*chart.x+.47*chart.y-.51*t));
        brightness=(.055+.29*shine+.15*thread)*(1.-.74*h);
        glow=mix(light,vec3(.66,.929,.998),thread*.38);
    }else{
        float spark=sin(22.*h-t*1.66+chart.y);
        brightness=(.18+.42*spark*spark)*(1.-.84*h);
    }
    frag=vec4(glow*intensity*brightness,0.);
}
