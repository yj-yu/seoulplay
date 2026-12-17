#version 330
layout(location=0)in vec3 position;
layout(location=1)in vec3 normal;
layout(location=2)in vec3 style;
uniform mat4 vp,joint[17];
uniform vec3 offset,tensionA,tensionB;
out vec3 N,relativePos,stud,rest;
out float bevel;
flat out int kind,index;
flat out float touch;
vec3 toStreet(vec3 local){
    return vec3(.35898202*local.x+.93334448*local.y,.93334448*local.x-.35898202*local.y,local.z);
}
void main(){
    kind=int(style.x+.5);
    index=int(style.y+.5);
    bevel=style.z;
    int finger=(index-2)/3;
    touch=index<2?.0:finger<3?tensionA[finger]:tensionB[finger-3];
    mat4 pose=joint[index];
    stud=(pose*vec4(position,1.)).xyz;
    rest=position;
    N=toStreet(mat3(pose)*normal);
    relativePos=offset+toStreet(stud);
    gl_Position=vp*vec4(relativePos,1.);
}
