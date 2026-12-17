// A wave of air moving NE across the district, sampled in world space.
// Both depth passes and all colour views evaluate the same displacement.
// The broad sweep travels through the wood, the tips respond to ripples.
uniform vec3 grove;
uniform float time;
uniform int weather;
float crown(inout vec3 point, vec2 chart, float flex){
    if(chart.x<1.5 || grove.z<.5)return 1.;
    float distant=smoothstep(34.,49.,length(point.xy-grove.xy));
    if(chart.x>7.5)return distant;
    if(distant>=1.)return 0.;
    vec2 wind=vec2(.877,-.481);
    float fetch=dot(point.xy,wind);
    float front=time*1.38-.24*fetch+.065*point.z;
    float energy=(weather==2?1.68:weather==3?.61:1.)*(.73+.27*sin(front*.556));
    float stroke=.067+.057*sin(front)+.019*sin(time*2.47-.77*fetch+.73*point.z);
    float beat=.018*sin(time*3.93+dot(point,vec3(-1.2,2.1,1.7)));
    float flicker=.008*sin(time*9.17+dot(point,vec3(-6.43,3.75,5.26)));
    float loose=flex*flex;
    point.xy+=energy*flex*(wind*(stroke+beat*flex)+wind.yx*(beat+loose*flicker));
    point.z+=energy*loose*(.43*beat+flicker*1.43);
    return 1.-distant;
}
