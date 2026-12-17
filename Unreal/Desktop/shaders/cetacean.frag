#version 330
in vec3 P,N,source;
in vec2 U;
flat in int part;
out vec4 frag;
uniform float seconds;
uniform int juvenile;
uniform vec3 lamp;
uniform int ocean;
uniform vec3 eye;
#include "brine.glsl"

void main(){
    vec3 n=normalize(N);
    vec3 v=normalize((ocean!=0?eye:vec3(0.,22.,0.))-P);
    vec3 l=normalize((ocean!=0?vec3(4.8,-11.,23.):vec3(4.8,1.25,7.1))-P);
    vec3 h=normalize(l+v);
    float rim=1.-clamp(dot(n,v),0.,1.);
    float sun=max(0.,dot(n,l));
    float s=6.45-source.x;
    vec2 chart=vec2(s,2.*cos(U.y)+1.73*source.z+.49*abs(source.y));
    vec2 p=chart*vec2(1.45,2.54);
    float bloom=noise(p)+.39*noise(p*3.73)+.213*noise(p*9.18);
    float speck=noise(54.*chart);
    float silver=smoothstep(.64,1.136,bloom);
    float rough=.88+.21*speck;
    vec3 deep=vec3(.029,.071,.123);
    vec3 ivory=vec3(.754,.947,.996);
    vec3 hide=mix(deep,vec3(.139,.251,.291),silver*.47);
    float lightStripe=0.;
    if(part==0){
        float d=cos(U.y);
        float jaw=d-.061-.038*sin(s*1.39);
        float ridge=sin(U.y*48.);
        float pleat=(1.-smoothstep(6.4,7.78,s))*smoothstep(.0,.247,-d);
        float throat=(1.-smoothstep(-.676,-.521,d+.048*sin(5.7*s)+.19*(bloom-.83)))*
                     (1.-smoothstep(7.15,9.412,s));
        float spot=smoothstep(1.176,1.313,bloom)*smoothstep(.2,.68,abs(source.y));
        float pigment=max(throat,spot*.99);
        hide=mix(hide,ivory,pigment*.98);
        hide*=1.-pleat*.52*smoothstep(.34,.91,ridge);
        hide*=1.-(1.-smoothstep(.003,.035,abs(jaw)))*(1.-smoothstep(3.67,4.12,s))*.94;
        float fleck=smoothstep(.83,.91,speck)*smoothstep(.376,.91,bloom);
        float freckle=1.-smoothstep(1.2,4.31,s);
        lightStripe=freckle*fleck;
        hide+=ivory*(.54*lightStripe+.023*fleck);
    }else if(part==1){
        float edge=1.-smoothstep(-1.,-.71,cos(U.y)+.17*(bloom-.58));
        float pale=smoothstep(.34,.82,-sin(U.y)+.47*(bloom-.6));
        hide=mix(hide,ivory,max(edge,pale)*.77);
    }else if(part==2){
        float pale=smoothstep(.085,.29,U.x+.114*bloom-.12);
        float trailing=.36+.64*smoothstep(-.65,.08,cos(U.y)+.86*bloom);
        hide=mix(hide,ivory,pale*trailing);
        lightStripe=pale*.28;
    }else if(part==3){
        hide*=.74;
    }else if(part==5){
        float pupil=dot(v,n);
        hide=mix(vec3(.412,.211,.05),vec3(.003,.008,.014),smoothstep(.52,.79,pupil));
    }else if(part==6){
        hide=mix(vec3(.118,.223,.295),ivory,smoothstep(.81,1.26,bloom));
    }else if(part==7) hide=vec3(.003,.012,.022);

    float caustic=streaks(P.xy+.52*P.zx,seconds);
    float coat=(.029+pow(rim,3.)*.52)*(.68+speck*.64);
    float highlight=pow(max(0.,dot(n,h)),31.);
    float crest=max(0.,dot(n,normalize(vec3(.34,-.85,.664))));
    float fill=max(0.,dot(n,vec3(-.068,.461,-.883)));
    vec3 lampLight=mix(vec3(1.83,2.74,2.81),lamp,.53);
    vec3 light=vec3(.079,.239,.328)+vec3(.136,.37,.49)*fill;
    light+=lampLight*(sun*.68+caustic*(.105+sun*.631));
    vec3 col=hide*rough*light;
    col+=lampLight*(.27*highlight+coat*(.115+sun*.61+caustic*.59));
    col+=vec3(.26,.88,1.)*pow(crest,2.4)*1.32;
    col+=vec3(.184,.64,.86)*pow(rim,2.42)*(.48+1.34*sun);
    if(part==5)col+=lampLight*pow(max(0.,dot(n,h)),57.)*1.99;
    if(juvenile!=0)col+=vec3(.33,.767,.95)*(.11+.74*pow(rim,2.13));
    float fade=clamp(.104-.019*P.y,.028,.31);
    if(ocean!=0){
        float path=length(P-eye);
        vec3 transmit=exp(-path*vec3(.067,.029,.021));
        vec3 mist=mix(vec3(.011,.192,.321),vec3(.024,.37,.492),smoothstep(-.28,.71,-v.z));
        col=col*transmit*.49+mist*(1.-transmit)*.29;
    }else col=mix(col,vec3(.023,.291,.464),fade);
    frag=vec4(col,1.);
}
