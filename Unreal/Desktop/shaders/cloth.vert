#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec3 normal;
layout(location=2)in vec2 tex;
layout(location=3)in vec4 joint;
layout(location=4)in vec4 weight;
layout(location=5)in vec3 material;
uniform mat4 vp,light,bones[44];
uniform int silk;
uniform vec3 eye,shiftKit;
uniform int casting;
out vec3 relative,N,rest;
out vec2 U;
out float ambient,dyeAmount,forearm,handSide,sleeve;
flat out int kind;
void main(){
    ivec4 matIndex=ivec4(joint*255.+.5);
    mat4 m=bones[matIndex.x]*weight.x+bones[matIndex.y]*weight.y+
           bones[matIndex.z]*weight.z+bones[matIndex.w]*weight.w;
    rest=pos/16000.;
    N=mat3(m)*(normal/32767.);
    U=tex/65535.;
    kind=int(material.x*255.+.5);
    if(kind==0&&U.x>.875&&U.y>.125&&U.y<.25)U.x+=float(silk)/32.;
    ambient=material.y;
    dyeAmount=material.z;
    forearm=dot(weight,vec4(equal(matIndex,ivec4(6))));
    sleeve=forearm+dot(weight,vec4(equal(matIndex,ivec4(5)))+
                        vec4(equal(matIndex,ivec4(10)))+vec4(equal(matIndex,ivec4(11))));
    // Gather the quilted left sleeve into the narrow hardware throat.
    // Leave the joint weights, rigid rings and the other cuff untouched.
    if(shiftKit.x>.5&&kind==0&&forearm>.55){
        vec2 centre=vec2(.006,-.235+.010*(rest.z-.88)/.18);
        float fit=smoothstep(1.019,1.044,rest.z)*(1.-smoothstep(1.05,1.104,rest.z));
        rest.xy=mix(rest.xy,centre,.365*fit);
    }
    handSide=rest.y;
    relative=mat3(m)*rest+(m[3].xyz-eye);
    gl_Position=casting==1?light*m*vec4(rest,1.):(casting==2?light:vp)*vec4(relative,1.);
}
