#version 330
uniform vec3 eye;
uniform mat4 vp;
uniform int tower;
layout(location=0) in vec3 pos;
layout(location=1) in vec2 detail;
layout(location=2) in vec4 paint;
flat out int scheme;
layout(location=3) in vec4 crest;
layout(location=4) in vec4 axes;
out vec3 delta,normal,base;
out vec2 uv;
out float aboveStreet;
flat out int material;
flat out float seed;

vec3 roofPaint(float id){
    const int paint[16]=int[16](0xacaea8,0x68937e,0x87a598,0x959697,0xa1998e,0x666a68,
                               0xa26452,0x806150,0x484852,0x849397,0x484e56,0x3c648d,
                               0x6e8963,0x766e61,0xcdcdca,0x523f39);
    int packedValue=paint[(int(id)>>3)&15];
    vec3 c=vec3(packedValue>>16,(packedValue>>8)&255,packedValue&255)/255.;
    return mix(c,vec3(.48,.478,.463),.16);
}
void main(){
    vec3 p=pos;
    base=paint.bgr;
    scheme=tower==0?int(round(paint.a*255.)):0;
    uv=vec2(0.);
    aboveStreet=0.;
    normal=vec3(detail,1.);
    seed=0.;
    if(tower==0){
        material=detail.x>9.?1:detail.x<-15.?3:detail.x<-8.?2:0;
        if(material!=0)normal=vec3(0.,0.,1.);
        if(material==1)uv=detail;
    }else{
        // Only the two potentially visible walls and roof of an oriented
        // parcel are required. Work in metres so windows keep their scale.
        vec2 x=axes.xy,y=normalize(vec2(-x.y,x.x))*axes.z;
        vec2 sight=eye.xy-crest.xy;
        if(dot(x,sight)<0.)x=-x;
        if(dot(y,sight)<0.)y=-y;
        int face=gl_VertexID/6,id=gl_VertexID%6;
        vec2 q=vec2(id==1||id==2||id==4?1.:0.,id==2||id==4||id==5?1.:0.);
        float distanceXY=length(sight);
        float range=crest.w>=90.?16500.:crest.w>=50.?11900.:crest.w>=24.?8760.:crest.w>=12.?5890.:3800.;
        float height=crest.w*(1.-smoothstep(.67*range,range,distanceXY));
        vec3 roof=vec3(crest.xy,crest.z-crest.w+height);
        aboveStreet=height;
        seed=dot(crest.xy,vec2(.00313,.00523));
        bool offices=axes.w>=128.;
        float variation=fract(seed*17.);
        base=mix(vec3(.65,.627,.585),vec3(.895,.862,.81),variation);
        if(offices)base=mix(vec3(.326,.404,.481),vec3(.633,.691,.718),variation);
        if(face==0){
            p=roof+vec3((2.*q.x-1.)*x+(2.*q.y-1.)*y,0.);
            material=4;
            normal=vec3(0.,0.,1.);
            base=roofPaint(axes.w);
        }else{
            vec2 n=face==1?x:y;
            vec2 edge=face==1?y:x;
            vec2 corner=n+(2.*q.x-1.)*edge;
            p=roof+vec3(corner,-q.y*(height+9.));
            aboveStreet-=q.y*(height+9.);
            normal=vec3(normalize(n),0.);
            material=offices?6:5;
            uv=vec2(2.*length(edge)*q.x,q.y*(height+9.));
        }
    }
    delta=p-eye;
    vec4 clip=vp*vec4(delta,1.);
    // Reuse the physical lens but spend the depth range on the far city.
    const float nearPlane=7.,farPlane=39000.;
    clip.z=((farPlane+nearPlane)*clip.w-2.*farPlane*nearPlane)/(farPlane-nearPlane);
    gl_Position=clip;
}
