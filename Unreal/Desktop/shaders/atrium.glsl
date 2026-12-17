// Recessed double-height foyers. A finite architectural box, a bank
// of lifts, a mezzanine and hanging luminaires all share a metric ray.
// Read the two logo formats from the same print as the street signs.
float widthM=bytesIn.x/16.;
float company=bytesIn.y;
float heightM=5.94;
float extent=widthM*.5;
float depthM=7.4+finish*2.6;
vec2 rect=vec2(Pane.x-14.,Pane.y);
vec2 spot=vec2((rect.x-.5)*widthM,(1.-rect.y)*heightM);
vec2 ray=-Sight.xy/max(.008,Sight.z);
float radius=clamp(.64*max(foot.x*widthM,foot.y*heightM),.0006,.16);
vec2 farEdge=vec2(ray.x>0.?extent-spot.x:spot.x+extent,ray.y>0.?heightM-spot.y:spot.y);
vec2 bounds=farEdge/max(abs(ray),vec2(.0001,.0001));
float rear=min(depthM,min(bounds.x,bounds.y));
vec2 hit=spot+ray*rear;
float wallAA=clamp(radius*(1.+rear/max(.31,DistanceM)),.001,.24);
float power=.63+Night*.55;
vec3 amber=vec3(1.,.705,.366);
vec3 strip=company==5.||company==1.?vec3(.715,.928,1.):company==3.||company==6.?vec3(1.,.54,.274):vec3(1.,.818,.568);
vec3 wool=mix(vec3(.16,.196,.208),vec3(.242,.112,.059),finish);
vec3 stone=mix(vec3(.202,.187,.153),vec3(.098,.115,.133),finish);
vec3 tone=vec3(.04,.05,.06);
float nearWall=min(extent-abs(hit.x),depthM-rear);
if(rear>=depthM-.0001){
    // Bronze fins and a halo-lit maker's mark at the rear.
    float rib=fract((hit.x+extent)*5.25);
    float flute=sin(rib*6.283)*(.34-.34*smoothstep(.025,.198,wallAA));
    float column=fract((hit.x+extent)*.685);
    float graze=(.56+.44*sin(3.1416*column))*exp(-.81*(heightM-hit.y));
    tone=wool*(1.+flute)*(.422+1.76*graze+.319*Night)+strip*graze*.325;
    vec2 logo=vec2(hit.x/(widthM*.47)+.5,.5-(hit.y-3.85)/(widthM*.1175));
    if(min(min(logo.x,logo.y),min(1.-logo.x,1.-logo.y))>0.){
        vec2 start=vec2(fract(company*.5)*2048.,2048.+floor(company*.5)*256.);
        vec3 ink=READ_LANTERN((start+6.+vec2(1012.,244.)*logo)/vec2(2048.,4096.),
                              clamp(log2(max(wallAA*318.,1.)),.0,3.4)).rgb;
        tone=ink*ink*(1.63+.41*Night);
    }
    tone+=strip*(.43*exp(-19.*abs(hit.y-2.57))+.64*exp(-1.4*hit.y));
    tone*=.53+.47*smoothstep(.0,.39,extent-abs(hit.x));
}else if(bounds.x<bounds.y){
    // A travelling lift car behind the slatted side screen.
    float shaft=abs(rear-depthM*.66);
    float liftY=clamp(3.21+4.09*sin(.51*WetClock+finish*51.+(hit.x>0.?3.14:0.)),1.34,4.56);
    float cabin=abs(hit.y-liftY);
    float shaftEdge=1.-smoothstep(1.24-wallAA,1.26+wallAA,shaft);
    float track=exp(-37.*abs(shaft-1.21));
    float joint=abs(fract(rear*.78)-.5);
    float grill=1.-smoothstep(.013,.027+wallAA,joint);
    tone=stone*(.624+.425*sin(hit.y*1.08))+.128*strip;
    vec3 inside=vec3(.013,.022,.032)+vec3(.042,.06,.075)*grill;
    float window=1.-smoothstep(1.08-wallAA,1.12+wallAA,cabin);
    inside+=window*(strip*(.25+.72*exp(-2.7*abs(hit.y-liftY-.98)))+amber*.167);
    inside*=.4+.6*smoothstep(.008,.037+wallAA,shaft);
    inside+=strip*(track+1.3*exp(-18.*abs(cabin-1.143)));
    tone=mix(tone,inside,shaftEdge)+.41*strip*exp(-28.*abs(shaft-1.351));
    tone*=1.-.53*grill;
    tone+=strip*.69*exp(-25.*abs(hit.y-.21));
}else{
    // The lights at the perimeter have a soft reflection on large stone flags.
    vec2 grid=vec2(hit.x,rear)*vec2(.805,.535);
    vec2 lines=abs(fract(grid)-.5);
    float seam=1.-smoothstep(.001,.003+wallAA,min(lines.x,lines.y));
    float mottled=.055*sin(24.*grid.x+4.*sin(8.*grid.y))+ .04*cos(73.*grid.y+14.*grid.x);
    if(ray.y<0.){
        float pool=exp(-.81*nearWall);
        tone=stone*(1.+mottled*(1.-smoothstep(.0,.14,wallAA)));
        tone=tone*vec3(.73,.87,1.)*(.67+.4*pool)+strip*(.245*pool+.147*exp(-2.*abs(nearWall-.912)));
        tone+=strip*(.098+.081*cos(4.141*hit.x))*exp(-.64*nearWall);
        tone*=1.-.335*seam*(1.-smoothstep(.0,.07,wallAA));
        tone*=.43+.57*smoothstep(.0,.38,nearWall);
    }else{
        float slat=abs(fract(hit.x*5.25)-.5);
        tone=wool*(.97-.38*(1.-smoothstep(.026,.097,wallAA))*smoothstep(.28,.43,slat));
        float rail=abs(abs(hit.x)-extent*.59);
        float band=abs(fract(rear*.61)-.5);
        tone+=strip*(2.97*(1.-smoothstep(.029,.036+wallAA,rail))+.26*exp(-3.*rail)+
                     .69*exp(-12.*band)+.46*exp(-2.7*nearWall));
    }
}
// The gallery rail, supports and raised service desk sit at different depths.
for(int layer=0;layer<3;layer++){
    float z=layer==0?depthM*.74:layer==1?depthM*.57:depthM*.34;
    if(z>=rear)continue;
    vec2 uv=spot+z*ray;
    float atAA=clamp(radius*(1.+z/max(.31,DistanceM)),.001,.21);
    if(layer==0){
        float margin=extent-abs(uv.x);
        float rail=abs(uv.y-3.221);
        if(margin<widthM*.247){
            float pillar=1.-smoothstep(.085,.097+atAA,abs(margin-widthM*.2));
            tone=mix(tone,wool*(.77+.251*sin(uv.y)),pillar);
            if(uv.y>3.221&&uv.y<4.215)tone=mix(tone,vec3(.158,.278,.337),.245);
            tone+=strip*.265*exp(-42.*abs(uv.y-4.215));
            tone=mix(tone,wool*.53+strip*.874*exp(-55.*abs(uv.y-3.082)),1.-smoothstep(.135,.164+atAA,rail));
        }
    }else if(layer==1){
        float counter=abs(uv.x)-widthM*.241;
        float silhouette=max(counter,uv.y-1.16);
        float edge=1.-smoothstep(-atAA,atAA,silhouette);
        vec3 front=stone*(.75+.29*uv.y)+amber*(.498*exp(-4.8*uv.y)+.577*exp(-17.*abs(uv.y-1.054)));
        front*=.68+.32*smoothstep(.03,.19,uv.y);
        if(uv.y>1.08)front=wool*1.29;
        tone=mix(tone,front,edge);
        if(uv.y>1.16&&uv.y<1.49&&abs(uv.x+.78)<.34)
            tone=vec3(.016,.028,.042)+.054*strip*step(1.39,uv.y);
    }else{
        float dx=widthM/6.;
        float idx=floor(uv.x/dx+.5);
        float arc=abs(uv.x-idx*dx);
        float lower=3.49+.376*cos(idx*1.81+finish*27.);
        float cap=abs(uv.y-lower);
        if(uv.y>lower&&abs(idx)<2.5){
            float wire=1.-smoothstep(.007,.013+atAA,arc);
            tone=mix(tone,vec3(.089,.094,.11),wire*.87);
        }
        if(abs(idx)<2.5){
            float lens=length(vec2(arc,cap*.73));
            float bulb=1.-smoothstep(.189-atAA,.204+atAA,lens);
            tone=mix(tone,strip*(1.54+1.91*exp(-6.*lens)),bulb)+strip*.39*exp(-4.81*lens);
        }
    }
}
tone*=power;
// Brushed mullions, opening rails and the etched film at hand height.
float gate=abs(spot.x);
float frame=min(abs(gate-1.18),gate);
float joint=min(abs(spot.y-3.06),min(heightM-spot.y,spot.y));
float flanks=abs(fract((gate-1.18)/1.42+.5)-.5)*1.42;
if(gate>1.18)frame=min(frame,flanks);
float edge=min(min(extent-gate,frame),joint);
float alloy=1.-smoothstep(.012,.028+radius,edge);
float etched=1.-smoothstep(.035,.044+radius,abs(spot.y-1.244));
tone=mix(tone,vec3(.52,.63,.634),.34*etched);
tone*=.69+.31*smoothstep(.009,.081+radius,edge);
vec3 rim=vec3(.055,.066,.081)+strip*(.174*exp(-177.*abs(edge-.014)));
tone=mix(tone,rim,alloy);
float reflection=.148+.032*Rain+.475*pow(max(.0,1.-Sight.z),3.);
return SHOP_FINISH(tone,mix(reflection,.192,alloy));
