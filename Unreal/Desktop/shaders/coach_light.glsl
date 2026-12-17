// Receiver mask in the camera-relative frame. Buses occupy an outdoor
// pass, so their lighting must never leak to pedestrians beyond the shell.
uniform vec3 coachCentre,coachForward;
float headliner(vec3 fragment){
    if(coachForward.z<.5)return 0.;
    vec3 d=fragment-coachCentre;
    float along=dot(d.xy,coachForward.xy);
    float across=dot(d.xy,vec2(-coachForward.y,coachForward.x));
    return (1.-smoothstep(1.15,1.32,abs(across)))*
        (1.-smoothstep(4.46,4.78,abs(along)))*
        (1.-smoothstep(2.61,2.78,d.z))*smoothstep(.12,.36,d.z);
}
