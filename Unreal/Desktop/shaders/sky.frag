in vec2 U;
layout(location=0) out vec4 frag;
layout(location=1) out vec4 middleLayer;
uniform sampler2D middleField;
uniform vec3 front,across,up,poolAxis;
uniform sampler2D riverStars;
uniform sampler2D frame,depth,background,streaks;
uniform int precipitating;
uniform sampler2D lightSpill;
uniform int lightPass;
uniform int resolveEdges;
uniform sampler2D sharpEdges;
uniform vec2 edgeOrigin;
uniform float rainClock;
uniform mat4 heels[12];
uniform int footfalls;
uniform int filterStage;
uniform sampler2DShadow shadow;
// Integrate single scattering only where the eye ray passes through
// sunlight. The same depth map shadows the shafts and the geometry.
vec3 sunMist(vec3 ray,float z){
    float reach=min(125.,z/max(.1,dot(ray,front)));
    float mu=max(0.,dot(ray,sun));
    if(reach<4.||mu<.22)return vec3(0.);
    vec3 start=(light*vec4(eye,1.)).xyz*.5+.5;
    vec3 delta=(light*vec4(ray*reach,0.)).xyz*.5;
    float phase=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
    float lit=0.;
    for(int i=0;i<12;i++){
        vec3 q=start+delta*((float(i)+phase)/12.);
        if(any(greaterThan(abs(q-.5),vec3(.499))))break;
        lit+=textureLod(shadow,q,0.);
    }
    return vec3(1.,.59,.26)*(.07*mu*mu+.48*pow(mu,12.))*(lit/12.)*skylightAt(eye+ray*reach*.5)*(1.-exp(-reach*.013));
}
uniform float velocity,burst,focus,exposure;
uniform int film,indoors,supersampled;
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
// One point impact per cell, with a dispersive inner ring. Keep the
// disturbance inside its cell. Independent seeds in the next life break
// up repeating wave trains. Optical footprint is in metres per pixel.
vec3 impact(vec2 grid,float spacing,float footprint){
    vec2 cell=floor(grid);
    float rate=.68+1.17*hash(cell+.71);
    float cycle=rainClock*rate+hash(cell+7.3);
    float age=fract(cycle)/rate;
    if(age>.53)return vec3(0.);
    vec2 key=cell+vec2(37.,19.)*mod(floor(cycle),251.);
    vec2 v=(fract(grid)-.5-.39*(vec2(hash(key),hash(key+3.1))-.5))*spacing;
    float dist=length(v);
    float radius=.21*age;
    float fade=smoothstep(0.,.065,age)*(1.-smoothstep(.12,.53,age))
              *(1.-smoothstep(.185,.30,dist/spacing));
    float edge=dist-radius;
    float width=.0047+footprint*.36;
    float u=edge/width;
    float w=(edge+.019)/width;
    float outer=exp(-u*u);
    float inner=exp(-w*w)*smoothstep(.09,.22,age)*.54;
    float strength=fade*(.0047/width);
    return vec3(v/max(.001,dist)*((outer*u+inner*w)*.107),outer+.52*inner)*strength;
}
// A camera mirrored below the nearest surface sees traffic, shopfronts
// and building tops that are occluded or off-screen in the main view.
// Blend back to screen tracing on ramps, kerbs and stacked overpasses.
uniform vec3 wetPlane;
uniform sampler2D wetCity;
vec4 mirroredRoad(vec3 ray,vec3 origin,vec2 tilt,float surface,float z,float clarity){
    if(wetPlane.z<=0.||z>102.||surface<.012)return vec4(0.);
    float distance=length(wetPlane);
    vec3 n=wetPlane/distance;
    float away=abs(dot(origin,n)+distance);
    float support=.074+.0065*z;
    float weight=(1.-smoothstep(support,support*2.82,away))*(1.-smoothstep(39.,102.,z));
    if(weight<.002)return vec4(0.);
    // Map the perturbed ray back to the reflected film. A local wave
    // affects the part of the ray after the bounce, not the camera leg.
    vec3 d=reflect(reflect(ray,normalize(n+vec3(tilt,0.))),n);
    d=mix(ray,d,.62);
    vec2 q=.5+.5*vec2(dot(d,across)/dot(across,across),dot(d,up)/dot(up,up))/max(.01,dot(d,front));
    weight*=1.-smoothstep(.488,.501,max(abs(q.x-.5),abs(q.y-.5)));
    float rough=1.-smoothstep(.043,.423,surface);
    vec2 spread=vec2(.00092,.00245)*(.52+1.48*rough+.88*(1.-clarity));
    vec4 tap=textureLod(wetCity,q,0.)*.32;
    vec2 d1=spread*vec2(.56,.67),d2=spread*vec2(-.46,1.23);
    tap+=.17*(textureLod(wetCity,q+d1,0.)+textureLod(wetCity,q-d1,0.)
             +textureLod(wetCity,q+d2,0.)+textureLod(wetCity,q-d2,0.));
    // The base material already contains the prefiltered sky term.
    // No reflected geometry means that term should be left alone.
    float a=clamp(tap.a,0.,1.);
    return vec4(tap.rgb/max(.05,a),weight*a);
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
    float pitch=z*2.*length(up)/float(textureSize(frame,0).y);
    float span=pitch/max(.014,-ray.z);
    // Vanishing-point ripples become a rough, dimmer reflection. Suppress
    // near-ground rays that would immediately hit their own lane.
    float clarity=water?1.:1.-smoothstep(.083,.724,span);
    float slope=water?.078:mix(.020,.0035,smoothstep(.05,.45,surface))*clarity;
    vec2 tilt=wave*slope;
    if(precipitating!=0&&z<17.){
        float footprint=z*(2.*length(up)/float(textureSize(frame,0).y))/max(.15,-ray.z);
        if(footprint<.036){
            vec3 drop=impact(p/.36,.36,footprint)+impact(p/.281+5.41,.281,footprint);
            drop*=smoothstep(.09,.38,abs(surface))*(1.-smoothstep(.011,.036,footprint))
                  *(1.-smoothstep(11.,17.,z));
            for(int k=0;k<footfalls;k++){
                vec3 rel=origin-heels[k][0].xyz;
                if(dot(rel,rel)>.28||abs(rel.z)>.123)continue;
                vec2 axis=heels[k][1].xy;
                vec2 q=rel.xy-axis*(.048+.54*clamp(dot(axis,rel.xy)-.06,-.104,.125));
                float r=length(q);
                float age=heels[k][0].w;
                float strength=heels[k][1].w*(1.-smoothstep(.12,.54,age))
                              *smoothstep(.05,.34,abs(surface))*(1.-smoothstep(.018,.036,footprint));
                float a=(r-.06-.57*age)/(.014+footprint*.41);
                float frontWave=exp(-a*a);
                float backWave=exp(-pow(abs(a+2.95),2.))*.57;
                drop+=vec3(q/max(.002,r)*.145*(a*frontWave+(a+2.95)*backWave),
                           1.68*(frontWave+backWave))*strength;
            }
            tilt+=drop.xy;
            base+=drop.z*vec3(.045,.056,.061);
        }
    }
    vec3 r=reflect(ray,normalize(vec3(tilt,1.)));
    if(water && dot(poolAxis.xy,poolAxis.xy)>.5 && r.z>.0){
        // Sample the directions seen in a ripple, even if the source
        // lights are outside the lens. The pan follows the camera, not
        // the surface, so the reflection stays attached when walking.
        vec2 axes=vec2(dot(r.xy,vec2(-poolAxis.y,poolAxis.x)),dot(r.xy,poolAxis.xy));
        vec2 uv=vec2(atan(axes.x,axes.y),atan(r.z,max(.0001,length(axes))));
        uv=uv*vec2(1.,4.)/6.2831853+vec2(.5,0.);
        vec3 stars=textureLod(riverStars,uv,clamp(.5+pitch*5.,.5,2.7)).rgb;
        float fade=(1.-smoothstep(246.,320.,z))*smoothstep(.006,.069,r.z);
        base+=stars*fade*(.11+.75*pow(1.+ray.z,3.));
    }
    if(!water&&r.z<.006)return base;
    vec4 town=vec4(0.);
    vec3 plate=base;
    if(!water){
        town=mirroredRoad(ray,origin,tilt,surface,z,clarity);
        float amount=surface*(.55+.45*clarity)*(1.-smoothstep(.52,.92,-ray.z));
        plate=mix(base,base*.37+min(vec3(4.),town.rgb),amount);
        if(town.a>.998)return plate;
    }
    vec3 end=origin+r*(water?550.:155.);
    float farZ=dot(end,front);
    if(farZ<z+.1)return mix(base,plate,town.a);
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
            if(!water){
                amount*=.27+.73*clarity;
                amount*=smoothstep(.013,.039,r.z)*(1.-smoothstep(79.,235.,z));
            }
            if(amount<.004)break;
            vec3 hit=textureLod(frame,q,0.).rgb;
            vec2 blur=vec2(.00038,.00135)*(water?1.:mix(3.1,.51,smoothstep(.05,.45,surface))+
                                          1.87*(1.-clarity));
            hit=.52*hit+.24*(textureLod(frame,q-blur,0.).rgb+textureLod(frame,q+blur,0.).rgb);
            return mix(mix(base,base*.39+min(hit,vec3(4.)),amount),plate,town.a);
        }
        prev=t;
    }
    return mix(base,plate,town.a);
}
// Reconstruct view space in metres (positive depth). Take the shorter
// neighbour on each axis so silhouettes don't produce false normals.
vec3 viewPoint(vec2 uv,float z){
    return vec3((uv*2.-1.)*vec2(length(across),length(up)),1.)*z;
}
vec3 neighbour(vec2 q){
    return viewPoint(q,linear(textureLod(depth,q,0.).r));
}
vec3 tangentAt(vec2 uv,vec3 p,vec2 stepUV){
    vec3 a=neighbour(uv+stepUV)-p,b=p-neighbour(uv-stepUV);
    return abs(a.z)<abs(b.z)?a:b;
}
float occlusion(float z,ivec2 pixel){
    vec2 px=1./vec2(textureSize(depth,0));
    // The output centre lies on a four-texel boundary in supersampling
    // mode. Match every tangent and spiral tap to the chosen depth sample.
    vec2 center=(vec2(pixel)+.5)*px;
    vec3 p=viewPoint(center,z);
    vec3 tx=tangentAt(center,p,vec2(px.x,0.)),ty=tangentAt(center,p,vec2(0.,px.y));
    vec3 normal=normalize(cross(ty,tx));
    float pixelWidth=2.*px.y*length(up)*z;
    float radius=clamp(.14*z,.14,1.65);
    float reach=min(84.,radius/pixelWidth);
    float sum=0.;
    // A stable spiral, biased towards small folds and shoe contact.
    for(int i=0;i<18;i++){
        float t=(float(i)+.5)/18.,a=float(i)*2.399963;
        vec2 uv=center+round((1.+reach*t*t)*vec2(cos(a),sin(a)))*px;
        if(any(greaterThan(abs(uv-.5),vec2(.5))))continue;
        vec3 delta=neighbour(uv)-p;
        float d2=dot(delta,delta);
        float bias=.00065+pixelWidth*.21;
        float horizon=max(0.,(dot(normal,delta)-bias)*inversesqrt(.000001+d2)-.075);
        sum+=horizon*(1.-smoothstep(0.,radius*radius,d2));
    }
    return exp(-.157*sum);
}
// Only take short-range scattered light from adjacent enamel samples.
// Coverage is stored in the spare HDR alpha interval [2.25,3].
vec3 enamelLight(vec3 sharp,float z,ivec2 pixel,float surface){
    ivec2 extent=textureSize(frame,0);
    float stepM=2.*length(up)*z/float(extent.y);
    if(stepM>.0018||surface<2.38)return sharp;
    vec3 center=texelFetch(frame,pixel,0).rgb;
    vec3 change=vec3(0.);
    float mass=1.;
    float spacing=max(1.,.00081/stepM);
    for(int i=0;i<8;i++){
        int index=i<4?i:i+1;
        ivec2 delta=ivec2(index%3-1,index/3-1);
        ivec2 tap=pixel+ivec2(round(vec2(delta)*spacing));
        if(any(lessThan(tap,ivec2(0)))||any(greaterThanEqual(tap,extent)))continue;
        vec4 neighbour=texelFetch(frame,tap,0);
        if(neighbour.a<=2.4)continue;
        float dz=linear(texelFetch(depth,tap,0).r)-z;
        float w=smoothstep(2.4,3.,neighbour.a)*exp(-dz*dz*173000.);
        change+=(neighbour.rgb-center)*w;
        mass+=w;
    }
    float amount=smoothstep(2.38,3.,surface)*(1.-smoothstep(.001,.0018,stepM));
    return max(vec3(.0),sharp+amount*change/mass*vec3(.54,.43,.35));
}
// Gather only visible skin in the linear HDR scene. The outer band is
// progressively warmer: red light travels farther than blue in skin.
// The support is in metres, independent of lens, resolution and SSAA.
vec3 skinLight(vec3 sharp,float z,ivec2 pixel,float amount){
    ivec2 extent=textureSize(frame,0);
    float stepM=2.*length(up)*z/float(extent.y);
    if(stepM>.0024)return sharp;
    vec3 center=texelFetch(frame,pixel,0).rgb;
    vec3 change=vec3(0.);
    vec3 mass=vec3(1.);
    for(int i=0;i<16;i++){
        float angle=float(i)*2.399963;
        float r=.00065+.00385*pow((float(i)+.5)/16.,1.43);
        ivec2 tap=pixel+ivec2(round(vec2(cos(angle),sin(angle))*(r/stepM)));
        if(any(lessThan(tap,ivec2(0)))||any(greaterThanEqual(tap,extent)))continue;
        vec4 adjacent=texelFetch(frame,tap,0);
        if(adjacent.a<=1.001||adjacent.a>2.)continue;
        float delta=linear(texelFetch(depth,tap,0).r)-z;
        float d2=dot(vec2(tap-pixel),vec2(tap-pixel))*stepM*stepM+.51*delta*delta;
        vec3 falloff=exp(-d2*vec3(164000.,509000.,1100000.));
        vec3 weight=falloff*(adjacent.a-1.);
        change+=(adjacent.rgb-center)*weight;
        mass+=weight;
    }
    float resolved=1.-smoothstep(.0014,.0024,stepM);
    vec3 bounced=sharp+change/mass*vec3(.386,.29,.207)*amount*resolved;
    return max(bounced,vec3(0.));
}

