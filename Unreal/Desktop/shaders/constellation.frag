#version 330
in vec2 disc;
flat in vec3 tint;
flat in float shade;
out vec4 frag;
void main(){
    float r=dot(disc,disc);
    float emission=1.19*exp(-4.24*r)+.068*exp(-.59*r);
    float cover=shade*(1.-smoothstep(.31,.95,r));
    vec3 radiance=tint*emission*mix(1.,exp(-3.2*r),shade);
    frag=vec4(radiance+cover*vec3(.018,.021,.024),cover);
}
