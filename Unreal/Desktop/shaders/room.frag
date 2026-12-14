in vec3 P,N,C;
in vec2 U;
flat in int code;
uniform int photo,policy,selected,garden;
uniform sampler2D portraits;
out vec4 frag;
uniform int gallery,hung;
uniform int train,station;
uniform sampler2D railMap;

// Intersect the view ray with several parallel bands beyond the glass.
// Nearer piers pass faster than the apartment blocks and the distant ridge.
vec3 river(vec3 ray){
    float inv=1./max(.025,abs(ray.x));
    float run=mod(time,1200.)*13.+float(station)*113.;
    float y=eye.y+run+ray.y*inv*830.;
    float h=ray.z*inv;
    float ridge=.032+.088*noise(vec2(y*.0037,3.))+.021*noise(vec2(y*.023,1.));
    vec3 horizon=haze();
    vec3 c=mix(horizon,sky(ray),smoothstep(.0,.37,h));
    if(h<ridge)c=horizon*vec3(.38,.52,.61);
    for(int i=0;i<3;++i){
        float far=430.-float(i)*144.;
        vec2 p=vec2(eye.y+run,eye.z+16.)+ray.yz*inv*far;
        float block=floor(p.x/29.);
        float r=hash(vec2(block,float(i)));
        float cap=8.+r*r*(98.-float(i)*32.);
        if(p.y>0.&&p.y<cap&&fract(p.x/29.)<.85){
            vec2 grid=p/vec2(3.34,3.01);
            float glint=hash(floor(grid));
            vec3 paint=weather==3?vec3(.023,.035,.06):vec3(.12,.18,.22)+.31*r;
            if(fract(p.x/29.)<.17)paint*=.53;
            if(fract(grid.x)>.3&&fract(grid.y)>.37){
                paint*=.41;
                if(glint>.67&&(weather==3||weather==1))paint=vec3(1.,.59,.27)*glint;
            }
            c=mix(paint,horizon,.00124*far);
        }
    }
    if(h<-.073){
        float wave=noise(vec2(y*.04,h*161.));
        c=mix(horizon,vec3(.06,.21,.29),.49)*vec3(.22,.39,.59)*(.69+wave*.45);
        c+=vec3(.58,.37,.23)*smoothstep(.77,.98,wave)*.35;
    }
    vec2 rail=eye.yz+ray.yz*inv*3.8;
    if(abs(rail.y-.89)<.06||abs(rail.y-.63)<.024||fract((rail.x+run)/15.)<.027)c=vec3(.12,.16,.18);
    float reflection=pow(1.-abs(ray.x),3.);
    c=mix(c,vec3(.16,.29,.3),.1+.53*reflection);
    if(abs(.48-h)<.036)c+=vec3(.29,.29,.22);
    if(weather==2)c+=.21*smoothstep(.77,.92,noise(P.yz*vec2(139.,48.)+time*vec2(0.,.93)));
    return c;
}
vec3 cabin(vec3 n,vec3 v){
    if(code==23)return river(-v);
    if(code==24)return 1.66*pow(texture(railMap,vec2(U.x,(float(station)+1.-U.y)/25.)).rgb,vec3(2.2));
    if(code==2)return pow(C,vec3(2.2))*2.9;
    vec3 base=pow(C,vec3(2.2));
    float ao=.62+.38*smoothstep(.0,.54,P.z);
    // Cooler shadows on the lower panels, a warm pool below each strip light.
    float height=clamp(P.z*.41,0.,1.);
    vec3 lightTone=mix(vec3(.55,.67,.8),vec3(1.,.95,.88),height);
    if(weather==1)lightTone+=vec3(.33,.097,.02)*smoothstep(.65,1.52,P.z);
    if(weather==3)lightTone*=vec3(.57,.66,.73);
    vec3 result=base*(vec3(.56,.66,.71)+max(0.,n.z)*.34+.19*abs(n.x));
    if(code==20){
        ao*=.47+.53*smoothstep(.0,.49,.95-abs(P.x));
        ao*=1.-.56*exp(-dot(P.xy-vec2(.77,0.),P.xy-vec2(.77,0.))*7.);
        result*=.91+.14*noise(P.xy*124.);
        float lamps=abs(abs(P.x-v.x/max(.15,v.z)*2.36)-.83);
        result+=.109*(1.-smoothstep(.082,.32,lamps));
        if(fract(P.y*.5)<.002)result*=.52;
    }
    if(code==21)result+=.57*pow(max(0.,reflect(-v,n).z),7.)+.095*sin(P.x*59.+P.y*9.);
    if(code==22){
        float stitch=abs(fract((abs(P.y)-.945)/.59)-.5);
        result*=.91+.25*noise(P.xy*118.+P.z*81.);
        result*=.96-.44*smoothstep(.37,.49,stitch);
        result*=.67+.33*smoothstep(.0,.07,abs(P.z-.515)+abs(abs(P.x)-1.34));
    }
    if(code==25)return base*(.78+.62*sin(P.y*1.2-time*4.));
    if(abs(n.x)>.5)result+=.07*vec3(.72,.88,1.);
    return max(vec3(0.),result*ao*lightTone);
}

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
// Fixed riverbank panorama. The farther bank and the cable bridge have
// different depths, so their alignment changes as the visitor walks past.
vec3 embankment(vec3 ray){
    float inv=1./max(.025,abs(ray.x)), slope=ray.z*inv;
    float side=sign(ray.x), altitude=eye.z+11.;
    vec2 atBank=vec2(eye.y+side*347.,altitude)+ray.yz*inv*425.;
    vec2 atBridge=vec2(eye.y-41.,altitude)+ray.yz*inv*158.;
    float night=weather==3?1.:0.;
    float dusk=weather==1?1.:0.;
    vec3 air=haze();
    vec3 c=mix(air,sky(ray),smoothstep(.0,.39,slope));
    if(atBank.y>=0.){
        float ridge=48.+66.*noise(vec2(atBank.x*.0026,3.))+18.*noise(vec2(atBank.x*.022,1.));
        if(atBank.y<ridge)c=air*vec3(.37,.47,.56);
        for(int i=0;i<3;i++){
            float layer=float(i), depth=780.-layer*168.;
            vec2 p=vec2(eye.y+side*347.,altitude)+ray.yz*inv*depth;
            float street=p.x/(52.-layer*7.)+layer*4.17;
            float block=floor(street), x=fract(street);
            float r=hash(vec2(block,layer)), style=hash(vec2(5.+layer,block+17.));
            float roof=17.+r*r*(186.-layer*61.);
            if(x>.78 || p.y>roof+(abs(x-.37)<.18?3.:0.))continue;
            vec2 grid=p/vec2(2.72,3.25);
            vec2 window=fract(grid);
            vec3 face=mix(vec3(.24,.25,.242),vec3(.046,.097,.119),style);
            if(window.x>.27 && window.y>.36){
                face*=.47;
                float lamp=hash(floor(grid));
                if(lamp>.62 && (night+dusk)>.5)face=vec3(1.,.46,.16)*lamp*lamp;
            }
            if(x<.17)face*=.46;
            if(x>.72 && x<.735)face+=vec3(.19,.145,.105);
            c=mix(face*(1.-night*.72),air,.1+.17*(2.-layer));
        }
        float leaves=noise(vec2(atBank.x*.09,4.))*.8+noise(atBank*.53)*.2;
        if(atBank.y<5.+leaves*12.)c=mix(vec3(.015,.036,.022),vec3(.087,.123,.052),leaves)*(1.-.77*night);
        if(atBank.y<3.)c=vec3(.064,.072,.081)+vec3(1.,.48,.21)*(night+dusk)*step(.94,fract(atBank.x/14.));
    }else{
        // Project onto the horizontal water plane. Moving ripples stretch
        // the opposite bank's reflections into vertical streaks.
        vec2 p=eye.xy-ray.xy*(altitude/min(-.001,ray.z));
        float wave=noise(p*vec2(.77,.13)+vec2(.38,-.12)*time);
        float fine=noise(p*vec2(2.7,.42)-time*.63);
        float echo=noise(vec2((atBank.x+wave*17.+fine*7.)*.034,side));
        c=mix(vec3(.019,.075,.112),air*.29,.44*wave+.14*fine);
        c*=.61+.5*echo;
        c+=vec3(1.,.48,.19)*(night+.74*dusk)*smoothstep(.68,.98,echo)*wave;
        c+=vec3(.51,.54,.53)*smoothstep(.84,1.,fine)*wave;
    }
    float x=abs(mod(atBridge.x+94.,188.)-94.), z=atBridge.y;
    float cable=abs(z-11.-.43*(94.-x));
    bool pier=x<2.6 && z<11. && z>=0.;
    bool tower=abs(x-.109*abs(z-37.))<1.12 && z>10. && z<55.;
    if(pier||tower||abs(z-10.)<1.35 || (cable<.25 && x>5.) ||
        (z>11. && z<51. && x>4. && abs(fract((z-11.)/max(.1,51.-z)*x*.21)-.5)<.022 && cable<16. && z<51.-x*.43))
        c=mix(vec3(.056,.084,.097),air,.12);
    if(abs(z-11.23)<.22)c=vec3(.33,.27,.18)+vec3(.94,.48,.15)*(night+dusk);
    if(abs(z-12.1)<.39 && fract((atBridge.x-time*12.)/27.)<.13)c=vec3(1.3,.69,.34);
    c=mix(c,vec3(.071,.102,.13),.057+.42*pow(1.-abs(ray.x),3.));
    if(weather==2)c+=.15*smoothstep(.74,.95,noise(P.yz*vec2(139.,48.)+time*vec2(0.,.93)));
    return c;
}
// The mat board remains visible until a player pins an actual photograph.
// Both lettering and the three bottom-up prints share a single local atlas.
vec3 salon(vec3 n,vec3 v){
    if(code==33)return embankment(-v);
    vec2 uv=clamp(U,.001,.999);
    if(code>=34 && code<=36){
        int i=code-34;
        if((hung & (1<<i))!=0){
            vec3 pixel=texture(railMap,vec2(uv.x,(float(i)+uv.y)*576./2048.)).rgb;
            // Approximate inverse of the display curve for a photographic
            // print in the HDR scene. Do not tone-map the original twice.
            vec3 y=pow(pixel,vec3(2.2));
            vec3 a=2.51-2.43*y,b=.03-.59*y;
            vec3 paper=(sqrt(b*b+.56*y*a)-b)/max(2.*a,vec3(.01));
            float sheen=pow(1.-abs(n.y*v.y),4.);
            return paper*.94+vec3(.005,.006,.008)+sheen*vec3(.051,.065,.071);
        }
        // A three-part graphic of the river in the empty frames.
        vec2 p=vec2((uv.x+float(i))/3.,uv.y);
        vec3 c=mix(vec3(.79,.49,.31),vec3(.069,.181,.231),p.y);
        if(length((p-vec2(.531,.676))*vec2(5.33,1.))<.155)c=vec3(1.36,.75,.37);
        for(int j=0;j<4;j++){
            float t=float(j),ridge=noise(vec2(9.*p.x,7.4*t));
            if(p.y<.44+.31*ridge-.089*t)c=mix(vec3(.234,.305,.336),vec3(.018,.066,.082),t/3.);
        }
        if(p.y<.23)c=vec3(.057,.134,.16)+vec3(.22,.118,.049)*noise(p*vec2(25.,178.));
        return c;
    }
    if(code>=37){
        vec2 p=code==37?vec2(uv.x, (1728.+(1.-uv.y)*220.)/2048.):
                 vec2((float(code-38)+uv.x)/3.,(1948.+(1.-uv.y)*100.)/2048.);
        return pow(texture(railMap,p).rgb,vec3(2.2))*.91;
    }
    if(code==2)return pow(C,vec3(2.2))*2.1;
    vec3 base=pow(C,vec3(2.2));
    vec2 grain=abs(n.x)>.7?P.yz:abs(n.z)>.7?P.xy:P.xz;
    if(code==1)base*=.62+.42*noise(grain*vec2(3.,91.)+2.*noise(grain*6.));
    if(code==31)base*=.88+.18*noise(grain*113.);
    vec3 accent=policy==1?vec3(.55,.88,1.):policy==2?vec3(1.,.53,.24):vec3(1.,.79,.55);
    vec3 light=vec3(.24,.255,.26)+vec3(.11,.16,.21)*abs(n.x);
    float d=abs(P.x-round(P.x/3.28)*3.28);
    float spot=exp(-d*d*.91)*smoothstep(.4,2.83,P.y)*(.32+.68*smoothstep(.1,2.5,P.z));
    light+=accent*spot*1.24;
    light+=vec3(1.,.56,.29)*bulb(n,vec3(4.11,-2.55,1.41))*.72;
    float ao=.48+.52*smoothstep(.0,.41,P.z+.42*abs(n.z));
    if(code==30 && P.z<.05){
        vec2 seam=abs(fract(P.xy/1.64)-.5);
        base*=.79+.21*noise(P.xy*123.)+.14*noise(P.xy*26.);
        base*=.78+.22*smoothstep(.001,.005,min(seam.x,seam.y));
        ao*=.34+.66*smoothstep(0.,.83,3.-P.y);
        ao*=.42+.58*smoothstep(.0,.56,length(max(abs(P.xy-vec2(3.44,-2.51))-vec2(1.01,.31),0.)));
        ao*=.45+.55*smoothstep(.0,.42,length(max(abs(P.xy-vec2(-2.77,-2.98))-vec2(1.05,.32),0.)));
        if(policy>0){
            float r=min(min(length(P.xy-vec2(-4.43,.3)),length(P.xy-vec2(4.46,.84))),length(P.xy-vec2(-2.86,-1.72)));
            ao*=.28+.72*smoothstep(.12,.64,r);
        }
        vec3 ray=reflect(-v,n);
        if(ray.y>.05){
            vec2 wall=P.xz+ray.xz*((2.898-P.y)/ray.y);
            wall.x+=.018*(noise(P.xy*42.)-.5);
            int k=clamp(int(round(wall.x/3.28))+1,0,2);
            vec2 uv=(wall-vec2(float(k-1)*3.28,1.65))/vec2(2.68,1.5075)+.5;
            vec2 border=min(uv,1.-uv);
            float weight=smoothstep(-.09,.04,min(border.x,border.y));
            vec2 p=vec2(clamp(uv.x,.01,.99),(float(k)+clamp(uv.y,.01,.99))*576./2048.);
            vec3 ink=(hung & (1<<k))!=0 ? textureLod(railMap,p,0.).rgb : vec3(.42,.58,.59);
            light+=.26*ink*ink*weight;
        }
        if(weather==0||weather==1){
            // Window mullions cast long shadows in the late afternoon.
            float distance=5.27-P.x;
            float height=distance*(weather==0?.91:.39);
            float sash=abs(fract((P.y-distance*.64+5.15)/1.38+.5)-.5);
            float sun=smoothstep(.58,.83,height)*(1.-smoothstep(4.12,4.49,height))*smoothstep(.009,.061,sash);
            light+=sun*(weather==0?vec3(.32,.29,.21):vec3(.48,.22,.066));
        }
        vec2 q=P.xy+ray.xy*(3.72/max(.08,ray.z));
        float line=abs(q.x-round(q.x/1.687)*1.687);
        light+=accent*(.16+.58*exp(-12.*line))*exp(-.096*abs(q.y));
        light+=vec3(.21,.34,.43)*smoothstep(2.3,5.1,abs(P.x));
    }
    vec3 lit=base*light*ao;
    if(code==32)lit+=vec3(.42,.31,.18)*(.19+pow(1.-abs(dot(n,v)),3.));
    return lit;
}
// Warm pools under the microphone and console, with cooler light through glass.
uniform int booth;
vec3 soundRoom(vec3 n,vec3 v){
    if(code==43)return embankment(-v);
    if(code==44)return 1.45*pow(texture(railMap,vec2(U.x,1.-U.y)).rgb,vec3(2.2));
    if(code==47){
        float r=length(U-.5);
        if(r>.463)return vec3(.071,.069,.066);
        if(r<.135)return vec3(.83,.24,.067)*smoothstep(.018,.021,r);
        return vec3(.042,.054,.07)+vec3(.015)*sin(520.*r)+.29*pow(abs(normalize(U-.5).x),11.);
    }
    if(code==45){
        float r=length(U-.5);
        return vec3(.017,.026,.035)+vec3(.4,.21,.08)*(1.-smoothstep(.31,.42,r))+
               vec3(.017,.015,.01)*cos(r*100.)-vec3(.32,.17,.067)*(1.-smoothstep(.14,.19,r));
    }
    if(code==46){
        vec2 q=U*vec2(16.,12.);
        float col=floor(q.x), stepIndex=mod(floor(time*3.2),8.);
        int k=int(col*.5);
        int rings=((selected>>k)&1)+((selected>>(8+k))&1)+((selected>>(16+k))&1);
        float peak=1.+float(rings)*2.4+1.45*(1.+sin(5.2*time+col*.67));
        vec3 tint=float(k)==stepIndex?vec3(1.,.35,.09):vec3(.04,.59,.52);
        return vec3(.008,.024,.036)+tint*float(fract(q.x)<.73&&fract(q.y)<.74&&q.y<peak);
    }
    if(code>=50)return pow(C,vec3(2.2))*(((hung>>(code-50))&1)==1?1.4:.057);
    if(code==2)return pow(C,vec3(2.2))*3.05;
    vec3 paint=pow(C,vec3(2.2));
    vec2 p=abs(n.z)>.6?P.xy:abs(n.x)>.6?P.yz:P.xz;
    if(code==1||code==40){
        paint*=.7+.52*noise(p*vec2(3.5,128.)+noise(p*4.));
        if(code==40){
            vec2 plank=vec2(p.x*.67+hash(vec2(floor(p.y*6.),3.)),p.y*6.);
            paint*=.8+.2*hash(floor(plank));
            if(fract(plank.x)<.003||fract(plank.y)<.018)paint*=.47;
        }
    }
    if(code==41)paint*=.81+.32*noise(p*98.);
    float warmth=bulb(n,vec3(-1.64,.29,2.68))+bulb(n,vec3(1.38,.29,2.68));
    float window=smoothstep(.4,4.,P.x)*(weather==3?.14:.56);
    vec3 light=vec3(.25,.29,.35)+vec3(.74,.88,1.)*window+vec3(2.8,1.72,1.02)*warmth;
    float ao=.61+.39*smoothstep(.0,.51,P.z);
    if(P.z<.07){
        vec2 edge=max(abs(P.xy-vec2(1.38,.62))-vec2(1.06,.3),vec2(0.));
        ao*=1.-.65*exp(-dot(edge,edge)*6.);
        ao*=1.-.72*exp(-dot(P.xy-vec2(-1.64,1.28),P.xy-vec2(-1.64,1.28))*7.);
    }
    if(code==40){
        vec2 rug=max(abs(P.xy-vec2(-1.56,.94))-vec2(1.23,1.075),vec2(0.));
        ao*=1.-.44*exp(-dot(rug,rug)*340.);
        ao*=.52+.48*smoothstep(0.,.5,4.-abs(P.x));
        ao*=1.-.44*exp(-10.*pow(abs(abs(P.x-1.38)-1.14),2.)-8.*pow(abs(P.y-.62),2.));
    }
    if(P.y>2.7)ao*=.51+.49*smoothstep(0.,.24,abs(P.z-2.38));
    vec3 spec=vec3(1.,.76,.41)*pow(max(.0,reflect(-v,n).z),15.)*(code==42?.65:.017);
    return (paint*light+spec)*ao;
}
void main(){
    vec3 v=normalize(eye-P),n=normalize(N);
    if(dot(v,n)<0.)n=-n;
    if(booth!=0){frag=vec4(soundRoom(n,v),1.);return;}
    if(gallery!=0){frag=vec4(salon(n,v),1.);return;}
    if(train!=0){frag=vec4(cabin(n,v),1.);return;}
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
