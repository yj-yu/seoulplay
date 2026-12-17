#version 330
in vec2 U;
uniform vec3 eye,front,across,above,light;
uniform float seconds;
out vec4 frag;
#include "brine.glsl"

// Local coordinates are metres. Reconstruct the path beneath the
// surface at 22 m. Rays through the oculus continue over the listener.
float marineSnow(vec3 p, vec3 d, float scale, float t){
    // Sample on a sphere in the dominant-axis plane. Only the two
    // brighter shells survive in the far underwater haze.
    vec3 k=abs(d);
    vec2 cell=k.z>=max(k.x,k.y)?p.xy:(k.x>k.y?p.zy:p.xz);
    cell*=scale;
    vec2 id=floor(cell);
    float r=random(id);
    vec2 gap=fract(cell)-vec2(.19+.62*r,.15+.69*fract(r*53.));
    float focus=.00041+.00095*fract(r*11.);
    return smoothstep(.77,.97,r)*focus/(focus+dot(gap,gap))*(.79+.21*cos(4.*t+39.*r));
}
void main(){
    float t=seconds;
    vec3 d=normalize(front+(2.*U.x-1.)*across+(2.*U.y-1.)*above);
    vec3 lamp=vec3(4.91,-20.82,22.);
    vec3 sun=normalize(lamp-eye);
    vec3 axis=normalize(vec3(.161,-.502,1.));
    float g=max(.0,dot(sun,d));
    float heat=pow(g,16.);
    float sky=smoothstep(-.41,1.12,d.z);
    vec3 color=mix(vec3(.00061,.0019,.0091),vec3(.002,.089,.166),sky*sky);
    color+=vec3(.0,.012,.064)*smoothstep(-.027,.339,d.z);
    color+=vec3(.002,.146,.199)*heat;
    vec3 direct=light*vec3(.124,.323,.36);
    color+=direct*(.16*pow(g,128.)+1.6*pow(g,760.));
    // Project intersecting bands of the displaced wave field through
    // the water along a common light vector. Integrate ten depth slices.
    float rays=0.;
    for(int k=0;k<10;k++){
        float depth=2.+2.21*float(k);
        vec3 p=eye+d*depth;
        vec2 q=p.xy+(22.-p.z)*(axis.xy/axis.z);
        vec2 delta=q-lamp.xy;
        float a=dot(delta,vec2(.952,.306));
        float b=dot(delta,vec2(-.306,.952));
        vec2 m=vec2(a*.62+.076*b,b*.153);
        float ripple=noise(m+vec2(.22,-.11)*t)+.43*noise(m*3.48+vec2(-.32,.19)*t);
        float window=1./(1.+.035*dot(delta,delta));
        rays+=smoothstep(.72,1.41,ripple)*window*(1.-smoothstep(19.,22.,p.z));
    }
    color+=direct*(.018+.081*g)*rays;
    vec2 band=d.xy/max(.31,d.z+.47);
    float arc=(band.x-.154)/(.16+abs(.819-d.z));
    float shaft=noise(vec2(arc*14.,t*.19))+.43*noise(vec2(arc*42.,t*.29));
    color+=direct*.16*pow(max(.0,shaft*.79),5.)*(1.-smoothstep(.0,.98,abs(arc)*.28))*pow(g,5.);
    if(d.z>.05){
        float l=(22.-eye.z)/max(d.z,.05);
        vec2 p=eye.xy+d.xy*l;
        float r=length(p-lamp.xy);
        float taper=1.-smoothstep(19.,56.,l);
        vec2 q=p*.418+vec2(.227,-.132)*t;
        q+=.215*sin(q.yx*1.713+.19*t)+.13*sin(q*.84-.23*t);
        float broad=noise(q*.71+.13*t)+.49*noise(q*1.91-.39*t);
        float foam=streaks(q*1.2,t)*(.473+.75*noise(q*4.37+.16*t));
        float net=streaks(q*.52+t*.035,t);

        float skyWindow=smoothstep(.64,.77,d.z+.072*(broad-.79)+.026*net);
        float glint=1./(1.+r*.57);
        vec3 sheet=vec3(.001,.042,.139)*(.53+.37*broad)
                  +direct*(.02+.14*glint+.036*skyWindow)*(broad*.52+.4);
        sheet+=direct*(.065*foam+.134*net)*(.37+.7*skyWindow+3.76*glint);
        color=mix(color,sheet+color*(.51+.38*heat),.83*taper);
        color+=direct*(.93*foam+.73*net)*glint*heat;
    }
    float s=0.;
    for(int k=0;k<3;k++){
        float depth=7.33+4.71*float(k);
        vec3 q=eye+d*depth+vec3(.067,-.044,-.14)*t*(.7+.31*float(k));
        s+=marineSnow(q,d,1.89+.89*float(k),t);
    }
    color+=s*direct*(.031+.083*g);
    // Conceal the join under the balcony and graduate the deeper floor.
    color*=.35+.65*smoothstep(-.38,.06,d.z);
    frag=vec4(color,1.);
}
