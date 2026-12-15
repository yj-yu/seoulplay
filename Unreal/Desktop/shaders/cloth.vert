#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 tex;
layout(location=3)in vec4 joint;
layout(location=4)in vec4 weight;
layout(location=5)in vec3 material;
uniform mat4 vp,light,bones[12];
uniform vec3 eye;
uniform int casting;
uniform float leftGrip,rightGrip;
out vec3 relative,N,rest;
out vec2 U;
out float ambient,dyeAmount,forearm,handSide;
flat out int kind;
void main(){
    ivec4 matIndex=ivec4(joint*255.+.5);
    mat4 m=bones[matIndex.x]*weight.x+bones[matIndex.y]*weight.y+
           bones[matIndex.z]*weight.z+bones[matIndex.w]*weight.w;
    rest=pos/16000.;
    N=mat3(m)*(normal/32767.);
    U=tex/65535.;
    kind=int(material.x*255.+.5);
    ambient=material.y;
    dyeAmount=material.z;
    forearm=dot(weight,vec4(equal(matIndex,ivec4(6))));
    handSide=rest.y;
    if(kind==2){
        float curl=handSide<0.?leftGrip:rightGrip;
        float t=clamp((U.x*4.14-1.)/3.,0.,1.);
        float finger=1.-U.y;
        rest.y-=sign(handSide)*curl*t*(.037*finger+.005*U.y);
        rest.z+=curl*t*t*(.051*finger-.009*U.y);
        rest.x-=curl*t*U.y*.019;
    }
    relative=mat3(m)*rest+(m[3].xyz-eye);
    gl_Position=casting==1?light*m*vec4(rest,1.):(casting==2?light:vp)*vec4(relative,1.);
}
