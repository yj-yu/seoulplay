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
vec3 haze(){
 return weather==3?vec3(.061,.073,.128):weather==0?vec3(.72,.815,.94):
        weather==1?vec3(.62,.59,.58):vec3(.38,.48,.53);
}
vec3 sky(vec3 d){
 float y=max(.0,d.z);
 bool dusk=weather==1,wet=weather==2,night=weather==3;
 vec3 zenith=night?vec3(.003,.009,.029):dusk?vec3(.038,.132,.28):
             wet?vec3(.111,.173,.245):vec3(.027,.178,.44);
 float mu=max(dot(sun,d),0.);
 // A warm horizon on the sunward side only. Use the same atmosphere
 // on glazed walls and puddles as on direct lines of sight.
 vec3 horizon=haze();
 if(dusk)horizon+=vec3(1.16,.39,.038)*pow(mu,4.);
 vec3 base=mix(horizon,zenith,1.-exp(-y*(dusk?3.1:3.)));
 // Wind-sheared cloud sheets, lit from the sunward edge.
 vec2 p=d.xy*2.35/(y+.055)+time*vec2(.009,.003);
 p.y*=1.57;
 float large=noise(p);
 float a=.5*large+.24*noise(2.07*p+large)+.14*noise(4.2*p)+.08*noise(8.6*p)+.04*noise(17.4*p);
 float cloud=smoothstep(wet?.22:.48,wet?.73:.76,a)*smoothstep(.01,.22,y);
 vec3 top=night?vec3(.047,.055,.092):dusk?vec3(1.27,.87,.56):
          wet?vec3(.51,.6,.69):vec3(1.49,1.48,1.44);
 vec3 shade=night?vec3(.013,.024,.049):dusk?vec3(.18,.223,.302):
            wet?vec3(.13,.176,.232):vec3(.47,.57,.72);
 vec3 clouds=mix(top,shade,smoothstep(.46,.8,a+.14*noise(p+sun.xy*.34)));
 if(dusk||weather==0){
     // Eroded sunward edges and a higher, slower cirrus sheet.
     vec2 offset=normalize(sun.xy)*vec2(.23,.35);
     float rim=clamp(large-noise(p+offset),0.,1.);
     float fibres=noise(p*vec2(.87,4.7)+large*1.7);
     float high=smoothstep(.56,.93,fibres)*smoothstep(.05,.44,y);
     base=mix(base,top,high*.33);
     clouds+=top*(.19+2.7*pow(mu,5.))*rim*(1.-smoothstep(.64,.86,a));
 }
 base=mix(base,clouds,cloud);
 vec3 tint=night?vec3(.39,.58,.86):dusk?vec3(1.,.65,.34):vec3(1.,.882,.732);
 float veil=(1.-cloud*.78)*(night?.15:wet?.08:dusk?1.47:.83);
 return base+tint*veil*(.48*pow(mu,7.)+.9*pow(mu,45.)+4.*pow(mu,630.)+26.*smoothstep(.99989,.99996,mu));
}
