#version 330
uniform vec3 eye,hit,activeNotes,viewport,stepPoint;
uniform float seconds;
uniform sampler2D mirrorImage,lettering;
in vec3 P,Color;
in vec2 T;
flat in int material,track;
out vec4 frag;
#include "brine.glsl"
const float tau=6.283185307;
const vec3 amber=vec3(1.,.532,.216);
const vec3 glass=vec3(.17,.83,.91);
const vec3 green=vec3(.08,1.,.62);
const vec3 tones[3]=vec3[3](vec3(1.,.32,.147),vec3(.141,.92,1.),vec3(1.,.782,.32));
const vec2 decks[3]=vec2[3](vec2(-4.39,.19),vec2(.0,-4.43),vec2(4.39,.19));
float line(float d,float width,float grad){
    return 1.-smoothstep(max(.0,width-grad),width+grad,abs(d));
}
float halo(float r,float w){
    r/=w;
    return 1./(1.+r*r);
}
// Dense stone, scores inlaid at the joints, dots and notches machined
// into a recording disc in the centre of the room.
vec3 floorFinish(vec3 v,float caustic){
    float time=seconds;
    float radius=length(P.xy);
    if(radius>6.385)discard;
    float grad=clamp(length(fwidth(P.xy))*.51,.00034,.061);
    float a=atan(P.x,-P.y)/tau;

    vec2 grid=P.xy*vec2(.968,1.42);
    grid.x+=.5*floor(grid.y);
    vec2 q=fract(grid);
    vec2 gap=min(q,1.-q);
    float border=min(gap.x,gap.y);
    float seam=line(border,.0037,grad);
    float grain=.68*noise(71.*P.xy)+.32*noise(173.*P.xy);
    float rustic=noise(P.xy*2.12);
    float veins=noise(vec2(P.x*7.+P.y*1.6,P.y*1.97)+rustic*1.94);
    float minerals=smoothstep(.81,.95,grain);
    vec3 stone=mix(vec3(.021,.03,.037),vec3(.053,.069,.075),random(floor(grid)))*(.76+.35*grain+.25*veins);
    stone*=.49+.51*smoothstep(.0,.016+grad,border);
    stone+=vec3(.25,.21,.16)*minerals*.35;
    vec3 base=stone*(.46+.914*caustic)*vec3(.35,.967,1.15);
    float grazing=1.-clamp(v.z,0.,1.);
    float fresnel=.173+.364*pow(grazing,2.3);
    vec2 uv=gl_FragCoord.xy/viewport.xy;
    vec2 warp=vec2(noise(P.xy*2.41+.214),noise(P.xy*2.4+2.54))-.5;
    warp+=.15*(vec2(grain,veins)-.5);
    float mip=.45+1.46*rustic+grain*.57+.56*grazing;
    vec3 mirror=textureLod(mirrorImage,clamp(uv+.006*warp,vec2(.001),vec2(.999)),mip).rgb;
    float shadow=1.;
    vec3 glow=vec3(.0);
    float bands=line(radius-5.99,.022,grad)+line(radius-5.84,.007,grad);
    for(int i=0;i<3;i++){
        float d=distance(P.xy,decks[i]);
        shadow*=.23+.77*smoothstep(.4,1.,d);
        float live=activeNotes[i]*(.49+.91*hit[i]);
        vec3 ink=mix(amber*.29,tones[i],activeNotes[i]);
        glow+=ink*halo(d-.576,.156)*(.13+.19*live);
        vec2 dir=normalize(decks[i]);
        float along=dot(dir,P.xy),side=dot(vec2(-dir.y,dir.x),P.xy);
        float gate=step(1.61,along)*(1.-step(3.7,along));
        float wav=side-.082*sin(along*17.-time*4.+float(i))*(.2+live);
        glow+=ink*gate*(line(wav,.008,grad)*(.23+.63*live)+halo(side,.094)*.064);
        bands+=gate*line(abs(side)-.138,.0048,grad);
        float turn=fract(a+1.5-float(i)/3.);
        float r=1.16+.148*float(i);
        float on=step(.11,fract(turn*71.));
        glow+=ink*(line(radius-r,.012,grad)*on+halo(radius-r,.036)*.32)*(.22+live);
        bands+=line(radius-(r-.035),.006,grad);
    }
    float rim=abs(radius-1.602);
    float beats=abs(fract(a*96.+.5)-.5);
    bands+=line(radius-.94,.009,grad)+line(rim,.014,grad)+
           line(beats,.1,grad*7.)*step(1.627,radius)*(1.-step(1.69,radius));
    float disc=1.-smoothstep(1.607,1.617,radius);
    float grooves=sin(radius*314.159)*.5+.5;
    vec3 pad=vec3(.028,.049,.061)*(.69+.19*grooves+.29*grain);
    base=mix(base,pad,disc);
    seam*=1.-disc;
    fresnel*=1.-.61*seam;
    glow+=amber*(.094+.051*grain)*halo(radius-6.07,.167);
    // A three-crest insignia shared with the sign over the lift.
    float notch=P.y-.072*sin(P.x*9.-.61*time);
    float edge=1.-smoothstep(.44,.706,abs(P.x));
    float crest=min(abs(notch),abs(abs(notch)-.17));
    glow+=glass*edge*(line(crest,.016,grad)+halo(crest,.054)*.17)*.82;
    float touch=length(P.xy-stepPoint.xy)-stepPoint.z*2.01;
    glow+=green*(1.-smoothstep(.0,2.3,stepPoint.z))*(halo(touch,.084)*.45+line(touch,.021,grad));
    base=(base+mirror*fresnel)*(1.-.36*seam);
    base=mix(base,amber*(.28+.23*grain+.36*caustic)+.11*mirror,clamp(bands,.0,1.));
    return base*shadow+glow;
}
void main(){
    vec3 v=normalize(eye-P);
    vec3 n=normalize(cross(dFdx(P),dFdy(P)));
    if(dot(v,n)<0.)n=-n;
    float t=seconds;
    float d=length(P-eye);
    float rain=streaks(P.xy*.97+P.z*vec2(.18,-.42),t*.812);
    if(material==0){
        frag=vec4(floorFinish(v,rain),1.);
        return;
    }
    float rim=1.-max(.0,dot(n,v));
    float trace=noise(P.xy*26.+P.zy*54.);
    bool metal=material==1||material==2||material==12;
    bool timber=material==3;
    vec3 albedo=pow(Color,vec3(2.18));
    float grain=noise(vec2(106.*(P.x+P.y),P.z*4.)+.18*trace);
    if(timber)albedo*=.58+.87*grain;
    vec3 key=normalize(vec3(3.31,-10.9,20.)-P);
    vec3 fill=normalize(vec3(-3.87,4.91,5.)-P);
    float direct=max(0.,dot(n,key));
    float bounce=max(0.,dot(n,fill));
    float spec=pow(max(0.,dot(normalize(v+key),n)),metal?68.:34.);
    float reflection=pow(max(0.,dot(normalize(v+fill),n)),metal?28.:16.);
    vec3 ray=reflect(-v,n);
    float belt=halo(ray.z-.48,.186);

    vec3 wash=vec3(.059,.25,.39)*(.58+.57*max(.0,n.z));
    wash+=vec3(.212,.754,1.)*(.26+rain*.91)*direct;
    float lamp=halo(P.z-.99,.53)+.88*halo(P.z-.33,.22)+.99*halo(P.z-6.16,.411);
    wash+=amber*(.084+.42*lamp+.18*bounce+.028*P.z);
    vec3 color=albedo*(.83+.21*trace)*wash;
    // Ceiling sky and warm handrail reflected in the brushed edge of
    // the brass. Strands are thin enough to use an analytic area light.
    if(metal){
        vec3 glint=albedo*.529+.077;
        color+=glint*(glass*(.023+.26*pow(rim,3.5)+.113*belt)+amber*(.042+.124*lamp));
        color+=glint*(vec3(.51,.87,1.)*spec*2.71+amber*reflection*1.49);
        color+=albedo*halo(n.z-.56,.109)*.45;
    }else color+=vec3(.28,.543,.62)*spec*.36;
    if(material==4||material==5||material==10){
        color=albedo*(material==4?1.53:material==5?.642:1.21);
    }else if(material==8){
        vec2 pos=P.xy-decks[track];
        float cell=length(fract(pos*66.)-.5);
        color*=.26+.95*smoothstep(.218,.316,cell);
        float path=length(pos)+.021*sin(5.*atan(pos.y,pos.x)+t*2.);
        color+=tones[track]*(.032+.489*activeNotes[track])*(.52+hit[track])*halo(path-.22,.031);
    }else if(material==11){
        color=mix(tones[track]*.24,tones[track]*(1.0+hit[track]*1.6),activeNotes[track]);
    }else if(material==12){
        vec3 glow=tones[track]*(.43+hit[track]*1.6)*activeNotes[track];
        color+=glow*smoothstep(.97,1.29,P.z);
    }else if(material==13){
        vec2 uv=(vec2(1029.5,1669.5)+T*vec2(501.,117.))/2048.;
        vec3 ink=texture(lettering,uv).rgb;
        color=ink*ink*1.44;
    }
    color*=.57+.43*smoothstep(.0,.275,P.z);
    if(material!=4&&material!=5&&material!=10&&material!=11&&material!=13)color*=.40;
    if(material==1||material==2) color+=vec3(.18,.34,.54)*halo(ray.z-.622,.072)*.16;
    color=mix(color,vec3(.031,.18,.213),.038*smoothstep(3.,17.,d));
    frag=vec4(color,1.);
}