// Keep nearby silhouettes and characters sharp. The walking lens has
// a much smaller entrance pupil than the dedicated dialogue lens. Its
// circle of confusion stays under three pixels at 1080p, so it can read
// directly from the full-resolution HDR buffer without a mip chain.
uniform float streetFocus;
vec3 promenade(vec3 base,float range){
    if(streetFocus<=0. || range<streetFocus+.33)return base;
    float amount=1.-streetFocus/range;
    vec2 size=vec2(textureSize(frame,0));
    vec2 radius=.00275*amount*vec2(size.y/size.x,1.);
    vec3 sum=base;
    float total=1.;
    const vec2 spiral[10]=vec2[10](
        vec2(.263,.0),vec2(-.296,.271),vec2(.045,-.512),
        vec2(.36,.47),vec2(-.666,-.118),vec2(.63,-.414),
        vec2(-.211,.787),vec2(-.397,-.763),vec2(.881,.32),vec2(-.906,.384));
    for(int i=0;i<10;++i){
        vec2 uv=U+radius*spiral[i];
        float d=textureLod(depth,uv,0.).r;
        if(d>.999999)continue;
        float weight=smoothstep(streetFocus+.25,streetFocus+1.5,linear(d));
        weight*=1.-.033*float(i);
        sum+=textureLod(frame,uv,0.).rgb*weight;
        total+=weight;
    }
    return mix(base,sum/total,smoothstep(.022,.34,amount));
}

