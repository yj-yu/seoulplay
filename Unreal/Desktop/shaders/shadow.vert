#version 330
layout(location=0)in vec3 pos;
layout(location=1)in vec2 uv;
layout(location=3)in vec3 material;
uniform mat4 neck;
layout(location=4)in vec3 blink;
layout(location=5)in vec3 jaw;
layout(location=6)in vec3 smile;
layout(location=7)in vec3 roundLips;
layout(location=8)in vec3 brows;
layout(location=9)in vec3 press;
out vec2 U;
uniform float pressLips;
uniform vec2 tongue;
uniform vec3 ends,part,flutter;
uniform mat4 light,model;
uniform int posed;
uniform vec3 origin,action,detail;
void main(){
    U=uv;
    vec3 p=pos;
    if(posed==2){
        p+=ends*smile.x+part*smile.y+flutter*smile.z;
    }else if(posed==1){
        float opening=action.y;
        if(int(material.x+.5)==8){
            float tip=smoothstep(.054,.077,pos.x);
            float arch=(1.-tip)*smoothstep(.026,.048,pos.x);
            opening-=(opening+.116)*dot(tongue,vec2(tip,arch));
        }
        p+=(blink*action.x+jaw*opening+smile*action.z+roundLips*detail.x+brows*detail.y+press*pressLips)/6400.;
        if(material.z>0.)p=mix(p,p*mat3(neck),material.z);
    }
    gl_Position=light*vec4(mat3(model)*p+(model[3].xyz-origin),1.);
}
