#version 330
uniform mat4 vp;
layout(location=0)in vec3 position;
layout(location=1)in vec4 tilt;
layout(location=2)in vec4 pose;
flat out vec3 anchor;
flat out vec4 frame;
flat out vec4 action;
void main(){
    const vec2 corners[6]=vec2[6](vec2(-1.,-1.),vec2(1.,-1.),vec2(1.,1.),
                                   vec2(-1.,-1.),vec2(1.,1.),vec2(-1.,1.));
    anchor=position;
    frame=tilt;
    action=pose;
    vec2 q=corners[gl_VertexID]*(pose.w<0.?vec2(1.19,1.04):vec2(.46,.31));
    vec2 xy=q.x*tilt.xy+q.y*vec2(-tilt.y,tilt.x);
    gl_Position=vp*vec4(position+vec3(xy,dot(q,tilt.zw))*pose.x,1.);
}