// The disc of confusion scales with inverse depth. Divide its footprint
// between the sharp sensor plane and two energy-conserving scatter layers.
// Do not use the depth at the destination pixel to change the blur kernel.
// Otherwise a single reed draws a sharp cutout in the bridge behind it.
float confusion(float z){
    float sharp=focus+min(.32,.14*focus);
    return smoothstep(.015,.92,1.-sharp/max(sharp,z));
}
float diffuseWeight(float amount){
    return smoothstep(.011,.249,amount);
}
void gatherField(vec3 d){
    ivec2 size=textureSize(frame,0);
    int stepSize=supersampled!=0?4:2;
    ivec2 corner=ivec2(U*vec2(size))-ivec2(stepSize/2);
    vec3 distant=vec3(0.),middle=vec3(0.);
    vec2 weight=vec2(0.);
    float skySamples=0.;
    // Keep atmospheric scattering in the layer that receives it. In
    // particular a close stem shouldn't shorten the sunbeam behind it.
    bool haze=weather==1&&indoors==0;
    float farDepth=125.*max(.1,dot(d,front));
    vec3 fogWeight=vec3(0.),fogDepth=vec3(0.);
    for(int y=0;y<stepSize;y++){
        for(int x=0;x<stepSize;x++){
            ivec2 pixel=clamp(corner+ivec2(x,y),ivec2(0),size-ivec2(1));
            float z=texelFetch(depth,pixel,0).x;
            float distanceZ=linear(z);
            float disc=confusion(distanceZ);
            float fraction=diffuseWeight(disc);
            if(fraction==0.)continue;
            float wide=smoothstep(.26,.99,disc);
            vec2 w=vec2(wide,1.-wide)*fraction;
            vec4 hdr=texelFetch(frame,pixel,0);
            if(z>.999999)skySamples+=w.x*(1.-clamp(hdr.a,0.,1.));
            vec3 radiance=clamp(hdr.rgb,vec3(0.),vec3(32.));
            distant+=w.x*radiance;
            middle+=w.y*radiance;
            if(haze){
                vec3 band=distanceZ<36.?vec3(w.x,0.,w.y):vec3(0.,w.x,w.y);
                fogWeight+=band;
                fogDepth+=band*min(distanceZ,farDepth);
            }
            weight+=w;
        }
    }
    if(skySamples>0.)distant+=skySamples*sky(d);
    if(haze){
        if(fogWeight.x>0.)distant+=fogWeight.x*sunMist(d,fogDepth.x/fogWeight.x);
        if(fogWeight.y>0.)distant+=fogWeight.y*sunMist(d,fogDepth.y/fogWeight.y);
        if(fogWeight.z>0.)middle+=fogWeight.z*sunMist(d,fogDepth.z/fogWeight.z);
    }
    float area=float(stepSize*stepSize);
    frag=vec4(distant,weight.x)/area;
    middleLayer=vec4(middle,weight.y)/area;
}

