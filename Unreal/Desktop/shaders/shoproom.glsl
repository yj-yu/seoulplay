// Shared fragment body for GLSL and the Unreal custom material.
// Pane coordinates grow down the glazing. Sight is surface-to-eye in
// the local right, up, outward basis. Store is the unmodified RGB code.
vec3 bytesIn=floor(Store.rgb*255.+.5);
float span=bytesIn.x/24.;
float storey=bytesIn.y;
float finish=bytesIn.z/255.;
vec2 unitOrigin=vec2(fract(storey*.25)*4096.,floor(storey*.25)*2048.);
vec2 pixel=vec2(1./4096.,1./8192.);
vec2 foot=fwidth(Pane);
// Screen-printed local route plates, backlit maps and request panels.
if(Pane.x>15.5){
    float id=bytesIn.x;
#ifdef PC_DEPARTURES
    if(id==18. && activeStop.x==storey)id=activeStop.y;
    if(activeStop.z>.5){
        if(id==37.)id+=activeStop.z;
        if(id==40.&&activeStop.z==1.)id=42.;
        if(id==41.&&activeStop.z==2.)id=43.;
    }
#endif
    vec2 panel=vec2(Pane.x-16.,Pane.y);
    vec2 size=vec2(1024.,192.);
    vec2 origin=vec2(fract(id*.5)*2048.,floor(id*.5)*192.);
    if(id>=40.){
        size=vec2(512.,512.);
        origin=vec2(fract(id*.25)*2048.,3584.);
    }else if(id>=36.){
        size=vec2(512.,256.);
        origin=vec2(fract(id*.25)*2048.,3328.);
    }else if(id>=28.){
        size=vec2(512.,128.);
        origin=vec2(fract(id*.25)*2048.,3072.+floor((id-28.)*.25)*128.);
    }else if(id>=24.){
        size=vec2(2048.,256.);
        origin=vec2(0.,2048.+(id-24.)*256.);
    }else if(id>=16.){
        size=vec2(512.,256.);
        origin=vec2(fract(id*.25)*2048.,1536.+floor((id-16.)*.25)*256.);
    }else if(id>=8.){
        size=vec2(512.,384.);
        origin=vec2(fract(id*.25)*2048.,768.+floor((id-8.)*.25)*384.);
    }
    vec2 spanPx=size-11.;
    float dx=max(foot.x*spanPx.x,foot.y*spanPx.y);
    float lod=clamp(log2(max(.001,dx)),.0,3.);
    vec2 uv=(origin+5.5+panel*spanPx)/vec2(2048.,4096.);
    vec3 ink=READ_TRANSIT(uv,lod).rgb;
    vec2 gap=min(panel,1.-panel)*spanPx;
    float cap=min(gap.x,gap.y);
    float inset=1.-smoothstep(1.,3.+dx*.64,cap);
    float power=mix(.91,1.64,Night);
    if(id>=8.&&id<16.)power*=.73;
    if(id>=24.)power*=.83;
    float spec=.014+.13*pow(1.-clamp(Sight.z,.0,1.),3.)+.023*Rain;
    vec3 enamel=ink*ink*power*(.99-.71*inset);
    return SHOP_FINISH(enamel,spec);
}
if(Pane.x>13.5){
#include "atrium.glsl"
}
// Two-sided blades, square pictograms and upper-floor plaques. Their
// per-cell trim is physical geometry. Recess the lit ink behind acrylic
// and retain its colour in the street probe when it is raining.
if(Pane.x>3.5){
    float pattern=bytesIn.x;
    vec2 dims=vec2(128.,512.);
    vec2 origin=vec2(fract(pattern/16.)*2048.,floor(pattern/16.)*512.);
    vec2 st=vec2(Pane.x-4.,Pane.y);
    if(Pane.x>11.5){
        st.x-=8.;
        dims=vec2(256.,1024.);
        origin=vec2(pattern*256.,3072.);
    }else if(Pane.x>9.5){
        st.x-=6.;
        dims=vec2(1024.,256.);
        origin=vec2(fract(pattern*.5)*2048.,2048.+floor(pattern*.5)*256.);
    }else if(Pane.x>7.5){
        st.x-=4.;
        dims=vec2(512.,128.);
        origin=vec2(fract(pattern*.25)*2048.,1024.+floor(pattern*.25)*128.);
        if(pattern>=16.){
            origin=vec2(1024.+fract(pattern*.5)*1024.,1536.+floor((pattern-16.)*.5)*128.);
        }
    }else if(Pane.x>5.5){
        st.x-=2.;
        dims=vec2(128.,128.);
        origin=vec2(fract(pattern*.125)*1024.,1536.+floor(pattern*.125)*128.);
    }
    vec2 scale=dims-11.;
    float sizeOfPixel=max(scale.x*foot.x,scale.y*foot.y);
    float printMip=clamp(log2(max(.001,sizeOfPixel)),0.,3.);
    vec2 gap=min(st,1.-st)*scale;
    float rim=min(gap.x,gap.y);
    float fringe=1.-smoothstep(.25,2.2+.32*sizeOfPixel,rim);
    vec2 shift=vec2(-Sight.x,Sight.y)*(.7+.68*(1.-Sight.z))/scale;
    vec2 uv=(origin+5.5+scale*clamp(st+shift,0.,1.))/vec2(2048.,4096.);
    vec3 ink=READ_LANTERN(uv,printMip).rgb;
    float lightness=dot(ink,vec3(.24,.63,.13));
    float tone=.80+.41*finish;
    float reading=mix(.78,1.81*tone,Night);
    float hot=smoothstep(.36,.88,lightness);
    float bulb=1.-.36*exp(-rim*.25);
    float hairline=exp(-abs(rim-1.75))*(1.-smoothstep(2.,5.,sizeOfPixel));
    vec3 paper=ink*ink*reading*bulb*(.94+hot*.18);
    vec3 edgeTint=vec3(.64,.49,.34);
    vec3 housing=mix(paper,edgeTint*.12,fringe)+edgeTint*.16*hairline;
    float gloss=.014+.11*pow(1.-clamp(Sight.z,0.,1.),3.)+.022*Rain+.09*fringe;
    return SHOP_FINISH(housing,gloss);
}
// Eight guard texels protect to mip four even at a cell corner.
// Preserve sub-texel footprints until after the virtual depth has
// been applied. Clamping at the glass first would blur a close view.
float footprint=max(.00001,max(901.*foot.x,323.*foot.y));
float level=clamp(log2(footprint),0.,4.);
float edgeAA=clamp(max(foot.x*span,foot.y*3.18)*.53,.0009,.057);
vec2 faceSize=vec2(1007.,239.);
vec2 nameOrigin=unitOrigin+vec2(8.5,1800.5);
if(Pane.x>1.5){
    vec2 st=vec2(Pane.x-2.,Pane.y);
    vec3 pigment=READ_SHOP((nameOrigin+st*faceSize)*pixel,level).rgb;
    float lip=min(min(st.x,1.-st.x)*span,min(st.y,1.-st.y)*span*.195);
    float border=smoothstep(.019-edgeAA,.02+edgeAA,lip);
    float key=smoothstep(.31,.93,max(pigment.r,pigment.g));
    float signPower=mix(.77,1.77,Night)*(.76+.36*key);
    float trimLamp=.04+.12*exp(-6200.*(lip-.015)*(lip-.015));
    vec3 letter=pigment*pigment*signPower;
    letter*=1.-.45*exp(-lip*56.);
    return SHOP_FINISH(mix(vec3(.86,.83,.75)*trimLamp,letter,border),.024+.11*(1.-border));
}

