in vec3 P,N,C;
in vec2 U;
flat in int code;
uniform int photo,policy,selected,garden;
uniform sampler2D portraits;
out vec4 frag;

float bulb(vec3 n,vec3 position){
    vec3 l=position-P;
    return (.13+max(0.,dot(n,normalize(l))))/(.32+dot(l,l));
}
float edge(vec2 uv){
    vec2 p=abs(uv-.5);
    return max(p.x,p.y);
}
vec3 printOnWall(){
    if(photo>=0){
        vec2 origin=vec2(photo%5,photo/5);
        return texture(portraits,(origin+clamp(U,.002,.998))/vec2(5.,6.)).rgb;
    }
    // A screen print of the moon above overlapping ridgelines.
    vec3 c=mix(vec3(.96,.62,.36),vec3(.08,.22,.31),U.y);
    if(length((U-vec2(.63,.67))*vec2(1.5,1.))<.176)c=vec3(1.,.85,.58);
    for(int i=0;i<4;++i){
        float t=float(i);
        float x=U.x*5.+t*13.;
        if(U.y<.47-.105*t+.09*sin(x)+.16*noise(vec2(x*2.,t)))
            c=mix(vec3(.56,.40,.33),vec3(.04,.12,.17),t/3.);
    }
    return c;
}
// Ambient light from the skyline, a repeating roof shadow and warm work lamps.
vec3 greenhouse(vec3 n,vec3 v){
    vec3 c=C;
    vec2 grain=abs(n.x)>.7?P.yz:abs(n.z)>.7?P.xy:P.xz;
    if(code==1)c*=.77+.34*noise(grain*vec2(2.,74.)+noise(grain*4.)*2.);
    if(code==10)c*=.87+.13*noise(P.xy*42.)+.04*noise(P.xy*250.);
    if(code==2)return pow(c,vec3(2.2))*4.;
    if(code==13){
        float x=P.x-round(P.x/2.62)*2.62;
        return (x+.345)/.077<float(policy)?vec3(.06,1.23,1.08):vec3(.022,.048,.043);
    }
    vec3 base=pow(c,vec3(2.2));
    bool leaves=code==11;
    // The room uses local north-positive coordinates.
    vec3 toSun=normalize(sun*vec3(1.,-1.,1.));
    vec2 q=P.xy+(3.48-P.z)*toSun.xy/max(.28,toSun.z);
    vec2 ribs=abs(fract(q/vec2(1.21,1.876)+vec2(.5,0.))-.5);
    float shadow=.4+.6*smoothstep(.017,.049,min(ribs.x,ribs.y));
    vec2 bed=vec2(P.x-2.62*clamp(round(P.x/2.62),-1.,1.),P.y-.12);
    float ao=1.;
    if(P.z<.05){
        float d=length(max(abs(bed)-.69,vec2(0.)));
        ao*=.31+.69*smoothstep(0.,.53,d);
        ao*=.5+.5*smoothstep(0.,.52,3.76-abs(P.x));
        ao*=.46+.54*smoothstep(0.,.46,length(max(abs(P.xy-vec2(0.,3.79))-vec2(1.54,.56),vec2(0.))));
        vec2 trail=bed+toSun.xy*.67;
        shadow*=.22+.78*smoothstep(.01,.35,length(max(abs(trail)-.66,vec2(0.))));
    }
    vec3 skyLight=weather==3?vec3(.15,.22,.35):weather==1?vec3(.48,.38,.37):vec3(.48,.59,.68);
    vec3 key=weather==0?vec3(1.24,1.13,.92):weather==1?vec3(1.66,.67,.24):vec3(.16,.18,.21);
    float incidence=dot(toSun,n);
    float diffuse=leaves?.35+.71*abs(incidence):max(0.,incidence);
    float lampY=clamp(round((P.y+4.69)/1.876),0.,5.)*1.876-4.69;
    float lamps=bulb(n,vec3(sign(P.x)*2.88,lampY,2.31))+.45*bulb(n,vec3(0.,3.8,2.3));
    float fill=weather==3?1.65:weather==1?.88:.31;
    vec3 color=base*ao*(skyLight*(.71+.29*n.z)+key*diffuse*shadow+vec3(1.,.63,.34)*(lamps+.13)*fill);
    if(leaves)color+=base*(.19+.33*pow(1.-abs(dot(n,v)),2.));
    if(code==12)color+=vec3(.25,.18,.12)*pow(max(0.,dot(reflect(-toSun,n),v)),20.);
    return color;
}
void main(){
    vec3 v=normalize(eye-P),n=normalize(N);
    if(dot(v,n)<0.)n=-n;
    if(garden!=0){frag=vec4(greenhouse(n,v),1.);return;}
    vec3 c=C;
    if(code==6)c=policy==0?vec3(.1,.52,.60):policy==1?vec3(.92,.38,.16):vec3(.94,.72,.33);
    if(code==5)c=printOnWall();
    if(code>=7){
        vec2 q=vec2(U.x+float(code-7),U.y);
        c=vec3(.11,.34,.36);
        if(length((q-vec2(1.5,.63))*vec2(.5,1.))<.2)c=vec3(1.,.63,.24);
        if(q.y<.36+.17*sin(q.x*3.))c=vec3(.78,.59,.38);
        if(q.y<.25+.10*sin(3.+q.x*3.))c=vec3(.45,.2,.15);
        if(q.y<.12+.07*sin(q.x*4.))c=vec3(.07,.15,.18);
    }
    vec2 grain=abs(n.x)>.7?P.yz:abs(n.z)>.7?P.xy:P.xz;
    if(code==1){
        float f=noise(grain*vec2(2.,63.)+noise(grain*3.)*3.);
        c*=.82+.24*f+.05*sin(620.*grain.y+f*7.);
    }
    if(code==4 && n.z>.5){
        vec2 q=abs(U-.5);
        float d=abs(fract((U.x+U.y)*12.)-.5)+abs(fract((U.x-U.y)*12.)-.5);
        if(abs(edge(U)-.45)<.011 || abs(edge(U)-.40)<.004 || (d<.14 && edge(U)<.39))
            c=vec3(.94,.70,.44);
    }
    if(code==3 || code==4)c*=.94+.06*sin(grain.x*270.)*sin(grain.y*355.);
    vec3 base=pow(c,vec3(2.2));
    float lamp=bulb(n,vec3(-2.64,-.65,1.11))*.48+bulb(n,vec3(-1.86,1.07,1.98))*1.6
              +bulb(n,vec3(2.22,2.06,1.74))*1.5;
    float border=min(3.-abs(P.x),3.-abs(P.y));
    float ao=.57+.43*smoothstep(0.,.45,min(border+.5*(1.-abs(n.z)),P.z+.5*abs(n.z)));
    if(P.z<.04){
        ao*=.42+.58*smoothstep(0.,.4,length(max(abs(P.xy-vec2(-2.07,1.04))-vec2(.90,1.21),0.)));
        ao*=.61+.39*smoothstep(0.,.56,length(max(abs(P.xy-vec2(1.65,2.42))-vec2(1.2,.46),0.)));
    }
    float windowLight=(.25+max(0.,dot(n,normalize(vec3(-.42,.85,.55)))))*smoothstep(-3.,3.,P.y);
    vec3 skyTint=weather==1?vec3(1.55,.62,.24):weather==0?vec3(1.,1.16,1.28):
                 weather==2?vec3(.4,.55,.74):vec3(.08,.15,.38);
    vec2 pane=P.xy+vec2(-.65,1.)*(2.7-P.z);
    if((weather==0 || weather==1) && pane.y>3. && abs(pane.x)<3. && abs(abs(pane.x)-1.12)>.06)
        windowLight+=.9*max(n.z,0.);
    vec3 color=base*(vec3(.28,.26,.23)+lamp*vec3(1.,.57,.27)+windowLight*skyTint)*ao;
    if(code==5)color=base*.89;
    if(code==2)color=base*3.;
    if(selected>=0 && abs(P.x-(.98+.68*float(selected)))<.1 &&
       abs(P.y-2.042)<.002 && abs(P.z-.836)<.019)color=vec3(2.,1.5,.7);
    frag=vec4(color,1.);
}
