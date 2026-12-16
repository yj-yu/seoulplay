#version 330
uniform int design;
uniform vec3 extent;
uniform sampler2D paper;
in vec3 point,normal;
flat in int layer;
out vec4 frag;
void main(){
    vec2 at=.5-.5*point.yz;
    vec2 base=vec2(512+(design%2)*256,(design/2)*384);
    vec2 pixel=base+vec2(8.5)+at*vec2(239.,367.);
    vec2 footprint=fwidth(pixel);
    float level=clamp(log2(max(1.,max(footprint.x,footprint.y))),0.,4.);
    vec3 ink=textureLod(paper,pixel/vec2(2048.,4096.),level).rgb;
    vec2 dist=extent.yz*(1.-abs(point.yz));
    float lip=min(dist.x,dist.y);
    float edge=1.-smoothstep(.0001,.0036,lip);
    float bind=1.-smoothstep(.0008,.0021,abs((1.-point.y)*extent.y-.009));
    bool spine=design==1||design==7||design==8||design==10||design==12;
    float gut=spine?1.-.38*bind:1.;
    float fingers=exp(-120.*dist.x-12.*abs(point.z))*.31;
    vec3 pigment=ink*ink*gut*(1.-fingers);
    if(layer>1) pigment=mix(vec3(.62,.52,.38),pigment,.12+.88*smoothstep(.63,.9,abs(point.x)));
    float light=.27+.64*max(0.,dot(normal,normalize(vec3(.31,-.27,.78))));
    vec3 key=vec3(1.15,1.,.84)*(light+.021*edge);
    frag=vec4(pigment*key+edge*vec3(.034,.024,.015),1.);
}