// A stationary low-discrepancy pupil. Off-axis discs contract along
// the radial direction as the front element starts to mask the iris.
vec4 pupil(sampler2D source,vec2 size,float radius,int count){
    vec2 axis=(U-.5)*vec2(1.18,.81);
    float mip=max(0.,log2(max(1.,radius*(1.61*inversesqrt(float(count))))));
    vec2 extent=radius/size;
    vec4 sum=vec4(0.);
    vec2 v=vec2(1.,0.);
    for(int i=0;i<count;i++){
        float t=(float(i)+.5)/float(count);
        vec2 point=v*sqrt(t);
        point-=axis*(.42*dot(point,axis));
        sum+=textureLod(source,U+extent*point,mip)*(1.08-.16*t);
        v=mat2(-.73736888,.67549029,-.67549029,-.73736888)*v;
    }
    return sum/float(count);
}
vec3 lensBlur(vec3 sharp,float fade,inout float inFocus){
    if(fade<.001)return sharp;
    vec2 size=vec2(textureSize(background,0));
    vec4 farLight=pupil(background,size,size.y*.0175,32);
    vec4 midLight=pupil(middleField,size,size.y*.0069,14);
    vec4 film=farLight+midLight;
    fade*=smoothstep(.004,.070,film.a);
    inFocus=1.-fade;
    return mix(sharp,film.rgb/max(.0001,film.a),fade);
}