// A narrow building crops the set at its reveal. Never squeeze a circular
// record into an ellipse. The rear wall remains at the same metric depth.
vec2 here=vec2((Pane.x-.5)*span,(1.-Pane.y)*3.18);
float roomWidth=max(8.48,span);
float front=max(Sight.z,.009);
vec2 slope=-Sight.xy/front;

// Wind-blown beads stick on the lower panes. A few merge and drain in
// narrow runs. Keep them in window metres, fading sub-pixel lenses before
// their refracted rays become unstable at a distance or at a grazing angle.
float glassWet=Rain*(1.-smoothstep(.0024,.0096,edgeAA))*smoothstep(.08,.29,front)*
               (1.-smoothstep(1.82,3.02,here.y));
float pearl=0.;
float pin=0.;
float ribbon=0.;
if(glassWet>.001){
    vec2 bead=vec2(0.,0.);
    for(int j=0;j<2;++j){
        vec2 cell=j==0?vec2(.054,.074):vec2(.093,.459);
        vec2 local=here/cell+finish*17.;
        float seed=fract(sin(floor(local.x)*37.446+17.3*finish)*614.11);
        local.y+=seed*32.;
        if(j==1){
            float travel=WetClock*(.31+.42*seed);
            local.y+=travel+.12*sin(6.28*travel);
        }
        vec2 tile=floor(local);
        vec3 h=fract(vec3(tile.x,tile.y,tile.x)*vec3(.1723,.1371,.1937));
        h+=dot(h,h.yzx+19.293);
        vec3 roll=fract((h.xxy+h.yzz)*h.zyx);
        vec2 q=(fract(local)-(.2+.6*roll.xy))*cell;
        float radius=j==0?.0017+.0031*roll.z:.0036+.0029*roll.z;
        if(j==1){
            q.x+=.0014*sin(92.*here.y+seed*12.);
            float width=.00073+edgeAA;
            ribbon+=(1.-smoothstep(.0,width,abs(q.x)))*smoothstep(.002,.017,q.y)*
                     (1.-smoothstep(.017,.086,q.y))*(.49+.51*seed)*.27;
            q.y*=.57;
        }else q.y*=.92;
        vec2 curve=q/radius;
        float blur=edgeAA/radius;
        float m=(1.-smoothstep(1.-blur,1.+blur,length(curve)))*min(1.,.94/blur);
        bead+=m*curve;
        pearl+=m;
        float catchment=length(curve+vec2(.26,.44));
        pin+=m*(1.-smoothstep(.12,.37+.53*blur,catchment))*min(1.,.57/blur);
    }
    slope-=glassWet*bead*.117;
    pearl*=glassWet;
    pin*=glassWet;
    ribbon*=glassWet;
}
vec2 ray=vec2(slope.x/roomWidth,-slope.y/3.18);
vec2 start=vec2(.5+here.x/roomWidth,Pane.y);
vec2 towards=step(vec2(0.,0.),ray);
vec2 boundary=abs(towards-start)/max(abs(ray),vec2(.000001,.000001));
float endAt=min(5.3,min(boundary.x,boundary.y));
vec2 hit=clamp(start+endAt*ray,0.,1.);
float along=endAt/5.3;
vec2 wallCell=vec2(0.,0.);
vec2 wallSize=vec2(1007.,367.);
if(endAt<5.3){
    if(boundary.x<boundary.y){
        wallCell=vec2(512.*towards.x,1152.);
        hit.x=mix(along,1.-along,towards.x);
    }else{
        wallCell=vec2(512.*(1.-towards.y),1472.);
        hit.y=mix(along,1.-along,towards.y);
    }
    wallSize=vec2(495.,303.);
}
float wallFoot=max(.00001,max(901.*foot.x*span/roomWidth,323.*foot.y));
float distanceToGlass=max(.045,front*DistanceM);
float deep=clamp(log2(wallFoot*(1.+endAt/distanceToGlass)),0.,4.);
vec2 wallTexel=unitOrigin+vec2(8.5,8.5)+wallCell+hit*wallSize;
vec3 albedo=READ_SHOP(wallTexel*pixel,deep).rgb;
vec3 inside=albedo*albedo;
float floorHit=step(boundary.y,min(boundary.x,5.3))*towards.y;
float portal=mix(.066,.018,Night);
inside+=floorHit*portal*exp(-1.62*endAt)*vec3(.72,.83,1.);

