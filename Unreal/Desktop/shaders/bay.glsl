// One bay spans BOTH panes and a full 3.3 m floor. This function body
// is also used by the Unreal Wall and Office materials. The room frame
// is X along the facade, Y up, Z pointing into the room.
// BayUV, ToViewer, Clock, Office, NightLevel, Glazing, Footprint, Address.
vec2 ID=floor(BayUV);
vec2 local=fract(BayUV);
local.y=1.-local.y;

// One switch per group of four bays, not one switch per pane. Keep the
// number and colour of lit windows independent of LOD and camera angle.
vec2 suiteID=floor(BayUV*vec2(.25,1.));
bool planned=Address>=16. && Address<240.;
int style=int(floor((Address-16.)/32.));
vec2 suiteSeed=suiteID+(planned ? vec2(1.71,.751)*Address : vec2(0.,0.));
vec3 keys=fract(vec3(suiteSeed.x,suiteSeed.y,suiteSeed.x)*vec3(.15131,.24367,.16263));
keys+=dot(keys,keys.yzx+19.79);
keys=fract((keys.xxy+keys.yzz)*keys.zyx);
vec2 home=ID+(planned ? vec2(.423,.967)*Address : vec2(0.,0.));
vec3 decor=fract(vec3(home.x,home.y,home.y)*vec3(.1031,.1939,.0973));
decor+=dot(decor,decor.yzx+33.33);
decor=fract((decor.xxy+decor.yzz)*decor.zyx);
float on=smoothstep(.42,.59,keys.x+.16*Office-.22*NightLevel*Office);
float powered=on*smoothstep(.05,.24,decor.z+.08*Office);
vec3 rgb=mix(vec3(1.,.543,.249),vec3(.58,.789,1.),
             smoothstep(.47,.94,keys.y+.198*Office));
// Different uses, colour temperatures and occupancy by address. Neighbours
// share a plant floor even where the surveyed wall turns around a corner.
float loadFactor=1.;
if(planned){
    float floorSeed=fract((floor(BayUV.y)+1.)*.38196+Address*.3829);
    float tenancy=fract(Address*.61803);
    float group=fract(keys.y*.504+keys.x+Address*.131);
    float presence=keys.x+.08*(tenancy-.5)+.154*(floorSeed-.5);
    if(style==0){
        rgb=mix(vec3(.39,.799,.86),vec3(1.,.704,.425),smoothstep(.67,.86,keys.y));
        loadFactor=.63;
    }else if(style==1){
        rgb=mix(vec3(1.,.358,.119),vec3(1.,.767,.512),decor.z);
        presence=decor.z*.71+keys.y*.29+.065;
        loadFactor=.74;
    }else if(style==2){
        rgb=mix(vec3(.443,.64,1.),vec3(.922,.941,1.),keys.y);
        presence+=.13-.313*NightLevel;
        loadFactor=.84;
    }else if(style==3){
        rgb=mix(vec3(.524,.69,.83),vec3(1.,.663,.291),floorSeed);
        presence=.48*presence+.52*floorSeed+.045;
        loadFactor=.67;
    }else if(style==4){
        rgb=mix(vec3(1.,.397,.163),vec3(.585,.832,.903),smoothstep(.42,.78,keys.y));
        loadFactor=.75;
    }else{
        rgb=mix(vec3(1.,.472,.195),vec3(.702,.821,1.),smoothstep(.52,.831,keys.y));
        presence=.52*decor.x+.48*presence+.05;
    }
    // A small subset of occupied suites gradually switch between work
    // and standby. Far and near windows use precisely the same envelope.
    float cycle=fract(Clock*.0083+keys.z+.34*floorSeed);
    float dim=smoothstep(.24,.28,cycle)*(1.-smoothstep(.68,.72,cycle));
    float demand=1.-.85*dim*step(.878,group)*Office;
    powered=smoothstep(.427,.598,presence+.15*Office*(1.-NightLevel))*
            (.29+.71*smoothstep(.086,.317,decor.y))*demand;
    loadFactor*=.76+.41*tenancy;
}
float energy=(.64+.36*keys.z)*(.035+.87*NightLevel)*powered*loadFactor;
vec3 daylight=vec3(.019,.028,.043)*(.42+.58*decor.x)*(1.-.82*NightLevel);
vec3 source=rgb*energy+daylight;
float distanceFade=1.-smoothstep(.119,.44,Footprint);
float blind=step(.56,decor.x);
float blindLevel=blind*(.17+.77*decor.y);
vec3 average=source*(.62-.23*blindLevel);
if(distanceFade<.002 || Glazing<.02)
    return Glazing*average;

