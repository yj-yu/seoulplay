#version 330
uniform float seconds;
uniform int recovered;
uniform vec3 vantage;
uniform int ocean;
uniform vec3 eye;
uniform mat4 vp;
out vec3 light;
float hash1(float x){
    float y=fract(x*.1831);
    y*=y+4.39;
    return fract(y*(y+23.947));
}

// Tapered silver bodies and forked tails travel on neighbouring streamlines.
// Head direction and the flash on a turning flank come from the same curve.
vec3 shoal(float s,float id,float lane){
    float depth=hash1(id*1.71+33.);
    float phase=lane*5.8+seconds*.41;
    float lean=sin((ocean!=0?.53855874:.51)*s+phase);
    float row=cos((ocean!=0?.35903916:.37)*s+lane*2.1);
    return vec3(s,-1.46-4.82*depth+row,
                -2.56+lane*1.78+.66*lean+.9*row+(.38+.77*lane)*hash1(id+.62));
}
void main(){
    float id=float(gl_InstanceID)+.21;
    float a=hash1(id),b=hash1(51.+id);
    float lane=gl_InstanceID<86?0.:1.;
    float x=fract(.1+.94*a+seconds*(ocean!=0?.015:.033)+lane*.24)*35.-17.5;
    vec3 centre=shoal(x,id,lane);
    vec3 tangent=normalize(shoal(x+.01,id,lane)-centre);
    vec3 across=normalize(cross(vec3(0.,0.,1.),tangent));
    vec3 up=cross(tangent,across);
    const vec2 profile[7]=vec2[7](vec2(.65,0.),vec2(.37,.78),vec2(.12,1.),vec2(-.27,.53),
                                  vec2(-.44,.15),vec2(-.65,.74),vec2(-.57,0.));
    int i=gl_VertexID;
    int k=i/36+int(i%6==1||i%6==2||i%6==4);
    float alpha=(float((i/6)%6)+float(i%6==2||i%6==4||i%6==5))*1.04719755;
    vec2 ring=vec2(cos(alpha),sin(alpha));
    vec2 rib=profile[k];
    float turn=sin(14.4*seconds+id*35.+rib.x*3.1);
    float bend=.29*min(rib.x,.0)*turn;
    vec3 position=centre+(.154+.247*b)*(rib.x*tangent+(.087*ring.x*rib.y+bend)*across+.163*ring.y*rib.y*up);
    float f=.38+.62*max(.0,ring.y);
    vec3 dye=recovered==2?vec3(1.23,.432,.10):vec3(.404,.806,.879);
    light=mix(vec3(.012,.057,.091),dye,(.09+f)*(.283+.463*b));
    light+=vec3(1.14,.95,.68)*pow(max(0.,cos(turn+x*.8+b*57.6)),11.)*f*.79;
    if(lane>.5)light*=.51;
    if(ocean!=0){
        // Swim around the perimeter instead of teleporting at the edge
        // of the screen. Each shoal closes exactly at the wrap.
        float angle=position.x*.17951958;
        float rad=7.3-position.y+(lane>.5?3.1:.0);
        position=vec3(rad*sin(angle),-rad*cos(angle),3.27+position.z+lane*2.81+.29*cos(3.*angle));
        gl_Position=vp*vec4(position-eye,1.);
        return;
    }
    vec2 screen=(position.xz-vantage.xy*position.y*.41)*22./(22.-position.y);
    gl_Position=vec4(screen/vec2(9.24,5.20),-position.y/14.,1.);
}