// Steam above the two servings, integrated only inside a 40 cm volume.
// The scene depth clips each ray at a hand, bowl rim or the table.
uniform vec3 brothOrigin;
vec3 steam(vec3 inputColor,vec3 ray,float distanceLimit){
    if(brothOrigin.x==0.)return inputColor;
    float optical=0.;
    for(int bowl=0;bowl<2;bowl++){
        float side=bowl==0?-1.:1.;
        vec3 root=brothOrigin+vec3(.19*side,-1.96-.244*side,.939);
        vec3 origin=eye-root;
        vec3 delta=origin-vec3(.0,.0,.194);
        float nearest=-dot(delta,ray);
        float chord=.246*.246-dot(delta,delta)+nearest*nearest;
        if(chord<=0.)continue;
        float halfRange=sqrt(chord);
        float near=max(0.,nearest-halfRange);
        float far=min(distanceLimit,nearest+halfRange);
        if(far<=near)continue;
        float dt=(far-near)/11.;
        float t=rainClock+3.7*side;
        for(int j=0;j<11;j++){
            vec3 p=origin+ray*(near+(float(j)+.5)*dt);
            if(p.z<=0.||p.z>=.396)continue;
            vec2 drift=vec2(sin(11.*p.z-1.7*t),cos(7.*p.z-2.3*t));
            vec2 local=p.xy+p.z*(drift*.087+vec2(-.09,.015));
            float cloud=1.-smoothstep(.018,.119+p.z*.067,length(local));
            vec2 sheet=vec2(30.*local.x+9.*local.y,14.*p.z-1.35*t);
            float curl=noise(sheet+drift*1.05);
            float ripple=noise(sheet*1.8+vec2(7.,-.91*t)+curl*2.6);
            float heat=smoothstep(.0,.068,p.z)*(1.-smoothstep(.091,.395,p.z));
            optical+=cloud*heat*smoothstep(.285,.79,curl*.64+.36*ripple)*dt;
        }
    }
    vec3 tint=weather==3?vec3(.93,.70,.47):vec3(.78,.704,.606);
    return mix(inputColor,tint,1.-exp(-optical*1.05));
}

