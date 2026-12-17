#version 330
// Model a bell as concentric meridians, with a cuff folded back under the
// rim, four frilled arms and twenty-two streaming oral filaments.
// Changes in the rhythm drive a contraction wave from the centre out.
uniform float seconds;
uniform vec3 hit,activeNotes,eye;
uniform mat4 vp;
uniform int solo;
out vec3 point;
out vec3 light;
out vec3 chart;
out float intensity;
flat out int part;
const float tau=6.283185307;
const vec2 decks[3]=vec2[3](vec2(-4.39,.19),vec2(.0,-4.43),vec2(4.39,.19));
const vec3 tones[3]=vec3[3](vec3(1.,.36,.236),vec3(.146,.81,1.),vec3(1.,.671,.151));
float hash(float x){return fract(1931.97131*sin(x*.719));}
vec2 arc(float a){return vec2(cos(a),sin(a));}
void main(){
    int item=gl_InstanceID;
    int k=item%3;
    bool small=item<3;
    float strength=activeNotes[k];
    if(strength<=0.){
        gl_Position=vec4(2.,2.,2.,1.);
        return;
    }
    float seed=float(item)*2.91+1.03;
    float t=seconds;
    float a=sin(t*.87+seed);
    float beat=hit[k];
    float bounce=.55+.34*sin(3.17*t+seed)+.12*beat;
    float cycle=t*2.9+seed;
    float tilt=small?.074*a:.25*sin(t*.53+seed);
    vec3 base=vec3(decks[k],1.745+.046*a+.029*bounce);
    float size=.236;
    if(!small){
        float ring=.716+4.73*hash(seed)+t*.027;
        float r=8.36+hash(seed+.7)*5.32;
        base=vec3(arc(ring-1.57)*r,2.941+3.51*hash(43.+seed)+.6*a);
        size=.339+.413*hash(9.47+seed);
    }
    vec3 p;
    int idx=gl_VertexID/6;
    int corner=gl_VertexID%6;
    float u=corner==1||corner==2||corner==4?1.:0.;
    float v=corner==2||corner==4||corner==5?1.:0.;
    // 80 meridians, 25 parallels. Sine latitude keeps triangles
    // concentrated around the closely-spaced folds of the bottom lip.
    if(idx<2000){
        part=0;
        float angle=tau*(float(idx%80)+u)/80.;
        float h=(float(idx/80)+v)/25.;
        float phi=h*2.048;
        float pleat=sin(angle*(k==1?12.:8.)+sin(h*3.+seed));
        float pull=.073*cos(cycle-2.1*h)+.063*beat;
        float radius=sin(phi)*(1.-pull+pleat*.046*h*h);
        float z=cos(phi)*(.78+pull+.04*float(k))+.051*pleat*h*h;
        z-=.066*pow(max(0.,sin(20.*angle)),2.)*h*h;
        p=vec3(arc(angle)*radius,z);
        chart=vec3(arc(angle),h);
    }else{
        int tile=idx-2000;
        part=tile<832?1:2;
        bool ribbon=part==1;
        float strand=ribbon?float(tile/208):float((tile-832)/37);
        float s=ribbon?(float((tile/4)%52)+v)/52.:(float((tile-832)%37)+v)/37.;
        float root=ribbon?(strand+.25)*tau/4.:strand*tau/22.;
        float across=ribbon?(float(tile%4)+u)*.25:u;
        float curve=root+.43*sin(cycle*.613-4.*s)+s;
        vec2 radial=arc(curve);
        vec2 side=vec2(-radial.y,radial.x);
        float flare=sin(s*29.+cycle*.44+4.*across);
        float lean=smoothstep(.0,.7,s);
        float w=ribbon?.255*(1.-s*.66)*(1.+.28*flare):.018*(1.-.86*s);
        float r=ribbon?.21+.13*s:.789-.074*bounce;
        p.xy=radial*(r+.14*sin(13.6*s+.31*strand-cycle)*lean);
        if(ribbon)p.xy+=radial*(flare*.09);
        p.xy+=side*((2.*across-1.)*w);
        p.xy+=lean*vec2(.22*cos(4.3*s-t*1.1),.14*a);
        float bottom=small?2.44:2.99;
        float drop=ribbon?2.02:mix(1.31,bottom,hash(strand+seed));
        p.z=-(ribbon?.04:.257)-s*drop+.031*flare;
        chart=vec3(across,strand,s);
    }
    float c=cos(tilt),s=sin(tilt);
    p.xz=mat2(c,s,-s,c)*p.xz;
    point=base+p*size;
    light=tones[k];
    float energy=.85+.62*beat;
    intensity=energy*strength*(small?(solo==k?1.22:.88):.37);
    gl_Position=vp*vec4(point-eye,1.);
}