// A shallow oblique ray terminates on the nearest reveal, well before
// the far wall. Use a signed eye vector, not a mirrored copy per window.
vec2 slope=-ToViewer.xy*vec2(1.57,1.31)/max(.045,abs(ToViewer.z));
vec2 direction=step(vec2(0.,0.),slope);
vec2 limits=mix(local,1.-local,direction)/max(abs(slope),vec2(.0001,.0001));
float exitDepth=min(1.,min(limits.x,limits.y));
vec2 pointOnWall=local+slope*exitDepth;
float side=step(limits.x,min(1.,limits.y));
float back=step(1.,exitDepth)*(1.-side);
float level=1.-side-back;
float ceiling=direction.y*level;
float aa=clamp(.72*Footprint,.007,.103);
float x=mix(pointOnWall.x,exitDepth,side);
float y=pointOnWall.y;
float jamb=smoothstep(.0,.17,min(x,1.-x));
float skirting=1.-smoothstep(.061-aa,.068+aa,y);
float architrave=smoothstep(.91-aa,.93+aa,y);
float plaster=(.41+.37*y)*(.64+.36*jamb)*(.98-.31*side);
vec3 wallTone=mix(vec3(.82,.88,.94),vec3(1.05,1.,.89),decor.y);
vec3 interior=wallTone*plaster*(1.-.65*skirting-.39*architrave);
// Low filing cabinet or a picture on the rear wall.
vec2 art=abs(vec2(x,y)-vec2(.32+.34*decor.x,.59));
float frame=max(art.x-.219,art.y-.128);
float printMask=(1.-smoothstep(-aa,aa,frame))*back*step(.42,decor.y);
vec3 pigment=mix(vec3(.129,.102,.093),vec3(.36,.46,.41),
                 1.-smoothstep(-aa,aa,frame+.026));
pigment*=.71+.25*cos(12.6*(x+y+decor.z))+.104*cos(22.5*y);
interior=mix(interior,pigment,printMask);

// Inset fluorescent fittings, with timber rails in residential ceilings.
float band=abs(exitDepth-.54);
float trim=1.-smoothstep(.024-aa,.04+aa,band);
float fixture=trim*(1.-smoothstep(.27-aa,.29+aa,abs(pointOnWall.x-.5)));
float grid=abs(fract(exitDepth*4.)-.5);
float panel=1.-smoothstep(.012-aa,.023+aa,grid);
float lamp=fixture*mix(.77,1.65,Office);
vec3 roof=vec3(.95,.956,.94)*(.8-.168*panel+lamp);
interior=mix(interior,roof,ceiling);
interior=mix(interior,vec3(.139,.116,.093),level-ceiling);

