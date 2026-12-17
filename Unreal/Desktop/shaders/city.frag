in vec3 P,C,relativePos;in vec2 U;
in float leafCover;
uniform int indoors,layer,captureEnv,streetPhoto,walkLights,locationPath;
uniform vec3 walkStart,walkEnd,walkPair;
uniform sampler2D prints,portraits;
uniform int featured, shelterEnding, appealPoster, servings;
uniform float braking,heat;
uniform vec3 served,pot;
uniform sampler2D normalMap;
uniform float cycle;
uniform int gridLights;
uniform vec3 notes;
uniform sampler2D wall,office,asphalt,signs,trees,granite;
uniform vec3 chassis,axis;
uniform samplerCube environment;
uniform sampler2DShadow shadow;
flat in int scheme;
vec3 facadeLight(vec3 Site,vec3 Paint,float Range,float Glass,float NightLevel,float Clock){
    int Design=scheme;
#include "facade.glsl"
}
vec4 fabricOfSite(vec3 Site,vec3 Axis,vec3 Paint,float Pixel,float Rain,float Grain,float HandCut){
    int Design=scheme;
#include "masonry.glsl"
}
vec4 parkSurface(vec2 Site,vec2 Local,vec3 Tone,vec3 Stone,vec3 Grain,float Hard,float Rain,float Foot){
#include "park.glsl"
    return vec4(Stone,Hard);
}
out vec4 frag;
// Intersect a reflected ray with the tilted diffusers themselves. A
// hemispheric street capture alone cannot place a ring on a nearby tile.
vec3 reflectedPendants(vec3 origin,vec3 ray,float grain,float polish){
    vec3 p=origin.yxz-vec3(0.,8.016,0.);
    vec3 r=ray.yxz;
    if(r.z<.08)return vec3(0.);
    vec3 lightSum=vec3(0.);
    for(int i=0;i<3;i++){
        float ring=float(i);
        vec2 slope=vec2(.124*(ring-1.),.149*(1.-float(i%2))-.077);
        float reach=dot(vec3(-slope,1.),r);
        if(reach<.08)continue;
        float t=(3.832-.319*ring-p.z+dot(slope,p.xy))/reach;
        if(t<=.0||t>12.)continue;
        vec2 q=p.xy+t*r.xy;
        vec2 radii=vec2(2.426,1.998)-ring*vec2(.53,.429);
        float distanceM=abs(length(q/radii)-1.)*radii.y;
        float blur=.024+t*mix(.055,.008,polish);
        float line=exp(-distanceM*distanceM/(blur*blur+.003));
        vec3 tint=i==2?vec3(.39,1.,.83):vec3(1.,.77,.492);
        lightSum+=tint*(.17+.08*grain)*line/(1.+13.*blur);
    }
    return lightSum;
}
float direct(vec3 n){
 vec3 q=(light*vec4(P+n*.09,1.)).xyz*.5+.5;
 if(any(greaterThan(abs(q.xy-.5),vec2(.499))))return .6;
 float lightval=0.;
 for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)
 lightval+=texture(shadow,vec3(q.xy+vec2(x,y)*.00032,q.z-.000035));
 return closeSun(lightval/9.,relativePos,n);
}
float stroke(vec2 p,vec2 a,vec2 b){
 vec2 d=b-a;
 return length(p-a-d*clamp(dot(p-a,d)/dot(d,d),0.,1.));
}
vec4 elevation(vec2 BayUV,float Address,vec3 Painted,float Aperture,vec2 Deriv){
#include "elevation.glsl"
}
vec3 bay(vec2 BayUV,vec3 ToViewer,float Clock,float Office,float NightLevel,
         float Glazing,float Footprint,float Address){
#include "bay.glsl"
}

// Below a tall curtain wall the reflected ray can miss every loaded
// parcel. Intersect the roof survey along that ray. The same river and
// avenues as the distant view stay in the glass when the probe fades.
vec3 belowGlass(vec3 origin,vec3 ray,vec3 skyColor){
    float aim=-ray.z;
    if(hasDistricts==0||aim<.009||origin.z<34.||origin.x>23500.)return skyColor;
    float span=clamp((origin.z-23.)/max(.036,aim),32.,12900.);
    float lod=clamp(log2(.00093*span),.0,3.3);
    vec2 farPoint=origin.xy+ray.xy*span;
    float rim=160.*district(farPoint,lod+.65).r;
    float nearer=clamp((origin.z-24.-rim)/aim,22.,span);
    vec2 hit=origin.xy+ray.xy*mix(span,nearer,.77);
    vec4 land=district(hit,lod);
    float mass=smoothstep(.014,.133,land.r);
    float water=smoothstep(.2,.82,land.b);
    float wood=smoothstep(.19,.64,land.g);
    vec3 field=mix(vec3(.16,.149,.142),vec3(.27,.306,.34),mass);
    field=mix(field,vec3(.058,.099,.063),wood);
    field=mix(field,vec3(.133,.218,.283),water);
    field*=.75+.47*noise(hit*.032);
    if(weather==3)field=field*vec3(.051,.079,.138)+streetGrid(hit,land)*2.27;
    if(weather==1)field=field*vec3(.75,.58,.51)+streetGrid(hit,land)*1.62;
    if(weather==2)field*=vec3(.38,.44,.53);
    float distanceFog=1.-exp(-span*(weather==2?.00079:.00026));
    field=mix(field,skyColor*.71,distanceFog);
    return mix(skyColor,field,smoothstep(.009,.109,aim)*smoothstep(34.,74.,origin.z));
}

// Average subpixel surface relief toward its DC component. At a grazing
// angle a single output pixel can cover metres of asphalt in the travel
// direction, even when the curb next to it is still sharply resolved.
float microField(vec2 p,float frequency,float footprint){
    float visibility=1.-smoothstep(.21,1.07,footprint*frequency);
    return .5+visibility*(noise(p*frequency)-.5);
}

float residualWet(vec2 p,float scale,float bed,float rut){
    float drainage=microField(p+vec2(57.,19.),.104,scale);
    float ripples=microField(p,.326,scale);
    float fines=microField(p,1.354,scale);
    float valley=.27*drainage+.397*ripples+.225*fines+.139*bed;
    float level=weather==2?.414:weather==3?.532:.597;
    float support=.066+.055*smoothstep(.06,.66,scale);
    return smoothstep(level-support,level+support,valley-.064*rut);
}

bool roadPaint(){
    if(layer!=3||scheme!=1||U.x<-.001||U.x>64.)return false;
    // These are the colours emitted by Tile::street. Exclude the civic
    // square inlays, letters and all lights recessed into the road.
    bool chalk=C.r>.926&&C.g>.895&&C.b>.78;
    bool yellow=C.r>.91&&C.g>.638&&C.g<.765&&C.b<.29;
    return chalk||yellow||distance(C,vec3(25.,133.,217.)/255.)<.003;
}

