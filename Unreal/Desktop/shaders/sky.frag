in vec2 U;out vec4 frag;
uniform sampler2D frame,depth;
uniform float velocity,burst,focus;
uniform int film,indoors;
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
// Reflections use the depth and HDR colour already rendered for this eye.
// Walk in screen space with perspective-correct depth, then refine a crossing.
// Off-screen and occluded rays keep the analytic sky reflection.
vec3 reflectedScene(vec3 base,vec3 ray,float z,float surface){
    if(surface>=.99 || ray.z>-.012 || z>320.)return base;
    bool water=surface<0.;
    vec3 origin=ray*(z/dot(ray,front));
    vec2 p=origin.xy+eye.xy;
    vec2 wave=vec2(noise(p*1.9),noise(p*vec2(1.2,2.7)+time*.26))-.5;
    vec3 r=reflect(ray,normalize(vec3(wave*(water?.078:.016),1.)));
    vec3 end=origin+r*(water?550.:155.);
    float farZ=dot(end,front);
    if(farZ<z+.1)return base;
    vec2 delta=.5*vec2(dot(end,across)/dot(across,across),dot(end,up)/dot(up,up))/farZ+.5-U;
    float start=1./z, stop=1./farZ, prev=0.;
    for(int i=1;i<=32;i++){
        float t=float(i)/32.;
        vec2 q=U+t*delta;
        if(any(greaterThan(abs(q-.5),vec2(.499))))break;
        float gap=1./mix(start,stop,t)-linear(textureLod(depth,q,0.).x);
        if(gap>=0.){
            // Reject foreground silhouettes, including the roof of the player's vehicle.
            float lo=prev,hi=t;
            for(int k=0;k<6;k++){
                float mid=.5*(lo+hi);
                vec2 sampleUV=U+delta*mid;
                if(1./mix(start,stop,mid)>linear(textureLod(depth,sampleUV,0.).x))hi=mid;
                else lo=mid;
            }
            q=U+delta*hi;
            float along=1./mix(start,stop,hi);
            float residual=along-linear(textureLod(depth,q,0.).x);
            if(residual>.24+along*.021 || along-z<.17)break;
            float edge=1.-smoothstep(.41,.5,max(abs(q.x-.5),abs(q.y-.5)));
            float amount=edge*abs(surface)*(1.-smoothstep(.52,.92,-ray.z));
            vec3 hit=textureLod(frame,q,0.).rgb;
            vec2 blur=vec2(.00038,.00135);
            hit=.52*hit+.24*(textureLod(frame,q-blur,0.).rgb+textureLod(frame,q+blur,0.).rgb);
            return mix(base,base*.39+min(hit,vec3(4.)),amount);
        }
        prev=t;
    }
    return base;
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
    float surface=texelFetch(frame,ivec2(gl_FragCoord.xy),0).a;
    a=reflectedScene(a,d,len,surface);
    a*=exp(-ao*.057);
    // Short radial shutter, depth-aware so the car and instruments stay crisp.
    float shutter=(.022*smoothstep(17.,52.,velocity)+.024*burst)*smoothstep(.15,.56,length(U-.5));
    if(shutter>.0008 && !(abs(U.x-.5)<.19&&U.y<.45&&len<10.)){
        vec3 sum=vec3(0.);float weight=.01;
        for(int i=1;i<=6;i++){
            vec2 q=U-(U-vec2(.5,.46))*shutter*float(i)/6.;
            float same=1.-smoothstep(.6,5.,abs(linear(textureLod(depth,q,0.).x)-len));
            sum+=textureLod(frame,q,0.).rgb*same;
            weight+=same;
        }
        a=mix(a,sum/weight,clamp(shutter*24.,0.,.66)*smoothstep(0.,3.,weight));
    }
 }
 // Background defocus in face-to-face conversations. Reject foreground taps
 // to keep the silhouette of the person in focus against bright shop windows.
 if(focus>0. && z<.999999){
    float blur=smoothstep(focus+.65,focus+9.,linear(z));
    if(blur>0.){
        vec2 radius=vec2(.003,.0053)*blur;
        vec3 sum=a;
        float count=1.;
        for(int i=1;i<=21;i++){
            float f=float(i)*2.39996;
            vec2 q=U+radius*sqrt(float(i)/21.)*vec2(cos(f),sin(f));
            float h=textureLod(depth,q,0.).r;
            if(h>.999999 || linear(h)<focus+.5)continue;
            sum+=textureLod(frame,q,0.).rgb;
            count+=1.;
        }
        a=mix(a,sum/count,.87*blur);
    }
 }
 if(weather==2 && (indoors==0 || linear(z)>10.)){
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
 if(weather==3){
    vec3 halo=vec3(0.);
    for(int i=1;i<=16;i++){
        float t=float(i)*2.4;
        vec2 v=texel*vec2(cos(t),sin(t))*(1.1+float(i)*1.36);
        halo+=min(vec3(4.),max(vec3(0.),texture(frame,U+v).rgb-.54));
    }
    a+=halo*.013;
 }
 a*=1.04-.58*dot(U-.5,U-.5);
 a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14);
 if(film==1)a=vec3(luma(a))*vec3(1.03,1.,.97);
 if(film==2)a=a*vec3(1.14,1.,.79)+vec3(.021,.012,.014);
 frag=vec4(pow(clamp(a,0.,1.),vec3(.4545)),1.);
}
