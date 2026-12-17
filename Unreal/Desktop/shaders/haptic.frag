in vec3 N,relativePos,stud,rest;
in float bevel;
flat in int kind,index;
flat in float touch;
uniform samplerCube environment;
uniform float tick;
uniform mat4 joint[17];
out vec4 frag;

// Soft occlusion between the wrist and each moving axle. Sampling centres
// in the same space as the skin avoids shimmer several km from the origin.
float contact(vec3 n){
    vec3 front=clinicFrame(n).yxz;
    float sum=0.;
    for(int i=1;i<17;i++){
        if(i==index)continue;
        float along=i==1?.164:((i-2)%3==0?.042:.023);
        vec3 away=joint[i][3].xyz+along*joint[i][2].xyz-stud;
        float q=dot(away,away);
        float radius=i==1?.074:i<5?.024:.021;
        float fall=radius*radius/(q+.53*radius*radius);
        float nd=max(.0,dot(away,front)*inversesqrt(.000001+q)+.28);
        sum+=fall*nd;
    }
    return exp(-.94*sum);
}
vec3 keyLight(vec3 n,vec3 v,vec3 l,vec3 f0,vec3 diffuse,float roughness,vec3 power){
    vec3 h=normalize(v+l);
    float nv=max(.036,dot(n,v)),nl=max(.0,dot(n,l)),nh=max(.0,dot(n,h));
    float a=roughness*roughness;
    float micro=nh*nh*(a-1.)+1.;
    float d=a/(3.141593*micro*micro);
    float k=.154+.52*roughness;
    float visibility=1./(4.*mix(nv,1.,k)*mix(nl,1.,k));
    vec3 fresnel=mix(f0,vec3(1.),pow(1.-clamp(dot(h,v),.0,1.),5.));
    return power*nl*(diffuse+fresnel*(visibility*d));
}
void main(){
    vec3 n=normalize(N);
    vec3 v=normalize(-relativePos);
    if(dot(n,v)<0.)n=-n;
    vec3 r=reflect(-v,n);
    vec3 p=relativePos+eye;
    vec3 alloy=vec3(.431,.516,.546);
    vec3 pigment=vec3(.746,.724,.64);
    float metal=.07,rough=.223;
    if(kind==1){pigment=alloy;metal=.91;rough=.158;}
    else if(kind==2){pigment=vec3(.123,.151,.165);metal=.934;rough=.237;}
    else if(kind==3){pigment=vec3(.013,.021,.024);metal=.14;rough=.396;}
    else if(kind==4){pigment=vec3(.081,.135,.133);rough=.493;}
    else if(kind==5){pigment=vec3(.011,.105,.11);metal=.65;rough=.19;}
    else if(kind==6){pigment=vec3(.112,.558,.527);metal=.7;rough=.21;}
    else if(kind==7){pigment=vec3(.76,.346,.119);metal=.88;rough=.206;}
    else if(kind==8){pigment=vec3(.006,.077,.088);metal=.62;rough=.125;}
    else if(kind==9){pigment=vec3(.013,.017,.018);metal=.78;rough=.274;}
    vec2 uv=vec2(rest.x+rest.y*.712,rest.z);
    float grain=noise(uv*vec2(92.,2411.));
    float micro=noise(uv*2003.);
    rough*=.81+.22*grain+.17*micro;
    pigment*=bevel*(.865+.143*grain+.103*micro);
    if(kind==4){
        // Fine elliptical grooves on each silicone grip.
        float radius=length(uv*vec2(1.3,.683));
        float pad=.5+.5*sin(radius*5212.);
        pigment*=.54+.56*pad;
        rough+=.084*pad;
    }
    float ao=contact(n);
    vec3 f0=mix(vec3(.041),pigment,metal);
    vec3 diffuse=pigment*(1.-metal);
    vec3 view=clinicFrame(v).yxz,normal=clinicFrame(n).yxz;
    vec3 spec=clinicFrame(r).yxz;
    vec4 reflected=textureLod(environment,r,.66+11.*rough);
    vec3 room=mix(vec3(.144,.17,.16),min(vec3(1.76),reflected.rgb),reflected.a);
    // Front task strip, warm rim at the cabinet and the soft white desk.
    float white=exp(-abs(spec.y+.44)*13.)*smoothstep(.18,.75,spec.z);
    float amber=exp(-abs(spec.x+.88)*39.)*smoothstep(-.92,.42,spec.z);
    room+=white*vec3(1.38,1.54,1.62)+amber*vec3(1.62,.921,.53);
    room+=vec3(.31,.297,.233)*smoothstep(.12,.87,-spec.z);
    float edge=pow(1.-clamp(dot(n,v),.0,1.),5.);
    vec3 env=room*mix(f0,vec3(1.),edge*.75)*(.94-rough*.71);
    vec3 lighting=clinicLight(p,n,r,diffuse,.023,.11);
    lighting+=keyLight(normal,view,normalize(vec3(-.58,-.92,.68)),f0,diffuse,rough+.048,vec3(.639,.778,.8));
    lighting+=keyLight(normal,view,normalize(vec3(1.,.34,.45)),f0,diffuse,rough,vec3(1.3,.793,.408));
    lighting+=keyLight(normal,view,normalize(vec3(.51,-.59,-.79)),f0,diffuse,rough+.26,vec3(.22,.21,.154));
    float pocket=1.-smoothstep(.043,.095,length(stud-vec3(.004,-.056,.164)));
    float lamp=mix(.796,.946,metal);
    vec3 result=(.092*diffuse+env+lighting)*ao*lamp;
    result*=1.-.21*pocket*float(kind!=6);
    // Light from the capacitive strip grazes the ceramic as it closes.
    if(index>=2){
        vec3 tip=joint[4+3*((index-2)/3)][3].xyz;
        float fall=length(tip-stud);
        vec3 key=mix(vec3(.07,.72,.65),vec3(1.,.37,.046),smoothstep(.22,.8,touch));
        result+=.112*key*exp(-61.*fall)*ao;
    }
    if(kind==6){
        float pulse=.83+.13*cos(tick*3.65+rest.z*27.);
        float contact=smoothstep(.21,.79,touch);
        result+=mix(vec3(.087,1.17,1.01),vec3(2.29,.712,.083),contact)*(pulse+touch*.87);
    }
    frag=vec4(aerial(result,relativePos),1.);
}
