in vec4 Q;
in vec3 P;
out vec4 frag;
void main(){
    float edge=length(Q.xy);
    if(Q.w< -1.5){
        float missing=1.-smoothstep(.56,1.,abs(Q.x));
        float land=mix(.65,1.,smoothstep(-.64,.45,cos(Q.x*17.)));
        land=mix(land,.826,smoothstep(.08,.39,fwidth(Q.x)));
        float refill=Q.w< -2.5?1.-smoothstep(-1.,1.,Q.y):1.;
        frag=vec4(0.,0.,0.,.84*missing*land*refill*Q.z);
    }else if(Q.w>6.5){
        float alpha=(1.-smoothstep(.14,.92,edge))*Q.z;
        float glint=.32+.48*noise(P.xy*7.1);
        frag=vec4(vec3(.64,.82,1.06)*glint,alpha);
    }else if(Q.w<-.5){
        frag=vec4(.003,.005,.008,Q.z*exp(-4.*edge*edge));
    }else if(Q.w>4.5 && Q.w<5.5){
        frag=vec4(.05,1.72,2.15,Q.z*(1.-smoothstep(.6,1.,abs(Q.x))));
    }else if(Q.w>3.5){
        float dist=abs(Q.y-.41+abs(Q.x)*.96);
        float shape=(1.-smoothstep(.17,.28,dist))*(1.-smoothstep(.88,1.,abs(Q.x)));
        vec3 tint=Q.w>5.5?vec3(2.6,.76,.045):vec3(.015,1.51,2.12);
        frag=vec4(tint,Q.z*(shape*.84+.13*exp(-3.*dist)));
    }else if(Q.w<.5){
        float stripe=1.-.43*smoothstep(.78,1.,cos(24.*Q.x));
        frag=vec4(.006,.007,.009,.79*Q.z*stripe*(1.-smoothstep(.75,1.,abs(Q.x))));
    }else if(Q.w>2.5){
        vec3 fire=mix(vec3(.09,.34,2.6),vec3(1.2,2.1,3.8),exp(-edge*edge*26.));
        frag=vec4(fire,Q.z*exp(-edge*edge*5.));
    }else{
        float density=Q.z*(1.-smoothstep(.06,1.,edge));
        density*=.34+.95*noise(P.xy*3.+P.z*.9+time*.64);
        vec3 color=Q.w>1.5?vec3(.53,.71,.82):weather==3?vec3(.18,.22,.32):vec3(.59,.55,.53);
        frag=vec4(color,density);
    }
}
