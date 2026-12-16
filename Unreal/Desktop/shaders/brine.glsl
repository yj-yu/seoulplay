float random(vec2 p){
    vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float noise(vec2 p){
    vec2 i=floor(p),q=fract(p);
    q=q*q*(3.-2.*q);
    return mix(mix(random(i),random(i+vec2(1,0)),q.x),
               mix(random(i+vec2(0,1)),random(i+vec2(1,1)),q.x),q.y);
}
float streaks(vec2 p,float t){
    // Periodic refraction in a pair of crossing wave systems.
    mat2 r=mat2(.8,.6,-.6,.8);
    vec2 a=p*.83;
    a+=.39*sin((r*a)*2.73+vec2(.5,-.27)*t);
    vec2 m=r*a*2.84;
    a+=.097*cos(m.yx*3.25+vec2(.78,.54)*t);
    float b=sin(a.x*3.7+t*.52)+.75*sin(a.y*4.+t*.75);
    float c=cos(3.406*(a.x+1.5*a.y)-t*.43)+.57*sin(m.y*2.-.56*t);
    return .75/(1.+82.*b*b)+.35/(1.+61.*c*c);
}
