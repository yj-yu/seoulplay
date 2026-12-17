#version 330
layout(location=0)in vec3 point;
layout(location=1)in vec3 normal;
layout(location=2)in vec3 chart;
out vec3 relative,normalWorld;
out vec2 uv;
flat out int finish;
uniform vec3 eye;
uniform mat4 model,vp;
void main(){
    // Keep the fine wire and the two sub-millimetre coatings in the
    // fitted head frame until after the world translation is removed.
    relative=mat3(model)*point+(model[3].xyz-eye);
    gl_Position=vp*vec4(relative,1.);
    normalWorld=mat3(model)*vec3(normal.x/dot(model[0].xyz,model[0].xyz),
                 normal.y/dot(model[1].xyz,model[1].xyz),normal.z/dot(model[2].xyz,model[2].xyz));
    uv=chart.xy;
    finish=int(chart.z+.5);
}