#ifdef SHOP_WORKERS
if(workerCount>0)inside=behindCounter(inside,here,slope,endAt,PaneNormal,wallFoot,distanceToGlass);
#endif
// Hidden sets were included in the light transport for every exposure.
// Back-to-front coverage lets the eye travel between the counter, the
// foreground display and the items behind the gap between them.
for(int i=0;i<2;++i){
    float depthM=i==0?3.13:1.14;
    if(endAt>=depthM){
        vec2 q=start+ray*depthM;
        vec2 origin=unitOrigin+vec2(8.5,i==0?392.5:776.5);
        float lod=clamp(log2(wallFoot*(1.+depthM/distanceToGlass)),0.,4.);
        vec4 layerInk=READ_SHOP((origin+q*vec2(1007.,367.))*pixel,lod);
        inside=inside*(1.-layerInk.a)+layerInk.rgb*layerInk.rgb/max(.026,layerInk.a);
    }
}
float warmth=.88+.16*finish;
float exposure=mix(.416,1.018,Night)*warmth;
inside=inside*(1.016+.28*inside)*exposure+vec3(.0047,.006,.0081);

// Project the inner and outer edges of each metal extrusion. The door
// widths, hardware and sill heights are in metres, independent of span.
float transom=2.525;
float bay=(.5*span-.947)/max(1.,floor((.5*span-.947)/1.55+.5));
vec2 mid=here+.029*slope;
vec2 distToRail=abs(mid);
float flank=distToRail.x-.947;
float rail=max(0.,floor(flank/bay+.5))*bay;
float groove=min(abs(flank-rail),distToRail.x);
float seam=min(abs(mid.y-transom),min(3.18-mid.y,mid.y));
seam=min(seam,abs(mid.y-.226)+step(abs(mid.x),.947));
float steel=min(groove-abs(slope.x)*.029,seam-abs(slope.y)*.029);
float rim=min(groove,seam);
float mask=1.-smoothstep(.025-edgeAA,.027+edgeAA,steel);
float shade=1.-.56*exp(-max(0.,steel-.018)*36.);
float silver=exp(-pow(abs(rim-.016)*164.,2.));
vec3 metal=mix(vec3(.036,.044,.048),vec3(.102,.074,.051),step(.55,finish));
metal*=(.46+.54*smoothstep(.008,.027,steel))*(1.-.57*Night);
metal+=vec3(.084,.082,.072)*silver;
float flare=pow(max(.0,1.-front),4.);
float mirror=.113+.74*flare+.139*(1.-Night)+.041*Rain;
vec3 lit=mix(inside*shade,metal,mask);
mirror=mix(mirror,.082+.067*silver,mask);

