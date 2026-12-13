in vec2 U;out vec4 frag;
uniform sampler2D frame,depth;
uniform vec3 front,across,up;
float linear(float h){return .18*4400./(4400.-h*4399.82);}
// Filter along a high-contrast edge without softening the instrument layer.
float luma(vec3 x){return dot(x,vec3(.299,.587,.114));}
vec3 resolve(vec2 uv,vec3 center){
    vec2 px=1./vec2(textureSize(frame,0));
    float tl=luma(texture(frame,uv+px*vec2(-1,1)).rgb);
    float tr=luma(texture(frame,uv+px).rgb);
    float bl=luma(texture(frame,uv-px).rgb);
    float br=luma(texture(frame,uv+px*vec2(1,-1)).rgb);
    float mid=luma(center);
    float low=min(mid,min(min(tl,tr),min(bl,br)));
    float high=max(mid,max(max(tl,tr),max(bl,br)));
    if(high-low<max(.018,.14*high))return center;
    vec2 axis=vec2(bl+br-tl-tr,tl+bl-tr-br);
    axis=clamp(axis/(min(abs(axis.x),abs(axis.y))+.03*(tl+tr+bl+br)+.007),vec2(-7),vec2(7))*px;
    vec3 a=(texture(frame,uv-axis/6.).rgb+texture(frame,uv+axis/6.).rgb)*.5;
    vec3 b=a*.5+.25*(texture(frame,uv-axis*.5).rgb+texture(frame,uv+axis*.5).rgb);
    return mix(center,luma(b)<low||luma(b)>high?a:b,.74);
}
void main(){
 float z=texture(depth,U).r;
 vec3 d=normalize(front+across*(U.x*2.-1.)+up*(U.y*2.-1.));
 vec3 a=texture(frame,U).rgb;
 if(z>.999999) a=sky(d);
 else {
    a=resolve(U,a);
    float len=linear(z),ao=0.;
    vec2 du=vec2(.5625,1.)*min(.015,5./len);
    for(int i=0;i<12;i++){
       float f=float(i)*2.4;
       vec2 u=U+vec2(cos(f),sin(f))*du*(.13+.073*float(i));
       float h=len-linear(texture(depth,u).r);
       ao+=smoothstep(.7,6.,h)*(1.-smoothstep(8.,40.,h));
    }
    a*=exp(-ao*.057);
 }
 if(weather==2){
    vec2 line=vec2(U.x+.127*U.y,U.y+time*1.53)*vec2(480.,10.);
    a+=.08*step(.963,hash(floor(line)))*smoothstep(.47,.5,fract(line.x));
 }
 vec2 texel=1./vec2(textureSize(frame,0));
 vec3 glow=vec3(0.);
 for(int j=0;j<12;j++){
    float t=float(j)*2.4;
    glow+=max(vec3(0),texture(frame,U+texel*vec2(cos(t),sin(t))*(1.+.65*float(j))).rgb-1.1);
 }
 a+=glow*.038;
 a*=1.04-.58*dot(U-.5,U-.5);
 a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14);
 frag=vec4(pow(clamp(a,0.,1.),vec3(.4545)),1.);
}
