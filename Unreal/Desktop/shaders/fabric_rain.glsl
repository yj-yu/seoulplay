// Project drops in metres onto the neutral mesh. Tangents come from
// the animated surface, so a shoulder turning under its jacket neither
// smears a bead into a line nor slides the highlight along the seam.
vec3 freshRain(vec2 FilmUV,float FilmSeed,float FilmClock,float FilmGain,bool FilmVertical){
#include "droplets.glsl"
}

float fabricRain(vec3 anchor, vec3 world, inout vec3 normal, vec3 weatherData, float amount){
    vec3 rx=dFdx(anchor),ry=dFdy(anchor);
    vec3 area=cross(rx,ry);
    vec3 w=area*area;
    w*=1./max(1.e-29,w.x+w.y+w.z);
    w=w*w*w;
    w*=1./max(1.e-8,w.x+w.y+w.z);
    w*=amount;
    vec3 x=freshRain(anchor.yz,weatherData.y,weatherData.z,w.x,true);
    vec3 y=freshRain(anchor.xz,weatherData.y+11.,weatherData.z,w.y,true);
    vec3 z=freshRain(anchor.xy,weatherData.y+23.,weatherData.z,w.z,false);
    vec3 slope=vec3(y.x+z.x,x.x+z.y,x.y+y.y);
    vec3 right=cross(dFdy(world),normal),up=cross(normal,dFdx(world));
    vec3 turn=right*dot(slope,rx)+up*dot(slope,ry);
    float factor=inversesqrt(max(1.e-26,dot(area,area)));
    normal=normalize(normal+1.3*turn*factor);
    return clamp(x.z+y.z+z.z+.43*length(slope),0.,1.);
}
