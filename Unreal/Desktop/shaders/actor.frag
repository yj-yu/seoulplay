in vec3 P,N,C;in vec2 U;
flat in int code;
uniform vec3 paint;
uniform float braking;
uniform int ghost;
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
    // A streak of broken skyline at the horizon in the clear coat.
    float horizon=.06+.22*hash(floor(r.xy*45.));
    if(r.z<horizon)env*=r.z<0.?.08:.27;
    vec3 base=code==1?paint:pow(C,vec3(2.2));
    float b=pow(1.-max(.0,dot(n,v)),4.);
    float diffuse=max(.0,dot(n,sun));
    vec3 key=weather==0?vec3(1.3,1.18,1.):weather==1?vec3(1.71,.8,.4):vec3(.31,.36,.48);
    vec3 color=base*(diffuse*lit*key+vec3(.25,.31,.39)*(.72+.35*n.z));
    float spec=pow(max(.0,dot(r,sun)),370.);
    float gloss=code==5?.62:code==1?.23:code==6?.42:.025;
    color+=gloss*(env*(.28+b*1.43)+key*lit*spec*9.);
    if(code==4) color=pow(texture(plate,U).rgb,vec3(2.2))*.88;
    if(code==2) color=vec3(4,6,8);
    if(code==3) color=vec3(1.,.002,.004)*(1.6+braking*9.);
    if(code==7) color=vec3(1.6,.52,.06);
    float fog=1.-exp(-pow(length(P-eye)*.00065,1.8));
    frag=vec4(mix(ghost==1?vec3(.05,.84,1.)*(.24+.77*abs(n.z)):color,haze(),fog),1.);
}