void main(){
 float z=texture(depth,U).r;
 vec3 d=normalize(front+across*(U.x*2.-1.)+up*(U.y*2.-1.));
 if(filterStage==1){
    gatherField(d);
    return;
 }
 vec4 litFrame=texture(frame,U);
 vec3 a=litFrame.rgb;
 // Linear HDR sampling at the centre of a 2x2 block averages its four
 // colours. The sky is procedural, so add its uncovered fraction separately.
 ivec2 pixel=ivec2(gl_FragCoord.xy);
 float coverage=0.;
 float scattered=0.;
 vec3 sharpColor=vec3(0.);
 if(supersampled!=0){
    pixel*=2;
    z=1.;
    ivec2 corner=pixel;
    for(int j=0;j<4;j++){
        ivec2 tap=corner+ivec2(j%2,j/2);
        float sampleZ=texelFetch(depth,tap,0).r;
        if(sampleZ>.999999)coverage+=.25*(1.-clamp(texelFetch(frame,tap,0).a,0.,1.));
        if(focus>0.){
            float weight=diffuseWeight(confusion(linear(sampleZ)));
            scattered+=.25*weight;
            sharpColor+=.25*(1.-weight)*texelFetch(frame,tap,0).rgb;
        }
        if(sampleZ<z){z=sampleZ;pixel=tap;}
    }
 }
 // Mixed samples at the shoulder must keep their own radiance. A
 // distant highlight in a single supersample must not colour the face.
 if(focus>0.){
    if(supersampled==0)scattered=diffuseWeight(confusion(linear(z)));
    else if(scattered>.0001&&scattered<.9999){
        a=sharpColor/(1.-scattered);
        coverage=0.;
    }
 }
 // The far survey writes opaque colour then yields depth to the street.
 // Only uncovered background samples see the sky, including at roof edges.
 if(z>.999999) a+=sky(d)*(1.-clamp(litFrame.a,0.,1.));
 else {
    if(supersampled==0&&scattered<.999)a=resolve(U,a);
    float len=linear(z);
    float surface=texelFetch(frame,pixel,0).a;
    if(surface>2.)a=enamelLight(a,len,pixel,surface);
    else if(surface>1.001)a=skinLight(a,len,pixel,surface-1.);
    else a=reflectedScene(promenade(a,len),d,len,surface);
    if(len<110.){
        float ao=mix(occlusion(len,pixel),1.,smoothstep(42.,110.,len));
        // The head already has short-range ray baked occlusion. Fill the
        // red portion of the deepest, thin contact shadows from within.
        // Avoid shadowing the mouth twice. The portrait shader
        // already accounts for light occluded by the lip and cheeks.
        if(surface>2.)a*=mix(vec3(ao),vec3(1.),vec3(.66,.63,.64));
        else a*=surface>1.001?mix(vec3(ao),vec3(1.),vec3(.53,.36,.30)):vec3(ao);
    }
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
 if(z<=.999999&&coverage>0.)a+=sky(d)*coverage;
 float softened=scattered;
 // Scatter into the sharp remainder before compositing with the
 // premultiplied distant image. Fine hair is resolved over both.
 float inFocus=1.;
 if(focus>0.)a=lensBlur(a,softened,inFocus);
 if(inFocus>.0&&weather==1&&indoors==0)a+=inFocus*sunMist(d,linear(z));
 // Thin foreground details are premultiplied and occlusion-tested
 // on the original HDR grid. Resolve coverage over the filtered scene.
 if(resolveEdges!=0){
    vec2 q=U*vec2(textureSize(frame,0))-edgeOrigin;
    vec2 size=vec2(textureSize(sharpEdges,0));
    if(all(greaterThan(q,vec2(0.)))&&all(lessThan(q,size))){
        vec4 e=textureLod(sharpEdges,q/size,0.);
        a=e.rgb+a*(1.-clamp(e.a,0.,1.));
    }
 }
 if(brothOrigin.x!=0.)a=steam(a,d,linear(z)/max(.01,dot(d,front)));
 if(precipitating!=0){
    float signal=textureLod(streaks,U,0.).r;
    vec3 drops=mix(vec3(.44,.52,.58),vec3(.69,.81,.93),smoothstep(.0,.53,d.z));
    a=mix(a,drops,min(.66,signal*1.31));
 }
 if(lightPass!=0){
    vec2 radius=.51/vec2(textureSize(lightSpill,0));
    vec2 skew=vec2(radius.x,-radius.y);
    vec3 glow=.25*(texture(lightSpill,U+radius).rgb+texture(lightSpill,U-radius).rgb+
                   texture(lightSpill,U+skew).rgb+texture(lightSpill,U-skew).rgb);
    a+=glow*(weather==3?.117:.076)*(1.-.72*softened);
 }
 a*=exposure*(1.04-.58*dot(U-.5,U-.5));
 a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14);
 if(film==1)a=vec3(luma(a))*vec3(1.03,1.,.97);
 if(film==2)a=a*vec3(1.14,1.,.79)+vec3(.021,.012,.014);
 if(film==3){
    // Silver print with cool shadows and warm paper highlights.
    float density=smoothstep(.015,.93,luma(a));
    a=mix(a,vec3(density),.84)*mix(vec3(.66,.92,1.21),vec3(1.09,1.,.84),density);
    a+=vec3(.014,.023,.036)+.023*(hash(gl_FragCoord.xy)-.5);
 }
 // The exhibition's two print stocks carry back into the street camera.
 if(film==4){
    a=mix(vec3(luma(a)),a,.62)*mix(vec3(.57,.96,1.21),vec3(.94,1.08,1.04),luma(a));
    a+=vec3(.004,.017,.032);
 }
 if(film==5){
    a=mix(a,vec3(luma(a)),.15)*vec3(1.16,.96,.78)+vec3(.035,.012,.019);
    a+=.018*(hash(gl_FragCoord.xy)-.5);
 }
 frag=vec4(pow(clamp(a,0.,1.),vec3(.4545)),1.);
}