// A desk at 1.8-2.5 m with a monitor, partition and bookcase. These
// planes are clipped by the side reveals, not pasted on top of the pane.
float depth=.42+decor.y*.16;
vec2 table=local+slope*depth;
float furniture=step(depth,exitDepth);
float activity=fract(decor.z*5.3+keys.x);
float mirror=step(.5,fract(decor.y*6.67));
table.x=mix(table.x,1.-table.x,mirror);
if(furniture>.5){
    float shelfWidth=.15+.14*decor.z;
    float shelf=(1.-smoothstep(shelfWidth-aa,shelfWidth+aa,table.x))*
                (1.-smoothstep(.61-aa,.62+aa,table.y))*step(.51,decor.x);
    float tiers=abs(fract(table.y*8.3)-.5);
    float spines=fract(table.x*16.);
    float rib=1.-smoothstep(.02-aa,.085+aa,tiers);
    float book=step(.19,spines)*step(.27,tiers+.88*fract(.618*floor(table.x*16.)));
    vec3 papers=mix(vec3(.177,.116,.065),vec3(.25,.254,.21),book);
    interior=mix(interior,papers*(1.-.66*rib),shelf);

    float sill=1.-smoothstep(.105-aa,.114+aa,table.y);
    float workstation=step(.35,activity)*Office;
    float desk=1.-smoothstep(.214-aa,.243+aa,table.y);
    float veneer=smoothstep(.182-aa,.215+aa,table.y);
    interior=mix(interior,vec3(.086,.063,.044)+vec3(.11,.079,.044)*veneer,
                 max(workstation*desk,sill));
    vec2 screenPos=table-vec2(.38+.31*decor.y,.367);
    screenPos.x*=1.+.9*fract(decor.y*24.23);
    screenPos.y+=.035*screenPos.x*decor.x;
    vec2 monitor=abs(screenPos);
    float bezel=max(monitor.x-.118,monitor.y-.065);
    float post=max(monitor.x-.016,abs(screenPos.y+.10)-.046);
    float foot=max(monitor.x-.083,abs(table.y-.248)-.013);
    float screen=1.-smoothstep(-aa,aa,min(min(post,foot),bezel));
    vec3 status=mix(vec3(.33,.529,.59),vec3(.121,.132,.144),step(-.056,screenPos.x));
    float led=1.-smoothstep(.009-aa,.014+aa,length(screenPos-vec2(.014,-.012)));
    vec3 data=mix(status,vec3(.054,.064,.075),step(.067,screenPos.x));
    vec3 panelColor=mix(vec3(.024,.027,.035),data+led*.116,
                  (1.-smoothstep(-aa,aa,bezel+.013))*step(.39,decor.x));
    interior=mix(interior,panelColor,screen*workstation);

    // Irregular silhouette of a small plant and pot near the end.
    vec2 leaf=table-vec2(.162,.389+.053*decor.y);
    leaf.y-=workstation*.091;
    float pot=max(abs(leaf.x)-.058-.09*leaf.y,abs(leaf.y+.204)-.088);
    float stalk=max(abs(leaf.x)-.011,abs(leaf.y+.08)-.05);
    float blade=length(leaf*vec2(1.26,.82))-.103;
    float branch=length((leaf-vec2(.046,.022))*vec2(1.36,1.12))-.059;
    float canopy=min(branch,blade)+.018*sin(leaf.y*94.+leaf.x*27.)*cos(leaf.x*95.-leaf.y*25.);
    float plant=(1.-smoothstep(-aa,aa,min(pot,min(stalk,canopy))))*(1.-shelf);
    vec3 tint=mix(vec3(.069,.114,.048),vec3(.24,.174,.119),step(0.,-pot));
    interior=mix(interior,tint,plant*step(.62,decor.z));

    // A mesh chair back at a second depth in front of the screen.
    vec2 seat=local+slope*(depth-.12);
    vec2 chair=abs(seat-vec2(.36+.20*decor.x,.25));
    float pad=length(max(chair-vec2(.057,.105),vec2(0.,0.)))-.032;
    float swivel=(1.-smoothstep(-aa,aa,pad))*smoothstep(.38,.47,activity);
    interior=mix(interior,vec3(.064,.077,.083),swivel*Office*.91);
}

// Someone passing behind a bank of windows stays in one coordinate
// system across all four bays. Pause behind a partition at the ends.
if(keys.z>.56 && powered>.02 && Office>.5 && exitDepth>.31 && Footprint<.16){
    float t=fract(Clock*.066+keys.y*14.2);
    float stepPhase=Clock*10.7+keys.z*176.;
    float along=mix(t,1.-t,step(.74,keys.z))*6.6-1.3;
    vec2 q=local+slope*.31;
    q.x+=ID.x-suiteID.x*4.-along;
    q.y-=.006*sin(stepPhase);
    vec2 head=vec2(q.x-.009*sin(stepPhase*.5),q.y-.492);
    float skull=length(head*vec2(1.09,.92))-.035;
    float shoulders=abs(q.x)-(.094-.044*smoothstep(.355,.454,q.y));
    float torso=max(shoulders,q.y-.462+1.73*q.x*q.x);
    float moving=1.-smoothstep(-aa*.8,.8*aa,min(skull,torso));
    interior*=1.-.862*moving*(1.-smoothstep(.052,.16,Footprint));
}

// Ribs behind a rolled shade, a translucent sheer and the deep sill.
float shade=smoothstep(1.-blindLevel-aa,1.-blindLevel+aa,local.y)*blind;
float slat=.395+.064*cos(125.66*local.y)*(1.-smoothstep(.012,.061,Footprint));
float curtain=1.-smoothstep(.0,.165+.1*decor.x,min(local.x,1.-local.x));
float fold=.54+.136*cos(81.*local.x)*(1.-smoothstep(.018,.089,Footprint));
interior=mix(interior,vec3(.96,1.,.97)*slat,.87*shade);
interior=mix(interior,vec3(1.,.93,.84)*fold,(1.-Office)*curtain*.92);
float recess=smoothstep(.0,.15,exitDepth);
interior*=.56+.44*recess;
return Glazing*mix(average,source*interior,distanceFade);
