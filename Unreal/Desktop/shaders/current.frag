#version 330
in vec2 U;
out vec4 frag;
uniform float seconds;
uniform vec3 vantage,lamp;
uniform int pass;
uniform float pulse;
#include "brine.glsl"

float motes(vec2 uv,float rate,float size){
    vec2 cell=uv*vec2(rate,rate*.5625);
    float r=random(floor(cell));
    vec2 p=fract(cell)-.23-.52*vec2(r,fract(47.*r+.13));
    float falloff=max(.003,size*(.34+.66*fract(r*7.2)));
    return smoothstep(.44,.97,r)*falloff*falloff/(falloff*falloff+dot(p,p));
}
void main(){
    vec2 uv=U;
    float t=seconds;
    vec2 q=uv+vantage.xy*vec2(.065,.056);
    vec2 pt=q*vec2(1.78,1.);
    if(pass==1){
        float dust=motes(q+vec2(.012,-.037)*t,43.,.049)*.958+
                   motes(q-vec2(.007,.017)*t,97.,.039)*.397+
                   motes(q+vec2(.016,-.014)*t,22.,.078)*.197;
        float edge=1.-smoothstep(.11,.58,length((q-vec2(.64,.71))*vec2(1.25,1.)));
        vec3 glitter=mix(vec3(.166,.82,.984),lamp,smoothstep(.37,.96,q.y))*(.62+edge);
        frag=vec4(glitter*dust*.21+edge*vec3(.0,.009,.011),0.);
        return;
    }
    float d=max(.016,1.069-q.y);
    float a=(pt.x-1.172)/(d+.134);
    float beam=noise(vec2(a*22.4,.216*t))*.62+
               noise(vec2(a*52.+t*.48,t*.315))*.21+
               noise(vec2(a*6.1+t*.28,t*.096))*.44;
    float pockets=.4+.6*noise(vec2(q.x*8.,q.y+t*.24));
    float column=pow(max(0.,beam),4.9)*exp(-abs(a)*1.27)*pockets;
    float focus=exp(-abs(pt.x-1.162)*(1.912+q.y*1.8));
    float depth=smoothstep(-.38,1.24,q.y);
    vec3 col=mix(vec3(.003,.009,.037),vec3(.0,.14,.19),depth*depth);
    col+=vec3(.004,.093,.226)*depth*depth*(1.27+focus);
    float lobe=1./(.11+length(vec2(pt.x-1.15,(q.y-1.13)*1.21)));
    col+=vec3(.007,.063,.095)*lobe*depth*focus;
    col+=vec3(.017,.293,.429)*(.329+depth)*column;
    vec2 under=vec2((pt.x-1.16)*1.2,.45)/(.121+d);
    under+=.077*sin(under.yx*4.1-.39*t)+.07*sin(under*9.2+t*.27);
    float net=streaks(under*3.1+vec2(.22,-.18)*t,t);
    float waves=noise(under*17.+t*.43);
    float foam=net*(.527+.73*waves);
    float skin=1.-smoothstep(.065,.403+.039*waves,d);
    vec3 surface=mix(vec3(.016,.153,.393),lamp,foam*(.04+.43*focus));
    col=mix(col,surface,.784*skin);
    col+=lamp*(.133+.563*foam)*exp(-sqrt(abs(pt.x-1.15))*.92-d*8.2)*lobe*.66;
    col+=lamp*(.014+foam*.14)*pow(max(0.,depth),7.)*focus;
    // Suspended silt and distant columns of tiny bubbles.
    float grain=noise(pt*vec2(2.,3.)+vec2(.07,.013)*t);
    col*=.867+.214*grain;
    col+=vec3(.081,.348,.517)*(motes(q+vec2(.014,-.015)*t,23.,.046)+
         motes(q+vec2(.005,-.011)*t,88.,.032)*.732);
    // A packet of sound travels out from the screen's listening port.
    vec2 w=(uv-vec2(.18,.186))*vec2(1.78,1.);
    float sonar=abs(length(w)-pulse*1.83);
    col+=lamp*(1.-smoothstep(.001,.024,sonar))*(1.-smoothstep(.02,.99,pulse))*.42;
    col*=.42+.58*smoothstep(.0,.351,min(uv.x,1.-uv.x)+.12);
    frag=vec4(col,1.);
}
