#version 330
uniform mat4 vp,model;
uniform vec3 eye,extent;
out vec3 point,normal;
flat out int layer;
void main(){
    const vec2 corners[6]=vec2[6](vec2(-1.,-1.),vec2(1.,-1.),vec2(1.,1.),
                                  vec2(-1.,-1.),vec2(1.,1.),vec2(-1.,1.));
    layer=gl_VertexID/6;
    int a=layer/2;
    float side=layer%2==0?1.:-1.;
    point=vec3(0.);
    normal=vec3(0.);
    normal[a]=side;
    point[a]=side;
    vec2 xy=corners[gl_VertexID%6];
    point[(a+1)%3]=xy.x*side;
    point[(a+2)%3]=xy.y;
    normal=normalize(mat3(model)*normal);
    vec3 p=mat3(model)*(point*extent)+(model[3].xyz-eye);
    gl_Position=vp*vec4(p,1.);
}
