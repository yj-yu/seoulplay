#version 330
// A stationary world-space volume per size band. Wrap only outside the
// visible sphere. A turn or an orbit changes parallax, not the drop seeds.
uniform mat4 vp;
uniform vec3 eye,across,up,travel;
uniform float time,viewport,focus;
uniform int indoors,covers,drops;
uniform mat4 canopies[16],heels[12];
uniform int footfalls;
out vec2 track;
out float energy;
out float phase;
uint mixBits(uint x){
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    x *= 0x846ca68bu;
    return x ^ (x >> 16u);
}
float random(uint k){return float(mixBits(k)>>8u)*(1./16777216.);}

// The sky solver already rasterizes a world-space height field. Trace the
// fall line, not the eye ray. A drop can enter under the windy edge of an
// awning but it cannot keep falling through the middle of the same roof.
uniform sampler2D skyline;
uniform vec3 rainGrid; // camera minus map centre in metres, inverse cell width
vec3 levels(vec2 p){
    ivec2 cell=ivec2(floor(p*rainGrid.z))+textureSize(skyline,0)/2;
    return texelFetch(skyline,cell,0).rgb-128.;
}
bool intercepted(vec3 p,vec3 v,uint seed){
    if(rainGrid.z==0.)return false;
    vec2 xy=p.xy+rainGrid.xy;
    float z=p.z+eye.z;
    vec2 lean=v.xy/v.z;
    vec3 close=levels(xy+.62*lean);
    float roof=max(close.r,close.g)-z;
    if(roof>.012){
        if(roof<1.1)return true;
        // Confirm against the upwind surface. A facade beside the drop
        // may rise far above the roof that is doing the shielding.
        float reach=min(roof,9.);
        vec3 upwind=levels(xy+reach*lean);
        if(max(upwind.r,upwind.g)>=z+reach-.18)return true;
    }
    // Holes in a crown let part of the rain through. Choose per seed so
    // motion of the camera does not switch a bead on and off.
    return close.b>z+.12&&random(seed+20u)<.55;
}

void main(){
    const vec2 corners[6]=vec2[6](vec2(-1.,-1.),vec2(1.,-1.),vec2(1.,1.),
                                   vec2(1.,1.),vec2(-1.,1.),vec2(-1.,-1.));
    track=corners[gl_VertexID%6];
    int i=gl_VertexID/6;
    uint seed=uint(i*7+257);
    float radius=i<4096?6.:i<10240?17.:41.;
    float span=2.*radius;
    vec3 origin=span*vec3(random(seed),random(seed+1u),random(seed+2u));
    float size=random(seed+3u);
    float terminal=4.9+3.2*size;
    vec3 velocity=vec3(.48+random(seed+4u)*.39,.21,-terminal);
    // Reduce the eye before subtraction to retain centimetre detail at
    // the edge of the 25-district world.
    vec3 pos=mod(origin+velocity*time-mod(eye,span)+radius,span)-radius;
    float blend=1.;
    bool runoff=i>=drops;
    int hit=i-drops-8*covers;
    if(hit>=0){
        // Short spray from the planted heel, biased out to the sides of
        // the sole. Small secondary beads leave later and have less lift.
        mat4 stepData=heels[min(hit/16,footfalls-1)];
        vec3 along=stepData[1].xyz;
        vec3 side=vec3(-along.y,along.x,0.)*((hit%2==0)?-1.:1.);
        float force=stepData[1].w;
        float age=stepData[0].w-.026*random(seed+5u);
        float lift=(.63+.93*size)*force;
        float height=age*(lift-4.905*age);
        vec3 outward=side*(.31+.74*random(seed+1u))+along*(random(seed+2u)-.39);
        pos=stepData[0].xyz+side*.049+along*(.21*random(seed+4u)-.058);
        pos+=outward*force*age+vec3(0.,0.,height);
        velocity=outward*force+vec3(0.,0.,lift-9.81*age);
        blend=age<0.?0.:smoothstep(-.004,.012,height)*1.28;
    }else if(runoff){
        // Every brass tip has its own discharge period. Gravity acts
        // after the bead detaches. Only release water near a real canopy.
        int item=i-drops;
        float a=(float(item%8)+.5)*.7853981634;
        vec3 tip=vec3(.662*cos(a),.662*sin(a),.593);
        float duration=.69+.8*random(seed+4u);
        float age=mod(time+duration*random(seed+6u),duration);
        float fall=min(age,.72);
        vec3 wind=vec3(.066,.019,0.);
        pos=(canopies[item/8]*vec4(tip,1.)).xyz+wind*fall-vec3(0.,0.,4.905*fall*fall);
        velocity=wind-vec3(0.,0.,9.81*fall);
        size=.89;
        blend=(1.-smoothstep(.52,.67,age))*smoothstep(.0,.04,age);
    }else{
        float reach=length(pos);
        blend=(1.-smoothstep(.81*radius,radius,reach))*smoothstep(radius*.205,radius*.36,reach);
    }
    float z=(vp*vec4(pos,1.)).w;
    if(indoors!=0)blend*=smoothstep(8.,14.,z);
    energy=0.;
    phase=0.;
    gl_Position=vec4(-4.,-4.,1.,1.);
    if(z<.60||blend<.003)return;
    if(!runoff&&intercepted(pos,velocity,seed))return;
    if(!runoff&&z<17.){
        // Follow the fall line back up to each moving sheet. Keep the
        // canopy's dry volume distinct from camera-depth occlusion.
        for(int k=0;k<covers;k++){
            mat4 umbrella=canopies[k];
            vec3 center=umbrella[3].xyz+.82*umbrella[2].xyz;
            float gap=center.z-pos.z;
            if(gap<0.||gap>2.42)continue;
            vec2 at=pos.xy-center.xy-velocity.xy*(gap/terminal);
            float r2=dot(at,at);
            if(r2<.417*dot(umbrella[0].xyz,umbrella[0].xyz)&&gap>.49*r2)return;
        }
    }
    vec3 streak=(velocity-travel)*(.0078+.0032*size);
    vec3 right=across*dot(streak,up)-up*dot(streak,across);
    right*=inversesqrt(max(1.e-14,dot(right,right)));
    float pixel=z/viewport;
    float width=hit>=0?.0021+.0032*size:.0022+.0013*size;
    float blur=focus>0.?min(2.5,1.05*abs(1.-focus/z)):0.;
    float extent=max(width,pixel*1.03)+pixel*blur;
    vec3 q=pos+track.y*streak+right*(track.x*extent);
    gl_Position=vp*vec4(q,1.);
    phase=random(seed+5u);
    energy=blend*(.076+.23*size)*min(1.,width/extent);
}
