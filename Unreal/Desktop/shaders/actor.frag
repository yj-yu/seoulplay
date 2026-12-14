in vec3 P,N,C,localPoint;
in vec2 U;
uniform int catType;
flat in int code;
uniform vec3 paint,coatTint,trimTint,skinTint,hairTint;
uniform int avatar;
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
        float seam=abs(fract(U.y*7.+.19*sin(6.28*U.x))-.5);
        float fibres=sin(U.x*376.)*sin(U.y*401.);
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
        base*=coatTint*(.91+.05*fibres+.09*smoothstep(.003,.026,seam));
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
        float fill=.23+.56*max(0.,dot(n,softbox));
        vec3 diffuseLight=key*lit*diffuse*.48+vec3(1.,.91,.84)*fill;
        float edge=pow(1.-max(0.,dot(n,v)),3.);
        color=base*diffuseLight+vec3(.18,.14,.12)*edge*(code==14 || code==16?1.:.38);
        float sheen=pow(max(0.,dot(n,normalize(softbox+v))),20.);
        color+=sheen*(code==15 || code==17?.023:.045);
    }
    if(code==18){
        float rim=pow(1.-abs(dot(v,n)),3.);
        color+=base*.16+vec3(.14,.12,.082)*rim;
    }
    float spec=pow(max(.0,dot(r,sun)),370.);
    float gloss=code==5?.81:code==1?.48:code==6?.56:.025;
    if(code==1){
        color*=.71+.42*pow(1.-abs(dot(v,n)),2.);
        color+=paint*env*(.23+.42*b);
        if(rival==1&&abs(U.y-.5)<.018)color+=vec3(.54,.13,.024);
    }
    color+=gloss*(env*(.28+b*1.43)+key*lit*spec*9.);
    if(code==4) color=pow(texture(plate,U).rgb,vec3(2.2))*(weather==3?.31:.88);
    if(code==13) color=base*1.9;
    if(code==2) color=vec3(4,6,8);
    if(code==3) color=vec3(1.,.002,.004)*(1.6+braking*9.);
    if(code==7) color=vec3(1.6,.52,.06);
    float fog=1.-exp(-pow(length(P-eye)*.00065,1.8));
    frag=vec4(mix(ghost==1?vec3(.05,.84,1.)*(.24+.77*abs(n.z)):color,haze(),fog),1.);
}
