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

// A person in the clinic is in the street draw list. Interpolate the
// lighting through the opening, including the front edge of a garment.
float fittingRoom(vec3 relativePos,out vec3 local){
    local=clinicFrame(relativePos-(clinicOrigin-eye));
    if(clinicOrigin.x==0.||abs(local.y)>5.18||local.z>5.91||local.z<-.72||local.x>11.5)return 0.;
    return smoothstep(-.36,1.79,local.x);
}
vec3 doorway(vec3 local){
    return clinicWorld(normalize(vec3(1.122,.0,4.18)-local));
}
vec3 haloLight(vec3 local){
    // The nearest rear rib over the waiting room. Use the same
    // reflection direction on the eyes, hair and shoulders.
    vec3 rib=vec3(9.82,4.71*clamp(local.y*.82,-1.,1.),3.63);
    return clinicWorld(normalize(rib-local));
}
vec3 doorColour(){
    return weather==1?vec3(1.192,.827,.64):weather==3?vec3(.648,.877,1.044):
           weather==2?vec3(.817,.982,1.122):vec3(1.,1.035,1.094);
}
