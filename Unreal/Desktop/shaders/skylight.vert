#version 330
layout(location=0) in vec3 pos;
layout(location=1) in vec2 uv;
uniform vec3 center;
uniform float span;
uniform int stage;
out vec2 U;
out float height;
void main(){
    U=uv;
    height=pos.z;
    if(stage==3){
        vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
        gl_Position=vec4(p*2.-1.,0.,1.);
    }else{
        gl_Position=vec4((pos.xy-center.xy)*(2./span),-pos.z/1536.,1.);
    }
}