// A pair of offset tubular pulls, fasteners, and a ceramic frit stripe.
vec2 hand=here-.092*slope;
float shift=abs(hand.x)-.105;
float rod=length(vec2(shift,max(0.,abs(hand.y-1.145)-.335)));
float screw=length(vec2(shift,abs(hand.y-1.145)-.254));
float handle=1.-smoothstep(-edgeAA,edgeAA,min(rod-.0175,screw-.027));
float highlight=exp(-pow(abs(shift+.006)*196.,2.));
float chrome=.047+.32*highlight+.062*smoothstep(.0,.016,rod);
float stripe=abs(here.y-1.194);
float frit=length(vec2(fract(here.x/.057+.5)-.5,stripe/.057));
float mark=(1.-smoothstep(.078,.185,frit))*(1.-smoothstep(.01,.035,edgeAA));
lit+=vec3(.43,.47,.47)*mark*(1.-mask);
float beadMask=(1.-mask)*(1.-handle);
lit*=1.-beadMask*(.22*pearl+.26*ribbon);
lit+=vec3(.71,.82,.93)*beadMask*(.64*pin+.097*ribbon);
mirror=mix(mirror,.459,beadMask*min(1.,.38*pearl+ribbon));
lit=mix(lit,vec3(.98,.91,.77)*chrome,handle);
mirror=mix(mirror,.38,handle);
return SHOP_FINISH(lit,mirror);
