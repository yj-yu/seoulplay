#version 330
layout(location=0)in vec3 point;
layout(location=1)in vec4 tint;
uniform mat4 vp;
uniform vec3 eye,origin;
layout(location=2)in vec3 normal;
layout(location=3)in vec3 region;
out vec3 relative,axis,uv;
out vec4 shade;
void main(){
    relative=(origin-eye)+point.x*vec3(-.59579375,-.80313748,0.)
            +point.y*vec3(-.80313748,.59579375,0.)+vec3(0.,0.,point.z);
    gl_Position=vp*vec4(relative,1.);
    shade=tint;
    uv=region;
    axis=normal.x*vec3(-.59579375,-.80313748,0.)+normal.y*vec3(-.80313748,.59579375,0.)
         +vec3(0.,0.,normal.z);
}