void roadway(inout vec3 n,inout vec3 base,inout float metal,inout float pool,float range,
             float scale,bool paint){
    vec2 st=P.xy*.18;
    vec3 mineral=texture(asphalt,st).rgb;
    vec3 rough=texture(normalMap,st).xyz*2.-1.;
    float macro=microField(P.xy,.47,scale);
    float grain=microField(P.xy,12.18,scale);
    float spread=smoothstep(.11,.56,fwidth(U.y));
    float side=abs(fract(U.y)-.5);
    float tracks=mix(1.-smoothstep(.027,.134,abs(side-.246)),.312,spread);
    float seam=smoothstep(.479,.499,side)*(1.-smoothstep(15.,55.,range));
    float rain=float(weather==2);
    float evening=float(weather==1);
    float night=float(weather==3);
    pool=weather==0?.0:residualWet(P.xy,scale,mineral.r,paint?.19:tracks);
    float sheen=weather==2?.313:weather==3?.172:weather==1?.079:.031;
    float fine=1.-smoothstep(.045,.437,scale);
    float ridge=.83+.23*macro+.081*grain;
    if(paint){
        // Glass bead paint embeds the same mineral grain. Let a few dark
        // flecks show through on close inspection without erasing a stripe.
        float fleck=microField(P.xy,79.,scale);
        float binder=smoothstep(.16,.37,.68*fleck+.32*grain);
        float pigment=mix(.21,.927,binder)*(.81+.34*mineral.r)*ridge;
        float width=fwidth(U.y)*6.;
        float loss=.48*smoothstep(.143,1.26,width)+.18*smoothstep(.9,4.,scale);
        base=base*pigment*(1.-.198*rain-.079*evening-.091*pool);
        base=mix(base,vec3(.057,.069,.087),loss);
        metal=sheen*.55+.187*pool;
    }else{
        float dust=.94-.093*tracks-.071*seam;
        base*=mix(vec3(1.058),mineral*1.91,.655)*ridge*dust;
        base*=1.-.237*rain-.111*evening-.063*night-.229*pool;
        metal=mix(sheen*(.91+.12*tracks),.682-.243*night,pool);
        metal*=.876+.2*macro;
    }
    vec2 normal=rough.xy*(.362-.137*rain)*(1.-.775*pool)*(paint?.64:1.);
    n=normalize(n+vec3(normal*fine,0.));
}

// Thin leaves transmit the light from behind the crown. The rigid
// shoot and folded blades use independent diffuse and specular lobes.
vec3 deciduous(vec3 n,vec3 view,float light,float d){
    bool stem=U.x<3.5;
    float along=abs(U.x-4.5);
    vec3 dye=pow(C,vec3(2.2));
    vec3 key=weather==0?vec3(1.16,1.04,.88):weather==1?vec3(2.18,1.24,.59):
             weather==3?vec3(.052,.087,.156):vec3(.172,.223,.285);
    vec3 fill=weather==0?vec3(.27,.366,.49):weather==1?vec3(.316,.34,.373):
              weather==3?vec3(.103,.153,.21):vec3(.299,.392,.477);
    vec3 skyLight=vaultLight(streetExposure(P,n),n);
    float dotSun=dot(n,sun);
    float facing=max(0.,dotSun);
    float back=max(0.,-dotSun);
    float rim=pow(max(0.,dot(-view,sun)),4.);
    float lit=clamp(light,0.,1.);
    float transmit=stem?0.:back*(.54+rim*.74);
    float broad=stem?.77+.23*n.z:.78+.22*abs(n.z);
    float rib=stem?0.:1.-smoothstep(.008,.036+fwidth(U.x),along);
    float veins=abs(fract(6.1*(U.y-.59*along-.057*sin(along*7.)))-.5);
    float capillary=(1.-smoothstep(.006,.058+fwidth(veins),veins))*(1.-smoothstep(.018,.126,fwidth(U.y)));
    float margin=stem?.0:1.-smoothstep(.21,.86,fwidth(U.x)+fwidth(U.y));
    dye*=1.+margin*(.27*rib+.105*capillary+.18*U.y-.141);
    vec3 color=dye*(fill*skyLight*broad+key*(.086+lit*(facing+.19+transmit*vec3(1.31,1.,.58))));
    if(!stem){
        vec3 h=normalize(view+sun);
        float film=pow(max(0.,dot(n,h)),weather==2?69.:23.);
        float accent=.043+.08*pow(1.-clamp(dot(view,n),0.,1.),3.);
        color+=key*film*lit*accent*.59;
        color+=fill*skyLight*(.012+.027*smoothstep(.4,1.,n.z))*(weather==2?2.2:1.);
    }
    if(weather!=0 && d<60.){
        // Rake the low branches from below in the shelter's pool of light.
        color+=concourseVolume(P,n,reflect(-view,n),dye,.02,.6)*.68;
        color+=street(P,n,reflect(-view,n),dye,.01)*(weather==3?.81:.28);
    }
    return color;
}

