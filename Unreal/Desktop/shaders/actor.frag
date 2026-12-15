in vec3 P,N,C,localPoint;
in vec2 U;
uniform int catType,griddle;
flat in int code;
uniform vec3 paint,coatTint,trimTint,skinTint,hairTint;
uniform int avatar,portraitLight;
uniform float braking;
uniform int ghost,rival,witness,fitting,weave;
uniform samplerCube environment;
uniform sampler2D plate;
uniform sampler2DShadow shadow;
out vec4 frag;
void main(){
    if(ghost==1 && mod(floor(gl_FragCoord.x)+floor(gl_FragCoord.y),2.)==0.)discard;
    vec3 n=normalize(N),v=normalize(eye-P);
    if(dot(n,v)<0.)n=-n;
    vec3 q=(light*vec4(P+.12*n,1.)).xyz*.5+.5;
    float lit=any(greaterThan(abs(q.xy-.5),vec2(.499)))?.65:texture(shadow,q-vec3(0,0,.00007));
    vec3 r=reflect(-v,n),env=sky(r);
    vec4 reflection=textureLod(environment,r,code==5?.6:code==1?1.1:2.6);
    env=env*(1.-clamp(reflection.a,0.,1.))+reflection.rgb;
    vec3 base=code==1?paint:pow(C,vec3(2.2));
    if(code==18){
        vec3 p=localPoint;
        float tuft=noise(p.yz*310.+p.x*83.);
        float wave=p.x*80.+p.z*24.+noise(p.xy*17.+p.z*7.)*4.;
        float stripe=smoothstep(.51,.85,sin(wave)+.18*tuft);
        vec3 ginger=mix(vec3(.80,.332,.096),vec3(.39,.114,.039),stripe*.81);
        vec3 ash=mix(vec3(.39,.38,.36),vec3(.066,.054,.06),stripe);
        vec3 charcoal=vec3(.038,.04,.052);
        vec3 cream=vec3(.89,.83,.69);
        float mask=noise(p.xz*11.+p.y*5.);
        base=catType==0?ginger:catType==1?ash:catType==2?mix(cream,charcoal,smoothstep(.25,.29,mask)):
             catType==3?mix(cream,ginger,smoothstep(.57,.63,mask)):
             mix(mix(charcoal,ginger,smoothstep(.28,.32,mask)),cream,smoothstep(.52,.56,mask));
        base*=.88+.22*tuft;
    }
    if(code==8){
        float folds=U.y*38.+.92*sin(6.28*U.x)+.27*sin(16.*U.x);
        float seam=abs(fract(U.y*7.+.13*sin(6.28*U.x))-.5);
        float fine=1.-smoothstep(.001,.006,length(fwidth(localPoint)));
        float fibres=(noise(U*vec2(264.,522.))-.5)*fine;
        float thread=step(.43,fract(U.x*144.))*(1.-smoothstep(.014,.021,seam))*fine;
        base*=.93+.055*sin(folds)+.025*sin(folds*2.4)+.22*thread;
        if(weave!=0){
            vec2 cloth=vec2(U.x*9.,U.y*7.);
            cloth.x+=mod(floor(cloth.y),2.)*.5;
            float swatch=mod(floor(cloth.x)+2.*floor(cloth.y),5.);
            vec3 teal=weave==2?vec3(.08,.22,.48):vec3(.035,.27,.27);
            vec3 rust=weave==2?vec3(.26,.39,.57):vec3(.81,.215,.117);
            vec2 hem=min(fract(cloth),1.-fract(cloth));
            base*=swatch<2.?teal:swatch<4.?rust:vec3(1.);
            if(min(hem.x,hem.y)<.021)base=vec3(.06);
        }
        base*=coatTint*(.76+.22*fibres+.24*smoothstep(.002,.033,seam));
    }
    if(code==9)base*=.59+1.8*trimTint;
    if(code==10)base*=.71+.45*trimTint.g;
    if(code==11)base*=.32+3.*trimTint.r;
    if(code==12)base=trimTint;
    bool skin=code==16 || (avatar==1 && code==10);
    if(skin)base=skinTint*(code==16?base:vec3(.90));
    if(code==17){
        float strands=sin(U.x*101.+U.y*18.)*.06+sin(U.x*51.-U.y*14.)*.055;
        base*=hairTint*(.96+strands);
    }
    if(witness==3){
        vec3 key=normalize(vec3(.48,.64,.77));
        float wrap=max(0.,.23+.77*dot(n,key));
        vec3 fill=vec3(.29,.34,.416)+vec3(.93,.65,.43)*wrap;
        float rim=pow(1.-max(0.,dot(n,v)),3.)*max(.0,n.x);
        float shine=pow(max(.0,dot(normalize(v+key),n)),31.);
        vec3 litColor=base*fill+vec3(.33,.51,.64)*rim+vec3(.06,.052,.043)*shine;
        litColor*=.44+.56*smoothstep(0.,.65,P.z);
        frag=vec4(litColor,1.);
        return;
    }
    if(witness==2){
        vec3 lamp=normalize(vec3(.48,.23,.85));
        float rim=pow(max(0.,1.-abs(dot(n,v))),3.);
        vec3 soft=vec3(.49,.56,.62)+vec3(.88,.75,.59)*max(0.,dot(n,lamp));
        frag=vec4(base*soft+.15*rim,1.);
        return;
    }
    if(fitting==1){
        float lamp=clamp(dot(n,normalize(vec3(-.85,.47,.82))),0.,1.);
        float edge=pow(max(0.,1.-abs(dot(n,v))),3.);
        vec3 litColor=base*(vec3(.39,.47,.57)+lamp*vec3(.96,.87,.76));
        litColor+=vec3(.21,.36,.48)*edge+.15*pow(max(0.,dot(n,normalize(vec3(.61,-.59,.53)))),4.);
        if(avatar==1){
            // Wrap the key around the cheek and put a narrow highlight in the hair.
            vec3 key=normalize(vec3(-.9,.46,.7));
            float shine=clamp(dot(normalize(key+v),n),0.,1.);
            if(skin)litColor+=base*vec3(.19,.112,.083)*(1.-lamp)+.035*pow(shine,24.);
            if(code==17)litColor+=vec3(.052,.049,.047)*pow(shine,13.);
            if(code==6)litColor+=vec3(.39,.38,.3)*pow(shine,56.);
            if(code==17)litColor-=vec3(.079,.13,.17)*edge;
            if(code==13)litColor=base*1.45;
        }
        frag=vec4(pow(litColor,vec3(.4545)),1.);
        return;
    }
    if(witness==1&&code==0)base=mix(base,vec3(.94,.29,.016),.65*smoothstep(.05,.41,max(C.r,max(C.g,C.b))));
    float b=pow(1.-max(.0,dot(n,v)),4.);
    float diffuse=max(.0,dot(n,sun));
    vec3 key=weather==0?vec3(1.3,1.18,1.):weather==1?vec3(1.71,.8,.4):vec3(.31,.36,.48);
    vec3 color=base*(diffuse*lit*key+vec3(.25,.31,.39)*(.72+.35*n.z));
    if(weather==1)
        color+=.36*street(P,n,r,base,code==1?.98:.27);
    if(weather==3){
        key=vec3(.1,.16,.33);
        color=base*(vec3(.13,.19,.34)+diffuse*lit*key)+street(P,n,r,base,code==1?.98:.27);
    }
    if(code>=8){
        // Soft fill from the street, with a rim on the shell and canopy.
        float rim=pow(1.-max(.0,dot(v,n)),2.7);
        color+=base*vec3(.29,.243,.22)*(weather==3?.45:1.)*(.84+.16*n.z);
        color+=vec3(.115,.13,.16)*rim*(.5+.5*n.z);
        if(code==10)color+=base*vec3(.19,.114,.082)*(.6+.4*dot(v,n));
    }
    // Indirect fill under the brow and a warm edge on the portrait meshes.
    if(code==14 || code==15 || code==16 || code==17){
        vec3 softbox=normalize(v+.74*cross(v,vec3(0,0,1))+vec3(0,0,.57));
        vec3 p=localPoint;
        float edge=pow(1.-max(0.,dot(n,v)),3.);
        float keyDot=max(0.,dot(n,softbox));
        float halfDot=max(0.,dot(n,normalize(softbox+v)));
        vec3 bounce=weather==1?vec3(1.08,.77,.59):weather==3?vec3(.52,.64,.84):vec3(.92,.94,1.);
        vec3 diffuseLight=key*lit*diffuse*.42+vec3(.135,.151,.19)+bounce*(.096+.58*keyDot);
        if(code==14||code==16){
            // Local facial landmarks remain fixed as the resident turns.
            vec2 y=vec2(abs(p.y),p.z);
            vec2 cheek=(y-vec2(.056,.009))/vec2(.031,.021);
            vec2 socket=(y-vec2(.038,.046))/vec2(.026,.018);
            float face=smoothstep(.066,.102,p.x);
            float redness=face*exp(-dot(cheek,cheek));
            float shade=face*exp(-dot(socket,socket));
            float pores=noise(p.yz*472.+p.x*53.)-.5;
            base*=1.+.056*pores;
            base*=vec3(1.09,.71,.76)*redness+vec3(1.-redness);
            base*=1.-.38*shade-.19*smoothstep(.054,.09,p.z)*face;
            float wrap=pow(1.-keyDot,2.);
            color=base*(diffuseLight+vec3(.19,.06,.037)*wrap);
            color+=vec3(.123,.068,.047)*edge+.064*pow(halfDot,26.)*(1.+.47*pores);
        }else{
            float fibre=noise(vec2(U.x*123.+p.z*19.,p.z*14.));
            float band=exp(-pow(abs(n.z-.29)*4.,2.));
            color=base*diffuseLight*(.69+.62*fibre);
            color+=bounce*(.021*pow(halfDot,27.)+.056*band*keyDot*(.21+fibre));
            color+=vec3(.115,.101,.092)*edge;
        }
    }
    // The shared eye mesh has its own local origin at pupil height.
    // Warm limbal ring, upper-lid occlusion and a second reflected soft light.
    if(code==20){
        vec2 p=vec2(abs(localPoint.y)-.037,localPoint.z);
        float radius=length(p)*116.;
        float detail=sin(atan(p.y,p.x)*39.+radius*3.);
        float iris=smoothstep(.47,.64,radius)*(1.-smoothstep(.79,1.,radius));
        vec3 brown=vec3(.018,.009,.008)+vec3(.117,.053,.012)*iris*(.84+.16*detail);
        vec3 white=vec3(.84,.72,.64)*(1.-.47*smoothstep(.009,.022,abs(p.x)));
        color=mix(brown,white,smoothstep(.98,1.12,radius));
        color*=1.-.65*smoothstep(-.002,.007,p.y);
        color*=weather==3?vec3(.66,.73,.9):vec3(.96,.94,.92);
        color+=.26*exp(-dot(p+vec2(.003,.003),p+vec2(.003,.003))*410000.);
    }
    if(portraitLight!=0){
        vec3 soft=normalize(v+.5*vec3(.5,-.28,.9));
        float fill=max(0.,dot(n,soft));
        float rim=pow(1.-abs(dot(v,n)),3.)*max(0.,n.z+.17);
        if(code==14||code==16||code==10){
            color=mix(color,base*vec3(1.02,.92,.87)*(.46+.57*fill),.24);
            color+=vec3(.135,.061,.043)*rim;
        }
        if(code==8||code==9||code==0||code==6)
            color+=vec3(.024,.032,.041)*fill+vec3(.18,.23,.28)*rim;
        if(code==15||code==17)
            color+=vec3(.21,.17,.15)*rim;
    }
    if(code==18){
        float rim=pow(1.-abs(dot(v,n)),3.);
        color+=base*.16+vec3(.14,.12,.082)*rim;
    }
    float spec=pow(max(.0,dot(r,sun)),370.);
    float gloss=code==5?.81:code==1?.48:code==6?.56:code>=8?.005:.018;
    if(code==1){
        color*=.71+.42*pow(1.-abs(dot(v,n)),2.);
        color+=paint*env*(.23+.42*b);
        if(rival==1&&abs(U.y-.5)<.018)color+=vec3(.54,.13,.024);
    }
    color+=gloss*(env*(.28+b*1.43)+key*lit*spec*9.);
    if(griddle!=0){
        vec3 q=localPoint;
        float pool=max(0.,1.-abs(q.y)*.78);
        color+=base*vec3(.93,.56,.245)*(.42+.52*pool)*(.81+.13*n.z);
        if(code==19){
            vec2 p=q.xy;
            float ring=length(p);
            float toasted=noise(p*47.)+.32*noise(p*128.);
            float crust=smoothstep(.51,.89,toasted)*(.4+.6*smoothstep(.048,.13,ring));
            float oil=max(.0,dot(n,normalize(v+vec3(-.21,.3,1.))));
            float bubbles=noise(p*225.+noise(p*137.));
            float edge=smoothstep(.114,.149,ring);
            color=base*vec3(1.43,1.14,.93)*(.72+.31*n.z)*(1.-.63*crust);
            color*=.77+.4*bubbles;
            color=mix(color,vec3(.82,.44,.13),edge*.41);
            color*=1.-.33*smoothstep(.69,.9,bubbles);
            if(C.r<.3)color*=.33;
            color+=vec3(.165,.106,.034)*pow(oil,28.)*noise(p*240.);
        }
        if(code==6&&q.z>.95&&q.z<1.006)color+=.048*noise(q.xy*184.);
    }
    if(code==4) color=pow(texture(plate,U).rgb,vec3(2.2))*(weather==3?.31:.88);
    if(code==13) color=base*1.9;
    if(code==2) color=vec3(4,6,8);
    if(code==3) color=vec3(1.,.002,.004)*(1.6+braking*9.);
    if(code==7) color=vec3(1.6,.52,.06);
    float fog=1.-exp(-pow(length(P-eye)*.00065,1.8));
    frag=vec4(mix(ghost==1?vec3(.05,.84,1.)*(.24+.77*abs(n.z)):color,haze(),fog),1.);
}
