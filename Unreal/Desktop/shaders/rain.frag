#version 330
in vec2 track;
in float energy,phase;
out vec4 frag;
void main(){
    // Smooth the sides and shutter ends of the moving drop.
    float width=exp(-3.9*track.x*track.x);
    float tip=1.-smoothstep(.46,1.,abs(track.y));
    float caustic=exp(-31.*pow(abs(track.y-.4+.6*phase),2.));
    float intensity=width*tip*(.72+.43*caustic)*energy;
    frag=vec4(intensity,0.,0.,0.);
}
