#version 330
uniform sampler3D volume;
uniform int weather;
uniform vec3 key,origin,raster;
out vec4 frag;

vec2 field(vec3 q){ return textureLod(volume,q,0.).rg; }

// Kilometres. A shallow shared condensation level gives a cloud street
// a nearly level base but lets individual thermals develop tall lobes.
float bank(vec3 p){
    float h=(p.z-1.69)*.44;
    if(h<=0.||h>=1.)return -1.;
    vec2 weatherCell=field(vec3(p.xy*.042,.29));
    vec2 core=field(p*vec3(.099,.099,.148)+vec3(.34,.73,.19));
    float tower=clamp(1.67*weatherCell.x-.29+.24*core.g,.23,.98);
    float bottom=smoothstep(.0,.105,h+.063*(weatherCell.y-.5));
    float cap=1.-smoothstep(.17*tower,tower,h);
    float body=.55*core.x+.21*core.y+.24*weatherCell.x;
    return body-(weather==2?.308:weather==1?.464:weather==3?.481:.488)
               -.37*(1.-bottom*cap);
}
float erosion(vec3 p){
    vec2 folds=field(p*.421);
    vec2 mist=field(p*1.36+.17);
    return .132*(folds.g-.48)+.112*(folds.r-.50)+.043*(mist.g-.48)+.031*(mist.r-.5);
}
float mass(vec3 p){
    float v=bank(p);
    if(v<-.12)return 0.;
    float rough=v+erosion(p);
    return clamp((rough-.006)*8.7,0.,1.)*smoothstep(-.072,.005,v);
}
float shade(vec3 p){
    // Integrate optical thickness toward the key with progressively
    // wider samples. The furthest samples see only large-scale density.
    float a=mass(p+key*.105);
    float b=max(0.,bank(p+key*.29));
    float c=max(0.,bank(p+key*.64));
    float d=max(0.,bank(p+key*1.19));
    return .98*a+10.5*b+17.*c+21.*d;
}
// Project the same density toward the sun across 6.4 km of city. This
// is evaluated only once per sky refresh, not per receiver or per frame.
float transmission(vec2 xy){
    float stepKm=(3.96-1.69)/(40.*key.z);
    float alpha=0.;
    for(int i=0;i<40;++i){
        float t=1.69/key.z+(float(i)+.5)*stepKm;
        alpha+=mass(vec3(xy,0.)+key*t)*stepKm;
    }
    return exp(-4.8*alpha);
}
void main(){
    if(raster.z>.5){
        vec2 uv=gl_FragCoord.xy*raster.x-vec2(raster.y,8.);
        frag=vec4(transmission(origin.xy+(uv-.5)*6.4));
        return;
    }
    vec2 q=gl_FragCoord.xy*raster.x-vec2(0.,raster.y);
    vec2 uv=q*2.-1.;
    vec3 ray=normalize(vec3(uv.x+uv.y,uv.y-uv.x,
                       2.*(1.-max(abs(uv.x),abs(uv.y)))));
    float z=max(ray.z,.001);
    bool dusk=weather==1,rain=weather==2,night=weather==3;
    float nearT=(1.69-origin.z)/z,farT=min(29.,(3.96-origin.z)/z);
    if(nearT>=farT){
        frag=vec4(0.,0.,0.,1.);
        return;
    }
    float mu=max(0.,dot(key,ray));
    vec3 air=night?vec3(.048,.064,.117):rain?vec3(.38,.48,.53):
              dusk?vec3(.59,.53,.49)+vec3(1.02,.39,.084)*pow(mu,4.):vec3(.74,.85,.98);
    vec3 base=night?vec3(.009,.016,.033):rain?vec3(.077,.101,.139):
              dusk?vec3(.093,.103,.172):vec3(.183,.268,.401);
    vec3 cap=night?vec3(.025,.031,.053):rain?vec3(.257,.334,.422):
             dusk?vec3(.196,.199,.267):vec3(.63,.73,.91);
    vec3 sun=night?vec3(.035,.046,.077):rain?vec3(.209,.244,.293):
             dusk?vec3(2.14,.635,.151):vec3(1.36,1.274,1.174);
    float phase=.59+.31*pow(mu,2.)+2.31*pow(mu,13.)+1.21*pow(mu,72.);
    vec3 radiance=vec3(0.);
    float through=1.;
    float n=ceil(clamp((farT-nearT)*12.,37.,80.));
    float stepKm=(farT-nearT)/n;
    for(int i=0;i<80;++i){
        if(float(i)>=n||through<.008)break;
        float t=nearT+(float(i)+.5)*stepKm;
        vec3 p=origin+ray*t;
        float density=mass(p);
        if(density<.002)continue;
        float height=(p.z-1.69)*.44;
        float tau=shade(p);
        float single=exp(-1.67*tau),multiple=exp(-.43*tau);
        float silver=.71+.36*exp(-3.1*density);
        vec3 lit=mix(base,cap,smoothstep(.018,.58,height));
        lit+=sun*(phase*single*silver+.25*multiple);
        float visible=exp(-max(0.,t-2.)*(rain?.085:night?.072:dusk?.034:.030));
        float absorbed=1.-exp(-8.7*density*stepKm);
        radiance+=through*absorbed*mix(air,lit,visible);
        through*=1.-absorbed;
    }
    if(through>.01&&!rain){
        // Fine, high streaks keep some directionality above the rounded
        // deck. Their thinness and slower apparent motion cue distance.
        vec3 p=origin+ray*((7.7-origin.z)/z);
        vec2 a=field(p*.058);
        vec2 b=field(p*vec3(.077,.274,.1)+a.x*.17);
        float ice=smoothstep(.48,.79,a.x*.49+b.x*.43+b.y*.08)*.19*smoothstep(.12,.67,z);
        radiance+=through*ice*(cap+.53*sun);
        through*=1.-ice;
    }
    float fade=smoothstep(.035,.16,z);
    frag=vec4(radiance*fade,mix(1.,through,fade));
}
