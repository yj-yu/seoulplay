#version 330
uniform mat4 light;
uniform vec3 sun,eye;
uniform float time;
uniform int weather;
uniform int lampCount;
uniform vec3 lamps[16];
vec3 street(vec3 pos,vec3 n,vec3 r,vec3 base,float gloss){
    vec3 lightSum=vec3(0.);
    for(int i=0;i<lampCount;i++){
        vec3 delta=lamps[i]-pos;
        float d=dot(delta,delta);
        if(d>1156.||delta.z<0.)continue;
        vec3 l=delta*inversesqrt(d+.001);
        float falloff=(1.-smoothstep(340.,1156.,d))*smoothstep(.18,.55,l.z)*73./(d+18.);
        vec3 tone=mix(vec3(1.,.63,.31),vec3(.64,.83,1.),smoothstep(.25,.78,fract(lamps[i].x*.15)));
        lightSum+=tone*falloff*(base*max(.02,dot(n,l))+gloss*pow(max(0.,dot(l,r)),88.));
    }
    return lightSum;
}
float hash(vec2 p){
 vec3 k=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
 k+=dot(k,k.yzx+33.33);return fract((k.x+k.y)*k.z);
}
float noise(vec2 p){
 vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
vec3 haze(){return weather==3?vec3(.039,.063,.147):weather==0?vec3(.49,.691,.91):weather==1?vec3(.99,.62,.36):vec3(.39,.53,.61);}
vec3 sky(vec3 d){
 float y=max(.0,d.z);
 vec3 zenith=weather==0?vec3(.024,.255,.65):weather==1?vec3(.1,.17,.39):vec3(.095,.16,.28);
 float glow=max(dot(sun,d),0.);
 vec3 base=mix(haze(),zenith,1.-exp(-y*3.9));
 vec2 p=d.xy*2.8/(y+.025)+time*.018;
 float a=noise(p)*.55+noise(p*2.)*.28+noise(p*4.)*.13+noise(p*9.)*.04;
 float cloud=smoothstep(.49,.85,a);
 if(weather==3){
    vec3 night=mix(haze(),vec3(.001,.003,.014),1.-exp(-y*5.));
    night+=vec3(.023,.018,.032)*cloud;
    return night+vec3(.49,.71,1.)*(.15*pow(glow,14.)+.6*pow(glow,490.)+3.*smoothstep(.99989,.99993,glow));
 }
 base=mix(base,vec3(.99,.955,.89),cloud*.86*smoothstep(0.,.27,y));
 return base+vec3(1,.77,.49)*(pow(glow,10.)*.47+pow(glow,750.)*5.);
}