// Intersect the reflected ray with the two swept eaves in HanStage.h.
// Keep the actual strip spacing even on wet boards at oblique angles.
vec3 underWing(vec3 p,vec3 ray,float polish,float blur){
    if(ray.z<.067||abs(p.x)>29.||p.z>4.74)return vec3(0.);
    float travel=(5.08-p.z)/ray.z;
    float u=0.,v=0.;
    for(int i=0;i<3;i++){
        vec2 q=p.xy+travel*ray.xy;
        u=q.x/(15.*(1.-.081*cos(3.14159265*v)));
        float bend=u*u;
        v=(q.y-1.16-3.14*bend)/max(2.,10.78-3.9*bend);
        float height=5.129+1.341*sin(3.14159265*clamp(v,.0,1.))-1.34*sin(3.14159265*abs(u))
                         +bend*(2.11+1.42*v*v);
        travel=mix(travel,(height-p.z)/ray.z,.78);
    }
    float edges=min(1.-abs(u),min(v,1.-v));
    float valid=smoothstep(-.081,.051,edges);
    float repeat=(u*48.+48.5)*.25;
    float rib=abs(fract(repeat+.5)-.5);
    float radius=.055+.101*blur;
    float spread=exp(-rib*rib/(radius*radius));
    float glow=weather==3?.42:weather==1?.28:weather==2?.37:.084;
    return vec3(1.,.713,.417)*(spread/(1.+blur)+.192)*polish*valid*glow;
}
void main(){
 vec4 leaf=vec4(1.);
 bool detailedLeaf=layer==7 && U.x>1.5 && U.x<7.5;
 if(layer==7){
    if(leafCover<1.){
        float threshold=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
        if(leafCover<=threshold)discard;
    }
    if(!detailedLeaf){
        leaf=texture(trees,U.x>7.5?U-vec2(8.,0.):U);
        if(leaf.a<.42)discard;
    }
 }
 // Interpolate camera-relative coordinates before differencing. World-space
 // steps at street scale can round adjacent pixels to the same position.
 vec3 n=normalize(cross(dFdx(relativePos),dFdy(relativePos))),v=normalize(-relativePos);
 if(dot(n,v)<0.) n=-n;
 float dist=length(relativePos);
 float pixelM=length(fwidth(relativePos.xy));
 bool paint=roadPaint()&&n.z>.82;
 // Exclude neighbouring tower faces that would cut through a room at the same height.
 if(indoors==1 && dist<9.)discard;
 float lit=direct(n)*skylightAt(P);
 if(detailedLeaf){
    frag=vec4(aerial(deciduous(n,v,lit,dist),relativePos),1.);
    return;
 }
 if(layer==5){
    vec3 water=hanRiver(P,v,dist,lit,true);
    if(dist<140.&&(weather==3||weather==1))
        water+=street(P,n,reflect(-v,n),vec3(.028,.067,.082),.29)*(weather==3?1.:.36);
    // The screen-space pass uses a negative alpha for nearby river ripples.
    frag=vec4(aerial(water,relativePos),captureEnv==1?1.:-.54);
    return;
 }
 vec3 glow=vec3(0.); vec3 base=pow(C,vec3(2.2));float metal=0.,pool=0.;
 if(layer==1||layer==2){
    vec4 t=layer==1?texture(wall,U):texture(office,U);
    vec2 footprint=fwidth(U*4.);
    vec4 finish=elevation(U*4.,float(scheme),base*pow(t.rgb,vec3(2.2)),t.a,footprint);
    base=finish.rgb;
    t.a=finish.a;
    metal=t.a*(layer==1?.35:.69);
    vec2 grid=U*vec2(8.,4.);
    float room=hash(floor(grid*vec2(.25,1.)));
    base*=.77+.21*room;
    vec3 horizontal=vec3(-n.y,n.x,0.);
    // Resolve the sign of the UV axis even on reverse-wound footprints.
    // Differentiate the camera-relative position, before the pane flex.
    float alongX=dot(dFdx(relativePos),horizontal)*dFdx(U.x);
    float alongY=dot(dFdy(relativePos),horizontal)*dFdy(U.x);
    vec3 angles=vec3(dot(v,horizontal)*sign(alongX+alongY),v.z,dot(v,n));
    float night=weather==3?1.:weather==1?.43:weather==2?.21:.0;
    glow=bay(U*4.,angles,time,layer==2?1.:0.,night,t.a*t.a,max(footprint.x,footprint.y),float(scheme));
    // Subtle recessed frames cast a shadow on the glass.
    vec2 edge=min(fract(grid),1.-fract(grid));
    float mullion=1.-smoothstep(.013,.058,min(edge.x,edge.y));
    float fine=1.-smoothstep(65.,270.,dist);
    base*=1.-.52*mullion*fine;
    glow*=1.-.65*mullion*fine;
    if(layer==2){
        // Distinct curtain wall coatings. Use the constant vertex tint so
        // that a single tower stays consistent on every side and at any LOD.
        vec3 coating=C.b>C.r ? vec3(.51,.80,.94):vec3(.92,.84,.71);
        float glass=smoothstep(.16,.76,t.a)*(1.-mullion*fine);
        float paneID=hash(floor(grid)+vec2(2.,91.));
        vec2 uv=fract(grid)-.5;
        vec2 flex=(uv*vec2(.021,.014)+.009*(paneID-.5))*fine;
        n=normalize(n+(vec3(n.y,-n.x,0.)*flex.x+vec3(0.,0.,flex.y))*glass);
        // Each floor has a recessed sill and a sun-catching metal reveal.
        float sill=1.-smoothstep(.018,.048,abs(uv.y+.387));
        float lip=1.-smoothstep(.004,.021,abs(uv.x+.469));
        float trim=max(lip,sill)*fine*(1.-smoothstep(.048,.21,length(fwidth(grid))));
        vec3 trimColor=mix(vec3(.28,.34,.37),vec3(.64,.47,.28),step(C.b,C.r));
        base=mix(base*(1.-.59*glass),trimColor,trim*.85);
        base*=mix(vec3(1.),coating,glass);
        glow*=1.-trim*.9;
        metal=max(metal,glass*(.73+.25*paneID));
        // Hardware belongs to the actual spandrel. Avoid a luminous
        // world-space line running straight through several windows.
        vec2 groupID=floor(U*vec2(.5,.25));
        float set=hash(groupID+floor(C.rg*253.));
        float trimAA=min(.04,footprint.y*.52);
        float glazingLip=1.-smoothstep(.003-trimAA,.008+trimAA,abs(uv.y-.445));
        float activeSide=step(.53,set)*step(.0,uv.y)*smoothstep(13.,27.,P.z);
        vec3 accent=mix(vec3(.273,.41,.58),vec3(.62,.409,.241),step(.61,set));
        glow+=accent*activeSide*glazingLip*min(1.,.007/(trimAA+.0001))*(weather==3?.31:.054);
        if(scheme==15){
            // Dark floors between late work and the public skyways.
            float district=hash(floor((P.xy-vec2(23971.5))/51.));
            float curtain=hash(vec2(district*17.,floor(grid.y)));
            glow*=mix(.094,.662,smoothstep(.25,.81,curtain));
            glow*=mix(vec3(1.,.733,.48),vec3(.641,.82,1.),district);
            metal=max(metal,(.59+.31*paneID)*(1.-.84*mullion*fine));
            base*=.85;
        }else if(scheme>=2 && scheme<=8){
            glow*=weather==3?.8:.37;
            base*=.72;
            metal=max(metal,(.72+.27*paneID)*(1.-.86*mullion*fine));
        }
        // Frames belong to the opaque skin. Keep the surveyed towers'
        // continuous reflective curtain but mask out the new piers.
        if(scheme>=16 && scheme<240)metal*=.12+.88*t.a;
        else metal=max(metal,.39);
        base*=vec3(.80,.92,1.04);
    }
 }else if(layer==0){
    // 500 m terrain tiles. Use interpolated local metres to keep the chips
    // and bevels sharp at the eastern edge of the city, even at eye level.
    vec2 metres=U*25.;
    vec2 footprint=max(fwidth(metres),vec2(.0001));
    vec4 rock=texture(granite,U*16.);
    float mottling=noise(P.xy*.16)*.24+.19*noise(P.xy*.61);
    float hard=1.-smoothstep(.09,.13,max(C.r,max(C.g,C.b))-min(C.r,min(C.g,C.b)));
    vec4 land=parkSurface(P.xy,metres,C,base,rock.rgb,hard,weather==2?1.:0.,max(footprint.x,footprint.y));
    base=land.rgb*(.78+mottling);
    hard=land.a;
    if(hard>0.){
        vec2 p=metres*vec2(1.25,2.5);
        p.x+=.5*mod(floor(p.y),2.);
        vec2 uv=fract(p)-.5;
        float fine=(1.-smoothstep(16.,63.,dist))*hard;
        float stone=hash(floor(p));
        float wear=noise(P.xy*5.1)*.43+noise(P.xy*1.1)*.57;
        float chips=clamp(.88-rock.r-.56*wear,0.,1.);
        vec2 edge=(.5-abs(uv))*vec2(.8,.4)-.006*chips;
        vec2 aa=footprint*.56;
        vec2 joint=(1.-smoothstep(vec2(.001)-aa,vec2(.005)+aa,edge))*min(vec2(1.),.005/aa);
        vec2 bevel=smoothstep(vec2(.001)-aa,vec2(.004)+aa,edge)
                 *(1.-smoothstep(vec2(.005)-aa,vec2(.010)+aa,edge))*min(vec2(1.),.006/aa);
        float grout=max(joint.x,joint.y);
        float dirt=(1.-smoothstep(.002,.048,min(edge.x,edge.y)))*(.36+.64*wear);
        float gain=clamp(rock.r*1.04+.48,.45,1.54);
        float dust=.73+.23*stone+.148*wear-.224*dirt;
        vec3 tint=mix(vec3(.87,.95,1.03),vec3(1.045,1.,.963),stone);
        base*=mix(vec3(1.),gain*tint*dust*(1.-.84*grout),fine);
        float finish=1.-rock.a;
        if((weather==1||weather==2)&&n.z>.88){
            float low=mottling+.46*noise(P.xy*.42)+.24*noise(P.xy*1.64)
                      +.09*finish-.072*stone;
            float level=weather==1?.61:.46;
            pool=hard*smoothstep(level-.072,level+.045,low)*(1.-.91*grout*fine);
            base*=1.-hard*(weather==1?.12:.29)-.35*pool;
            metal=hard*(weather==1?.049:.123)+.58*pool+.084*finish*fine;
        }
        vec2 bump=(rock.gb*2.-1.)*(.68-.61*pool);
        bump+=sign(uv)*bevel*.39*(1.-.37*pool);
        n=normalize(n+vec3(bump*fine,0.));
    }
 }else if(layer==4||paint){
    roadway(n,base,metal,pool,dist,pixelM,paint);
 }else if(layer==6){
    if(U.x>21.5){
        float row=(U.y*4096.-3584.)/128.;
        vec2 uv=vec2((3.+row)/4.,(3586.+(1.-fract(U.x))*124.)/4096.);
        base=pow(texture(signs,uv).rgb,vec3(2.2));
    }else if(U.x>19.5){
        float row=U.y+float(appealPoster)*896./4096.;
        base=pow(texture(signs,vec2((3.+fract(U.x))/4.,row)).rgb,vec3(2.2));
    }else if(U.x>17.5){
        base=pow(texture(signs,vec2((1.+fract(U.x))/4.,U.y)).rgb,vec3(2.2));
    }else if(U.x>9.5){
        // Outdoor prints, the live placement notice, the name and weather strip.
        float row=U.y;
        if(U.x>15.5)row+=float(weather)*80./4096.;
        else if(U.x>11.5 && U.x<13.5)row+=float(shelterEnding)*448./4096.;
        base=pow(texture(signs,vec2((2.+fract(U.x))/4.,row)).rgb,vec3(2.2));
    }else if(U.x>7.5){
        base=pow(texture(signs,vec2((U.x-7.)/4.,U.y)).rgb,vec3(2.2));
    }else if(U.x>5.5 && featured>=0){
        vec2 cell=vec2(featured%5,featured/5);
        vec2 uv=(cell+vec2(fract(U.x),1.-U.y))/vec2(5.,6.);
        base=pow(texture(portraits,uv).rgb,vec3(2.2));
    }else if(U.x>1.5){
        int panel=U.x>5.5?3:streetPhoto;
        vec2 uv=vec2((float(panel)+fract(U.x))/4.,U.y);
        base=pow(texture(prints,uv).rgb,vec3(2.2));
    }else base=pow(texture(signs,vec2(U.x/4.,U.y)).rgb,vec3(2.2));
    metal=.1;
 }
 // Preserve granite texture derivatives at close range, where a pixel
 // covers less than one representable step in Seoul world coordinates.
 vec3 clinic=clinicFrame(relativePos-(clinicOrigin-eye));
 bool fitting=clinicOrigin.x!=0.&&abs(clinic.y)<5.175&&clinic.x>0.&&clinic.x<11.51&&clinic.z<5.99&&clinic.z>-.47;
 int finish=(layer==3&&U.x>89.99&&U.x<111.01)?int(floor(U.x*.5))*2:0;
 if(finish>=106&&(finish-104)/2>servings)discard;
 vec3 onPier=hanFrame(relativePos-(hanOrigin-eye));
 bool promenade=hanOrigin.x!=0.&&onPier.x>-329.&&onPier.x<33.&&onPier.y>-3.3&&onPier.y<39.3&&
                onPier.z>-5.05&&onPier.z<9.48&&finish>0;
 bool decking=promenade&&finish==90&&n.z>.86&&onPier.z<.025;
 if(finish>0){
    // Triplanar coordinates in metres keep the joints and the finish in
    // scale on long rails, short handles and the horizontal surfaces.
    vec3 local=fitting?clinic.yxz:relativePos-(concourseDoor-eye);
    vec2 raw=abs(n.z)>.72?local.xy:vec2(abs(n.x)>.71?local.y:local.x,local.z);
    float high=1.-smoothstep(5.,25.,dist);
    float scratch=noise(raw*vec2(113.,97.));
    if(fitting)raw=abs(n.z)>.72?local.xy:vec2(abs(clinicFrame(n).y)>.7?local.y:local.x,local.z);
    if(promenade)raw=abs(n.z)>.72?onPier.yx:vec2(abs(hanFrame(n).x)>.72?onPier.y:onPier.x,onPier.z);
    float wet=float(weather==2&&!fitting);
    if(finish==90){
        vec2 board=raw*vec2(4.2,92.);
        float warp=noise(raw*vec2(1.4,4.))*5.9+noise(raw*vec2(2.9,13.))*1.41;
        float grain=noise(board+vec2(0.,warp));
        base*=.69+.37*grain+.143*scratch+.15*noise(raw*vec2(2.,23.));
        metal=.26+.12*grain;
        if(decking){
            float boardId=floor(raw.y*5.);
            float end=abs(fract(raw.x*.53+hash(vec2(boardId,74.1)))-.5);
            float width=max(pixelM*.312,.0014);
            float crease=1.-smoothstep(.001-width,.001+width,end);
            float bolts=length(vec2(abs(end-.011),abs(abs(fract(raw.y*5.)-.5)-.34)*.106));
            float head=1.-smoothstep(.002-width,.002+width,bolts);
            float sheltered=smoothstep(.0,1.,min(14.6-abs(onPier.x),min(onPier.y-1.72,10.86-onPier.y)));
            float moisture=(1.-.75*sheltered)*(wet+.28*float(weather==1));
            float ends=(1.-smoothstep(.006,.046,width));
            base*=1.-.57*ends*crease-.15*moisture;
            base=mix(base,vec3(.186,.156,.101),head*ends);
            pool=moisture*(.55+.45*noise(raw*vec2(1.7,6.)));
            metal=.127+.24*pool+.1*grain;
            vec2 warp2=vec2(grain-.52,scratch-.51)*(.026-.019*pool)*high;
            n=normalize(n+vec3(warp2,0.));
        }
    }else if(finish==92){
        float streak=noise(raw*vec2(5.5,244.));
        base*=.52+.39*streak+.18*high*scratch;
        metal=.87+.18*wet;
    }else if(finish==94){
        // Laminated flutes behind the anti-collision privacy band.
        float rib=fract(raw.x*23.);
        float arc=high*sin(rib*6.2831853);
        float strip=1.-smoothstep(.014,.026,abs(local.z-1.32));
        float dots=smoothstep(.37,.41,fract(raw.x*24.));
        float blind=.57+.28*smoothstep(1.4,2.7,local.z)+.09*arc;
        n=normalize(n+vec3(-n.y,n.x,0.)*(.068*arc));
        base=mix(base*blind,vec3(.48,.58,.54),.64*strip*dots);
        glow+=base*vec3(.43,.58,.45)*(.31+.69*float(weather==3));
        metal=1.13-strip*.61;
    }else if(finish==96){
        float fleck=noise(raw*vec2(81.,109.));
        vec3 aggregate=texture(granite,raw*.64).rgb;
        if(fitting){
            float grain=dot(aggregate,vec3(.2126,.7152,.0722));
            base*=mix(.94,.67+.16*fleck+grain*.45,high);
        }else base*=mix(vec3(1.02),vec3(.43+.33*fleck)+aggregate*.88,high);
        base*=.76+.24*smoothstep(.04,.59,local.z);
        metal=.172+wet*.48;
    }else if(finish==98){
        float weave=(sin(raw.x*370.)+cos(raw.y*350.))*.5;
        base*=.82+.33*scratch+.103*weave*high;
        metal=.13;
    }else if(finish==100){
        base*=.932+.14*scratch;
        metal=.44;
    }else if(finish==106){
        float side=sign(P.x-pot.x);
        vec2 bowl=(relativePos.xy-(pot.xy-eye.xy))-vec2(.19*side,-1.96-.244*side);
        float radius=length(bowl);
        // Damp a radial wave after pouring the broth. Further ripples travel
        // outwards from the noodles and from each cut half of egg.
        float rise=max(0.,served.x-.18);
        float ripple=.19*sin(111.*radius-23.*rise)*exp(-4.6*rise);
        float splash=max(0.,served.y-.132);
        ripple+=.24*sin(172.*radius-39.*splash)*exp(-5.7*splash)*smoothstep(.132,.208,served.y);
        vec2 off=bowl+vec2(.048,.019*side);
        float front=served.z-.115-length(off)*1.78;
        float ring=.26*sin(53.*front)*exp(-6.2*max(0.,front))*smoothstep(.0,.044,front);
        vec2 wave=(ripple-.19*smoothstep(.125,.141,radius))*bowl/max(.003,radius)+ring*off/max(.003,length(off));
        vec2 drift=bowl*104.+vec2(sin(heat*2.1+radius*75.),cos(heat*1.83+bowl.x*53.))*.23;
        float oil=noise(drift+noise(bowl*32.)*.51);
        base*=.72+.23*oil+.31*smoothstep(.58,.66,oil);
        glow+=base*vec3(.26,.151,.051)*smoothstep(.51,.66,oil);
        n=normalize(n+vec3(wave+.075*vec2(noise(drift+.12),noise(drift-.13))-.0375,0.));
        metal=.58;
    }else if(finish==108||finish==110){
        base*=.87+.15*scratch;
        metal=finish==108?.12:.16;
        if(finish==108){
            // Wet vermicelli picks up a warm sheen from the overhead pendants.
            float air=pot.x==0.?1.:smoothstep(-.0095,.0025,U.y);
            base=mix(vec3(.207,.083,.021),base,air*air);
            n=normalize(mix(vec3(0.,0.,1.),n,.12+.88*air));
            float glint=pow(max(0.,dot(n,normalize(v+vec3(-.21,.37,1.)))),29.);
            glow+=vec3(.115,.101,.076)*glint*air;
        }
    }else if(finish==104){
        base*=mix(.12,1.54,smoothstep(.02,1.,U.y))*(.73+.49*noise(P.xy*29.));
        glow+=base*vec3(.139,.181,.048)*(.23+.77*U.y);
        metal=.12+.51*wet;
    }
 }
 if(layer==3 && U.x>=78.99 && U.x<=81.01){
    vec2 q=vec2(U.x-80.,U.y);
    vec2 e=abs(q);
    float radius=length(q);
    float edge=max(e.x,e.y);
    float aa=clamp(.52*length(fwidth(q)),.002,.12);
    // Recessed channels run parallel to the street. Keep their mean
    // reflectance when the pattern becomes smaller than a pixel.
    vec2 t=abs(fract(q*vec2(11.,2.5)+.5)-.5);
    float bars=max(t.x-.146,t.y-.414);
    float channels=(1.-smoothstep(-aa*8.,aa*8.,bars))*smoothstep(.45,.49,radius)*(1.-smoothstep(.86,.89,edge));
    float outer=smoothstep(.895,.928,edge)*(1.-smoothstep(.952,.999,edge));
    float lip=1.-smoothstep(.012,.034+aa,abs(radius-.426));
    float fine=1.-smoothstep(7.,26.,dist);
    float bolts=1.-smoothstep(.016,.028+aa,length(e-vec2(.921)));
    float grime=noise(q*15.)*.3+noise(q*43.)*.15;
    vec3 iron=vec3(.085,.099,.109)*(.79+grime);
    iron*=1.-mix(.22,channels*.91,fine);
    iron*=.34+.66*smoothstep(.008,.016+aa,min(e.x,e.y));
    iron=mix(iron,vec3(.218,.172,.116),max(outer,lip));
    iron=mix(iron,vec3(.324,.336,.33),fine*bolts);
    vec3 mulch=vec3(.065,.038,.021)*(.56+grime*2.31)*smoothstep(.134,.49,radius);
    base=mix(mulch,iron,smoothstep(.392-aa,.392+aa,radius))*(1.-.74*smoothstep(.98-aa,1.,edge));
    metal=.29*smoothstep(.396,.434,radius)*(.87-.54*channels);
    if(weather==2||weather==1){
        base*=.71;
        metal*=1.47;
    }
 }
 if(layer==3 && U.x>=70.99 && U.x<=72.01){
    // Ring UVs remain stable across district boundaries and motion.
    float angle=(U.x-71.)*6.2831853;
    vec2 ring=vec2(cos(angle),sin(angle));
    vec2 p=vec2(17.*ring.x+7.*ring.y,2.1*U.y);
    vec2 warps=vec2(noise(p*.81),noise(p*.53+5.7));
    p+=.94*(warps-.5);
    float skin=noise(p*vec2(2.88,3.46));
    float grooves=noise(vec2(ring.y*32.5+U.y*.56,.83*U.y+.53*warps.y));
    float high=1.-smoothstep(8.,24.,dist);
    float ridges=.58*grooves+.42*skin;
    float ridge=smoothstep(.295,.48,ridges);
    float gain=.39+.67*ridge+.36*(ridges-.5);
    base*=mix(1.13,1.23*gain,high);
    glow+=base*vec3(.048,.047,.046)*(weather==3?.136:1.);
    base*=mix(vec3(.63,.74,.57),vec3(1.),smoothstep(.08,.86,U.y+.28*warps.y));
    if(weather==2)base*=.72;
    n=normalize(n+vec3(-n.y,n.x,0.)*((skin-grooves)*.62*high));
 }
 float facadeGain=1.;
 if(layer==3&&scheme>=2&&scheme<=15){
    vec3 px=dFdx(relativePos),py=dFdy(relativePos);
    vec3 right=cross(py,n),up=cross(n,px);
    float det=dot(px,right);
    float pixel=max(.00072,sqrt(abs(det)));
    vec2 uv=abs(n.z)>.69?P.xy:abs(n.y)>abs(n.x)?P.xz:P.yz;
    float stone=textureLod(granite,uv*.71,clamp(log2(pixel*600.),0.,9.)).r;
    vec4 finishSite=fabricOfSite(P,n,C,pixel,weather==2?1.:weather==1?.32:0.,stone,step(115.9,U.x));
    // Surface-gradient bump mapping works across the tapered faces
    // without baking a tangent at every landmark vertex.
    vec3 slope=(dFdx(finishSite.w)*right+dFdy(finishSite.w)*up)*sign(det)/max(1.e-8,abs(det));
    n=normalize(n-slope*min(.9,.64/max(.001,length(slope))));
    lit=direct(n)*skylightAt(P);
    vec3 weights=vec3(.23,.66,.11);
    float detail=dot(weights,finishSite.rgb)/max(.007,dot(weights,C*C));
    facadeGain=clamp(detail,.14,1.55);
    base=finishSite.rgb;
    metal=(scheme==11||scheme==2||scheme==10?.156:.008)+(weather==2?.103:0.);
    // Extruded aluminium, dark anodised returns and warm brass. Their
    // chart numbers are constant on each face, including the end caps.
    if(U.x>119.9 && U.x<126.1){
        int trim=int(round(U.x));
        metal=trim==120?.83:trim==121?.37:trim==122?.74:trim==124?.32:.08;
        base*=1.-.52*metal;
        facadeGain=trim==121?.216:trim==123?1.:trim==125?1.:.506;
        if(scheme==3 && P.z<27.1 && trim!=123)facadeGain=.0;
        if(trim==123)glow+=base*(weather==3?.86:weather==1?.36:.094);
        if(scheme==15){
            float dusk=weather==3?1.:weather==1?.65:weather==2?.48:.1;
            // Light reflected onto the spandrels and warm corner arrows.
            if(trim==123)glow+=base*dusk*(C.b<.35?1.56:.295);
            if(trim==126||trim==122)glow+=base*vec3(1.,.735,.48)*dusk*.138;
        }
        if(scheme==14){
            // Warm light bouncing up from the concealed strip, strongest
            // on the underside. Keep the silhouette legible across water.
            float bounce=mix(.19,1.,smoothstep(-.46,.68,-n.z));
            float power=weather==3?1.:weather==2?.54:weather==1?.42:.07;
            glow+=vec3(1.,.58,.24)*power*(trim==123?.96:trim==122?.24:trim==126?.201*bounce:.054*bounce);
        }
        if(trim==125&&weather!=3)glow+=base*(1.+5.*pow(max(.0,cos(3.41*time)),6.));
    }
 }
 vec3 r=reflect(-v,n);
 vec3 directColor=weather==0?vec3(1.09,.972,.812):weather==1?vec3(2.04,1.11,.48):vec3(.21,.24,.26);
 vec3 indirect=weather==0?vec3(.158,.212,.318):weather==1?vec3(.155,.202,.266):vec3(.18,.269,.375);
 if(weather==3){directColor=vec3(.066,.113,.214);indirect=vec3(.054,.076,.147);}
 vec3 field=streetExposure(P,n);
 vec3 openLight=vaultLight(field,n);
 indirect*=openLight;
 // Light reflected off the forecourt reaches the rafters from below.
 if(layer==3 && scheme==9) {
    float albedo=weather==0?.146:weather==1?.105:weather==2?.038:.006;
    float facing=1.-smoothstep(-.4,.86,n.z);
    indirect+=vec3(1.,.836,.631)*albedo*facing*sqrt(max(vec3(.028),openLight));
 }
 if(weather>=2)directColor*=openLight;
 vec3 rgb=glow+base*(directColor*lit*max(0.,dot(n,sun))+indirect*(.76+.24*n.z));
 // Shade beneath the projecting court and a soft pool from the pendant.
 if((layer==0 || (scheme==3 && (layer==2||layer==3))) && P.z<27.1){
    vec2 local=P.xy-vec2(10985.55,5991.30);
    float radius=length(local);
    float span=max(abs(local.x),abs(local.y));
    if(span<45.){
        float cover=1.-smoothstep(29.,38.,span);
        float lamp=exp(-.023*radius*radius);
        float fixture=weather==3?1.:weather==1?.71:.47;
        if(layer==0){
            vec2 q=abs(local)-16.8;
            vec2 box=abs(q)-6.33;
            float pier=length(max(box,0.))+min(max(box.x,box.y),0.)-3.32;
            float aisle=abs(min(abs(local.x),abs(local.y))-4.96);
            float edge=exp(-.204*aisle*aisle);
            float falloff=exp(-.35*max(0.,pier));
            vec3 amber=vec3(1.,.601,.292)*fixture;
            rgb+=base*amber*(.184*edge*cover+.81*lamp+.261*falloff);
            rgb*=.41+.59*smoothstep(.0,1.71,pier);
            metal=max(metal,.12*cover);
        }else if(layer==3){
            rgb+=base*vec3(1.,.58,.26)*(.073+lamp*.351)*fixture;
        }
    }
 }
 if(metal>.01){
    bool tower=layer==2 && ((scheme>=2 && scheme<=8)||scheme==15);
    bool cap=layer==3 && U.x>=119.9 && U.x<=122.1 && scheme>=2 && scheme<=15;
    vec3 env=sky(r);
    if(layer==2||cap)env=belowGlass(P,r,env);
    if(captureEnv==0 && (layer==1||layer==2||layer==6||cap)){
        vec4 sampleCity=textureLod(environment,r,layer==1?2.3:cap?2.5:1.19);
        vec3 local=sampleCity.rgb+env*(1.-clamp(sampleCity.a,0.,1.));
        float reach=.87*(1.-smoothstep(70.,282.,dist))*(1.-smoothstep(133.,249.,P.z));
        env=mix(env,local,reach);
    }
    float b=pow(1.-clamp(dot(n,v),.0,1.),4.);
    float glint=pow(clamp(dot(r,sun),.0,1.),260.);
    float reflectance=layer==2?(tower?.414+.41*b:.206+.45*b):cap?.54+.29*b:.08+.28*b;
    env*=mix(vec3(1.),openLight,.62);
    if(tower)env*=vec3(.73,.91,1.);
    if(cap)env*=mix(vec3(1.),C,.67);
    float ground=(layer==2||cap)?mix(.31,1.,smoothstep(22.,78.,P.z)):0.25;
    rgb+=metal*(env*reflectance*mix(ground,1.,smoothstep(-.159,.062,r.z))+vec3(.94,.74,.52)*lit*glint*1.47);
    if(pool>0.)rgb+=pool*lit*vec3(1.,.64,.32)*glint*1.9;
 }
 if(dist<34. && layer!=7 && layer!=2)
    rgb+=shopFill(P,n,r,base,.011+metal*.064,.36-.176*metal)*(1.-smoothstep(24.,34.,dist));
 if((weather==3||weather==1) && dist<140. && layer!=7)
    rgb+=street(P,n,r,base,layer==4?.27:metal*.46)*(weather==3?1.:.36);
 if(layer!=7 && layer!=6)
    rgb+=concourseLight(P,n,r,base,.014+.068*metal,0.);
 if(finish==92||finish==94||finish==100){
    vec3 capture=sky(r);
    if(captureEnv==0){
       float blur=finish==94?1.18:finish==92?2.1:3.2;
       vec4 hit=textureLod(environment,r,blur);
       capture=mix(capture,hit.rgb,clamp(hit.a,0.,1.));
    }
    float fresnel=pow(1.-clamp(dot(n,v),0.,1.),4.);
    float coating=finish==92?.46:finish==94?.27:.075;
    vec3 sheen=finish==92?mix(vec3(.28),pow(base,vec3(.5)),.83):vec3(.66,.79,.85);
    rgb+=min(capture,vec3(2.6))*sheen*(coating+.42*fresnel);
 }
 if(promenade){
    float gloss=finish==92?.92:finish==100?.37:decking?.214+pool*.87:.051;
    rgb+=underWing(onPier,hanFrame(r),gloss,noise(onPier.xy*97.)*(.65-.38*pool));
    if(decking&&abs(onPier.x)<20.){
        vec2 box=abs(onPier.xy-vec2(sign(onPier.x)*6.58,6.79))-vec2(1.24,2.21);
        float bed=length(max(box,vec2(0.)));
        float console=length(vec2(onPier.x-8.*clamp(round(onPier.x/8.),-1.,1.),onPier.y-17.62));
        float shade=max(1.-smoothstep(.396,.827,console),1.-smoothstep(.0,.671,bed));
        rgb*=1.-.5*shade;
    }
 }
 if(fitting&&finish>0){
    // Receiver shadows smaller than the 13 cm probe spacing. Preserve
    // the gap between the two pressure plates and the circular spindle.
    if(clinic.z>.811&&clinic.z<1.149&&abs(clinic.x-8.78)<.765&&abs(clinic.y)<1.96){
        float radius=length(clinic.xy-vec2(8.536,0.));
        float ambient=1.-.34*(1.-smoothstep(.103,.246,radius));
        if(clinic.z<.922){
            vec2 q=vec2(clinic.x,abs(clinic.y));
            vec2 gap=max(abs(q-vec2(8.4055,1.072))-vec2(.128,.324),0.);
            vec2 feet=max(abs(q-vec2(8.861,1.072))-vec2(.074,.206),0.);
            float spindle=1.-smoothstep(.359,.446,radius);
            float seat=1.-smoothstep(.024,.101,min(length(gap),length(feet)));
            ambient*=1.-.69*max(seat,spindle);
        }
        rgb*=ambient*(finish==96?.655:.893);
    }
    float polish=finish==92?.93:finish==100?.66:finish==96?.34:.0;
    if(polish>.0){
        vec3 ref=reflectedPendants(clinic,clinicFrame(r),noise(clinic.xy*136.),polish);
        rgb+=ref*(.16+polish*1.29+pow(1.-clamp(dot(n,v),0.,1.),3.));
    }
 }
 if(finish==102){
    float wrap=.75+.25*dot(n,v);
    float paper=.89+.10*noise(P.xy*152.)+.064*noise(P.yz*84.);
    float seam=.78+.22*smoothstep(.00,.16,abs(fract(P.z*27.)-.5));
    rgb=base*(weather==3?2.62:weather==0?.74:1.71)*paper*seam*wrap;
 }
 if(layer==3&&U.x>116.&&U.x<118.){
    int mark=int(floor((fract(U.x)-.045)/.134));
    bool wire=U.x>=117.;
    int mask=int(wire?notes.x:notes.y);
    float pulse=float(mark==int(mod(notes.z,7.)))*exp(-4.3*fract(notes.z));
    bool hit=(mask & (1<<clamp(mark,0,6)))!=0;
    rgb=(wire?vec3(1.,.58,.17):vec3(.11,.96,.82))*(hit?1.+3.8*pulse:.035+.48*pulse);
 }
 if(layer==3&&U.x>=112.&&U.x<=115.){
    if(U.x<113.5){
        float echo=sin(listening.x*3.+P.x*4.);
        rgb=benchAccent()*(1.55+.28*echo+1.54*(1.-listening.z));
    }else{
        vec2 chart=vec2(U.x-114.,1.-U.y);
        float t=listening.x;
        float column=floor(chart.x*65.);
        float cycles=column*.364+3.28*t;
        float sampleA=sin(cycles)*.18+sin(column*.198+2.*t)*.175;
        float sampleB=sin(cycles*.7-.829*t)*.155+cos(column*.431-3.*t)*.12;
        float aa=min(.13,fwidth(chart.y));
        float stroke=.009+aa;
        float a=1.-smoothstep(.01,.01+stroke,abs(chart.y-.53-sampleA));
        float b=1.-smoothstep(.01,.01+stroke,abs(chart.y-.53-sampleB));
        vec2 grille=abs(fract(chart*vec2(12.,4.))-.5);
        float grid=smoothstep(.46,.5,max(grille.x,grille.y));
        float seek=1.-smoothstep(.002,.008+aa*.062,abs(chart.x-fract(t/2.4)));
        float edge=smoothstep(.0,.065,min(min(chart.x,1.-chart.x),min(chart.y,1.-chart.y)));
        rgb=vec3(.007,.026,.035)+edge*(.11*grid+1.75*a*benchAccent()+1.57*b*vec3(1.,.48,.11)+seek*vec3(.53,.81,.87));
    }
 }
 if(finish==104){
    if(fitting){
        float grain=noise(vec2(clinic.x*42.,clinic.y*45.)+clinic.z*10.);
        float rim=pow(1.-clamp(dot(n,v),.0,1.),3.);
        float wax=pow(clamp(dot(clinicFrame(r),normalize(vec3(.42,.17,1.))),.0,1.),12.);
        rgb=rgb*(.80+.27*grain)*vec3(.92,1.,.94)+base*rim*.34+vec3(.033,.049,.041)*wax;
    }
    float back=max(0.,dot(v,-sun));
    rgb+=base*directColor*(.124+.54*lit*pow(back,3.));
 }
 if(layer==3 && U.x>=-18.1 && U.x<=-16.99){
    // Narrow laminated timber on the station roof. The strip lights graze
    // each rib at a different angle as the eaves curl upwards.
    float grain=noise(P.xy*vec2(96.,3.)+noise(P.xy*.86)*1.7);
    float lamp=weather==0?.29:weather==3?.91:.67;
    vec3 spill=vec3(1.,.71,.38)*lamp*(.72+.28*grain);
    rgb=base*(spill+indirect*.47+directColor*lit*max(0.,dot(n,sun)));
 }
 if(layer==3 && U.x>=-5.1 && U.x< -3.9)
    rgb=vec3(1.,.74,.43)*(weather==3?2.4:.64);
 if(layer==3 && scheme==15 && U.x>=127.9 && U.x<=130.1){
    rgb=gridLights==4?vec3(.061,3.8,.837):float(gridLights)>U.x-127.95?vec3(4.8,.039,.019):vec3(.028,.021,.018);
 }
 if(layer==3 && U.x>=-8.1 && U.x<-6.9){
    rgb=pow(C,vec3(2.2))*(weather==3?1.85:.85);
 }
 if(layer==6&&U.x<1.5&&U.y>.78){
    rgb=base*(weather==3?1.63:1.12)*(.92+.08*sin(650.*U.y-time*5.));
 }
 // Crossing repeaters use the same phase as the overhead vehicle lenses.
 // Allow the junction to clear after amber. Pulse for the last three seconds.
 if(layer==3 && U.x > -12.1 && U.x < -9.9){
    bool pole=U.x > -11.5;
    float offset=pole?floor((U.y+.25)*.5):U.y;
    float phase=mod(cycle+offset,36.);
    bool walk=phase>=18. && phase<33.;
    float fade=walk && phase>30. ? .62+.38*cos(phase*12.56637) : 1.;
    rgb=(walk?vec3(.04,1.8,.82):vec3(1.5,.079,.018))*fade*(weather==3?.59:1.);
    if(pole){
        vec2 p=vec2(U.x+10.5,U.y-2.*offset);
        float stride=walk?.16*cos(phase*7.):0.;
        float icon=length(p-vec2(0.,.84))-.047;
        icon=min(icon,stroke(p,vec2(0.,.68),vec2(0.,.45))-.042);
        for(int i=-1;i<=1;i+=2){
            float s=float(i);
            icon=min(icon,stroke(p,vec2(.05*s,.46),vec2((walk?.16+stride*.65:.065)*s,.21)));
            icon=min(icon,stroke(p,vec2(.08*s,.67),vec2((.18-stride)*s,.48)));
        }
        // Each segment on the lower bar is one remaining second of green.
        float sec=(p.x+.45)*16.66667;
        bool bar=walk && sec>=0. && sec<ceil(33.-phase) && fract(sec)<.73 && abs(p.y-.08)<.034;
        float mask=bar?1.:1.-smoothstep(.035,.057,icon);
        rgb=mix(vec3(.01,.015,.022),rgb,mask);
    }
 }
 if(layer==3 && U.x < -13. && U.x > -17.){
    bool median=U.x< -15.;
    float edge=abs(U.x+(median?16.:14.));
    float spread=fwidth(U.y);
    float module=fract((U.y+.65*edge)/2.);
    float inset=smoothstep(.035,.096,module)*(1.-smoothstep(.77,.85,module));
    float pulse=pow(.5+.5*cos((U.y-7.*cycle)*.523599),6.);
    vec3 tint=median?vec3(1.,.51,.095):vec3(.15,.86,.93);
    float fine=(1.-smoothstep(.15,1.45,spread))*(1.-smoothstep(22.,72.,dist));
    pulse=mix(pulse,.2256,smoothstep(.8,5.1,spread));
    float lamp=mix(.355,inset*(1.-smoothstep(.29,.42,edge)),fine);
    rgb=rgb*.12+tint*lamp*(.267+1.18*pulse)*(weather==3?.54:1.);
 }
 if(layer==3 && U.x < -19.){
    int lens=int(round(-20.-U.x));
    float phase=mod(cycle+U.y,36.);
    int live=phase<13.5?2:phase<16.5?1:0;
    rgb=lens==live?(live==2?vec3(.07,5.,1.42):live==1?vec3(6.,2.1,.04):vec3(6.,.04,.04)):vec3(.018,.022,.028);
 }
 if(layer==3 && C.r>.999 && C.g>.999 && abs(C.b-.8)<.005)rgb=vec3(1.,.79,.53)*(weather==0?.62:weather==3?12.:4.);
 if(layer==3 && distance(C,vec3(178.,216.,227.)/255.)<.002)rgb+=C*(weather==3?1.62:.28);
 if(layer==7){
    vec3 dye=pow(leaf.rgb,vec3(2.2));
    float under=1.-smoothstep(.05,.47,U.y);
    float vein=smoothstep(.09,.39,leaf.g-leaf.r*.49);
    float glimmer=pow(max(0.,dot(-v,sun)),3.);
    float thin=.11+.52*vein;
    vec3 scattered=directColor*(.14+.14*under+lit*(.51+.45*thin*glimmer));
    rgb=dye*(indirect*(1.+.39*under)+scattered)*(C*.72+.36);
 }
 if(layer==6 && U.x>9.5){
    float grain=1.-.12*(1.-smoothstep(4.,12.,dist))*pow(abs(sin(U.y*12868.)),4.);
    rgb=base*grain*(weather==3?1.47:1.06);
    // Over the printed art a laminated cover catches nearby windows.
    // Keep a lid on peak radiance so an angled reflection cannot erase a choice.
    if(captureEnv==0 && dist<24.){
       vec4 ray=textureLod(environment,r,1.54);
       vec3 panes=ray.rgb+sky(r)*(1.-clamp(ray.a,0.,1.));
       float rim=pow(1.-clamp(dot(n,v),0.,1.),4.);
       float glass=(.022+.31*rim)*(1.-smoothstep(10.,24.,dist));
       rgb=mix(rgb,min(panes,vec3(1.3)),glass);
    }
    if(U.x<11.5){
        float y=fract(U.y*4096./896.);
        float scan=smoothstep(.74,.77,y)*(1.-smoothstep(.85,.88,y));
        rgb*=1.+scan*.32*sin(201.*y+time*1.47+sin(U.x*52.));
    }
 }else if(layer==6 && U.x>7.5){
    if(!gl_FrontFacing)rgb=vec3(.028,.04,.055);
    else rgb=base*(weather==3?1.36:1.);
 }else if(layer==6 && U.x>1.5)rgb=base*(weather==3?1.12:.92);
 if(layer==6 && U.x<1.5 && U.y<.78){
    if(U.y>.5&&!gl_FrontFacing) rgb=vec3(.094,.125,.143);
    else rgb+=base*(weather==0?.42:weather==3?1.97:1.15);
 }
 if(layer==4||layer==0||layer==3){
    vec3 delta=P-chassis;
    float x=dot(axis,delta),y=dot(vec3(-axis.y,axis.x,0),delta);
    float contact=(1.-smoothstep(.78,1.65,length(vec2(x*.48,y))))*(1.-smoothstep(.3,1.15,abs(delta.z)));
    rgb*=1.-.86*contact;
    if(x<-1.9&&x>-8.&&n.z>.6){
        float trail=exp(-abs(x+2.5)*1.05-abs(abs(y)-.82)*2.);
        rgb+=vec3(1.,.012,.002)*trail*(.022+.2*braking)*(weather==2?2.:1.);
    }
    if(weather==3 && x>2.1){
       float slope=delta.z/max(1.,x);
       float intensity=(1.-smoothstep(9.,53.,x))*(1.-smoothstep(.006,.066,slope));
       float cone=1.-smoothstep(.45,1.6+x*.17,abs(abs(y)-.99-x*.06));
       rgb+=base*vec3(.93,1.18,1.54)*cone*intensity;
    }else if(weather!=0 && x>2.2)
       rgb+=base*vec3(.47,.58,.7)*(1.-smoothstep(7.,34.,x))*(1.-smoothstep(.45,2.+x*.21,abs(y)));
 }
 if(layer==4&&weather==3&&P.x>23990.){
    float edgeGlow=pow(abs(U.y*.5-1.),4.);
    rgb+=mix(vec3(.54,.008,.092),vec3(.006,.32,.56),smoothstep(.4,3.6,U.y))*edgeGlow*(.4+.6*noise(P.xy*1.6));
 }
 // Recessed path lamps on the surveyed pedestrian strip. Adaptive lights
 // follow the two walkers, fading out when neither is nearby.
 if(layer==0 && (walkLights!=0 || locationPath!=0) && n.z>.64 && dist<100.){
    vec2 span=walkEnd.xy-walkStart.xy;
    vec2 axis=normalize(span),delta=P.xy-walkStart.xy;
    float along=dot(delta,axis);
    float across=abs(dot(delta,vec2(axis.y,-axis.x)));
    if(locationPath!=0 && along>0. && along<length(span)-1. && across<.32){
        float chevron=abs(fract((along+.73*across)/2.)-.53);
        float ink=(1.-smoothstep(.019,.033,chevron))*(1.-smoothstep(.24,.31,across));
        float pulse=.5+.5*cos(along*.71-time*2.7);
        rgb=mix(rgb,vec3(.31,.83,.79)*(.51+1.27*pulse),ink);
    }
    if(walkLights!=0 && along>=0. && along<length(span) && across<1.95){
        float seam=abs(across-1.06);
        float lamp=length(vec2(seam,max(0.,abs(fract(along)-.5)-.19)));
        float edge=1.-smoothstep(.042,.056,lamp);
        float inset=1.-smoothstep(.059,.087,lamp);
        float activeLamp=1.;
        if(walkLights==1){
            float reach=min(length(P.xy-walkPair.xy),abs(along-walkPair.z));
            activeLamp=1.-smoothstep(2.7,5.,reach);
        }
        vec3 tone=walkLights==1?vec3(.29,.82,.74):vec3(1.,.61,.26);
        float intensity=walkLights==3?.28:activeLamp;
        float illumination=weather==3?1.:.18;
        rgb=mix(rgb,vec3(.021,.029,.03),inset);
        rgb+=tone*intensity*(edge*1.42+illumination*(.17*exp(-lamp*6.)+.033*exp(-seam*2.)));
    }
 }
 if(dist>300.&&P.x<23500.){
    float transition=smoothstep(300.,1350.,dist);
    if(layer==0){
        float city=1.-smoothstep(.03,.11,abs(C.g-C.r));
        rgb*=1.-transition*(.09+.23*city);
    }
    if(layer==3&&n.z>.91&&metal<.18&&length(glow)<.2){
        rgb=mix(rgb,vec3(dot(rgb,vec3(.23,.68,.09))),transition*.27);
    }
    if(weather==3||weather==1){
        if(layer==4||layer==0){
            vec4 land=district(P.xy,.0);
            vec3 glowRoad=streetGrid(P.xy,land);
            float streak=layer==4?.56+.41*pow(max(0.,cos(U.x*1.3)),4.):.63;
            rgb+=glowRoad*transition*streak;
        }
    }
 }
 if(scheme>=2 && scheme<=13 && (layer==2||layer==3)){
    float lamps=weather==3?1.:weather==1?.26:0.;
    if(scheme==3 && layer==2 && P.z>496.)facadeGain*=.64;
    rgb+=facadeGain*facadeLight(P,C,dist,layer==2?1.:0.,lamps,time);
 }
 rgb=aerial(rgb,relativePos);
 // Reserve HDR alpha for wet surfaces.
 float surface=1.;
 if(n.z>.88){
    if((weather==1||weather==2) && layer==0 && metal>.01)
       surface=(weather==1?.027:.11)+.43*pool;
    if(decking&&weather!=0)surface=.046+.38*pool;
    if(layer==4||paint){
       if(weather==1)surface=.018+.386*pool;
       if(weather==3)surface=.07+.253*pool;
       if(weather==2)surface=.147+.401*pool;
       if(paint&&weather!=0)surface*=.526;
    }
 }
 frag=vec4(rgb,captureEnv==1?1.:surface);
}
