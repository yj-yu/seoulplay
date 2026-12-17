#version 330
in vec3 relative,axis,uv;
in vec4 shade;
uniform int weather;
uniform vec3 sun;
out vec4 frag;
void main(){
    float z=length(relative);
    vec3 v=-relative/max(.001,z);
    vec3 n=axis*inversesqrt(max(.000001,dot(axis,axis)));
    if(dot(n,v)<0.)n=-n;
    float facing=clamp(dot(v,n),0.,1.);
    float edge=pow(1.-facing,2.);
    float top=.48*n.z+.52;
    vec3 base=pow(shade.rgb,vec3(2.15));
    float sheen=.0;
    if(abs(uv.z-1.)<.01){
        float r=abs(uv.x),pitch=uv.y-.216*r+.067*r*r;
        float thin=1.-smoothstep(.003,.021,fwidth(pitch));
        float barbs=.49*cos(282.*pitch)+.43*sin(411.*pitch)+.08*cos(167.*pitch+1.);
        float line=1.-smoothstep(.0,.06+fwidth(r),r);
        base*=.83+.24*uv.y+.063*thin*barbs+.073*r;
        base+=vec3(.121,.107,.094)*line*(1.-uv.y)*thin;
        sheen=.079+.21*thin*line;
    }else if(abs(uv.z-2.)<.01){
        vec2 f=uv.xy*vec2(12.,9.);
        float fine=1.-smoothstep(.21,.54,length(fwidth(f)));
        f.y+=.5*mod(floor(f.x),2.);
        float h=fract(f.x+.54*pow(abs(fract(f.y)-.5),2.));
        base*=.989+.112*(h-.23)*fine;
        sheen=.025*max(.0,n.z);
    }else if(abs(uv.z-3.)<.01){
        float ridge=abs(abs(uv.y-.5)-.25);
        float edgeWidth=fwidth(uv.y);
        base*=.63+.37*smoothstep(.006,.03+edgeWidth,ridge);
        base*=1.-.71*smoothstep(.73,1.,uv.x);
    }
    vec3 sky=weather==3?vec3(.138,.199,.31):weather==2?vec3(.29,.332,.41):vec3(.39,.463,.59);
    vec3 key=weather==3?vec3(.5,.736,.75):weather==2?vec3(.41,.418,.443):
          weather==1?vec3(2.04,1.21,.609):vec3(1.64,1.55,1.38);
    float sunlight=dot(sun,n);
    float soft=max(0.,(sunlight+.131)/1.131)+max(0.,-sunlight)*.18;
    vec3 light=sky*(.52+.6*top)+key*soft;
    // The lamps under the arc graze the underside of the wing.
    vec3 below=weather==3?vec3(.526,.329,.183):vec3(.29,.271,.253);
    vec3 color=base*(light+below*(1.-top));
    color+=edge*sky*(.047+.135*base);
    color+=key*sheen*pow(max(.0,dot(v,reflect(-sun,n))),13.)*.67;
    color+=shade.w*shade.rgb;
    float fade=smoothstep(260.,512.,z);
    frag=vec4(mix(color,sky,fade*.64),1.);
}
