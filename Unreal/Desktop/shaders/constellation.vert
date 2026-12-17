#version 330
layout(location=0)in vec3 point;
layout(location=1)in vec4 lamp;
uniform mat4 vp;
uniform vec3 eye,origin,axis,collector;
uniform float lens,gain,day;
uniform vec2 viewport;
uniform int pool;
out vec2 disc;
flat out vec3 tint;
flat out float shade;

void main(){
    const float tau=6.2831853;
    const vec3 along=vec3(-.59579375,-.80313748,0.);
    const vec3 water=vec3(-.80313748,.59579375,0.);
    vec3 p=(origin-eye)+point.x*along+point.y*water+vec3(0.,0.,point.z);
    vec4 clip=vp*vec4(p,1.);
    float range=length(p);
    float width=.5*lens*viewport.y*lamp.a/max(.1,clip.w);
    float energy=1.;
    if(pool==2){
        vec3 offset=point-collector;
        vec2 angle=vec2(atan(offset.x,offset.y),atan(offset.z,length(offset.xy)));
        clip=vec4(angle*vec2(1.25,2.5)-vec2(0.,.625),0.,1.);
        range=length(offset);
        width=lamp.a*viewport.x/(1.6*max(1.,range));
    }else if(pool!=0){
        // Mirror the eye across the mean water height of 3.20 m.
        p.z+=2.*(eye.z-3.2);
        vec2 a=vec2(dot(p.xy,vec2(-axis.y,axis.x)),dot(p.xy,axis.xy));
        vec2 angle=vec2(atan(a.x,a.y),atan(p.z,max(.001,length(a))));
        clip=vec4(angle*vec2(2.,8.)/tau-vec2(0.,1.),0.,1.);
        width=lamp.a*viewport.x/(tau*max(1.,length(p)));
        energy=.83;
    }
    // Normalise sub-pixel flux. A finite diameter prevents jumps as
    // individual lights cross a sample centre in the distance.
    width=min(width,viewport.y*.033);
    float radius=sqrt(width*width+(pool!=0?1.93:1.22));
    float flux=width*width/(radius*radius);
    vec3 accent=mix(lamp.rgb,lamp.rgb*lamp.rgb,day*.7);
    tint=gain*accent*flux*energy*exp(-.000682*range);
    shade=pool==0 ? day*min(1.,flux*1.33) : 0.;
    vec2 vertex=2.*vec2(gl_VertexID%2,gl_VertexID/2)-1.;
    disc=2.64*vertex;
    gl_Position=clip+vec4(disc*(2.*radius/viewport)*clip.w,0.,0.);
}
