// Same support planes and head-to-torso transform as SeoulCast::Drape.
// This also runs on edge fibres, the depth pass and the two shadow maps.
uniform int draped;
uniform float hull[117];
uniform mat4 neck;
const vec2 sector[9]=vec2[9](
    vec2(-1,0),vec2(-.92387953,.38268343),vec2(-.70710678,.70710678),vec2(-.38268343,.92387953),
    vec2(0,1),vec2(.38268343,.92387953),vec2(.70710678,.70710678),vec2(.92387953,.38268343),vec2(1,0));
float anchor(float z){
    return .91*smoothstep(.016,.162,-z);
}
vec3 drapeAxis(vec3 rest,vec3 dir){
    if(draped==0||rest.z>=-.016)return dir;
    return mix(dir,dir*mat3(neck),anchor(rest.z));
}
vec3 settle(vec3 rest,vec3 moved){
    if(draped==0||rest.z>=-.016)return moved;
    vec3 p=mix(mat3(neck)*moved,mix(rest,moved,.65),anchor(rest.z));
    float tuck=smoothstep(.103,.205,-p.z);
    p.y-=tuck*.82*sign(p.y)*max(0.,abs(p.y)-.099);
    float lane=min(12.,abs(p.y)/.016);
    int i=min(int(lane),11);
    float f=lane-float(i);
    float raised=smoothstep(.178,.201,hull[0]);
    float back=smoothstep(-.023,.094,-rest.x)*smoothstep(.016,0.130,-rest.z);
    float rear=.092+0.096*smoothstep(-.025,0.112,-p.z);
    p.x-=0.340*raised*back*max(0.,rear+p.x);
    vec2 path=normalize(vec2(1.290*(p.x+0.014),max(.016,p.z+0.388)));
    float high=mix(hull[9*i+3],hull[9*i+12],f);
    float hood=smoothstep(-.046,-.021,high);
    float depth=smoothstep(-.051,.049,-p.x)*smoothstep(.016,.060,-rest.z);
    float margin=mix(.011+.029*hood*depth,0.013+0.020*hood*depth,raised);
    float dist=.5;
    for(int k=0;k<9;++k){
        int index=9*i+k;
        float support=mix(hull[index],hull[index+9],f);
        vec2 n=sector[k];
        float s=support+margin+.009*n.y*n.y-dot(p.xz,n);
        dist=min(dist,s/max(.045,dot(path,n)));
    }
    float q=max(0.,.024-abs(dist));
    float push=1.064*max(0.,dist)+q*q/.096;
    p.xz+=path*push;
    return p*mat3(neck);
}
