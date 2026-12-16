// Colour is linear. The alpha channel is the uncovered fraction of glass:
// an opaque screen must hide the projected room as well as the reflection.
// BayUV runs along the whole footprint and down from the surveyed roof.
if(Address<16. || Address>=240.)return vec4(Painted,Aperture);
int style=int(floor((Address-16.)/32.));
vec2 cell=fract(BayUV);
vec2 aa=clamp(Deriv*.62,vec2(.0003,.0003),vec2(.22,.22));
float fine=1.-smoothstep(.019,.145,max(Deriv.x,Deriv.y));
float x=min(cell.x,1.-cell.x);
float y=min(cell.y,1.-cell.y);
float vertical=abs(fract(BayUV.x*.5+.5)-.5)*2.;
float high=abs(fract(BayUV.y*.5+.5)-.5)*2.;
float joint=.034;
float rail=.026;
float depth=.09;
vec3 metal=vec3(.114,.202,.227);
float shutter=0.;
float material=1.;
if(style==0){
    // Sea-green glass. Every seventh storey vents the heat exchangers.
    shutter=1.-step(.95,fract((floor(BayUV.y)+Address+2.5)/7.)*7.);
    metal=vec3(.18,.34,.35);
    rail=.047;
    Painted*=vec3(.56,.96,.85);
}else if(style==1){
    // A warm hotel, pairs of windows in a deep brushed brass surround.
    joint=.073;
    rail=.098;
    depth=.15;
    metal=vec3(.483,.269,.132);
    Painted*=vec3(.95,.69,.58);
    x=vertical;
}else if(style==2){
    // Graphite and aluminium with narrow vertical light wells.
    metal=vec3(.067,.085,.11);
    joint=.112;
    rail=.043;
    depth=.155;
    y=high;
    Painted*=vec3(.44,.57,.69);
    shutter=1.-step(.95,fract((floor(BayUV.y)+Address+.5)/11.)*11.);
}else if(style==3){
    // Unglazed stoneware piers surrounding a double-height recess.
    metal=vec3(.58,.549,.49);
    joint=.116;
    rail=.162;
    x=vertical;
    y=high;
    depth=.19;
}else if(style==4){
    // Ribbed terracotta tiles and a lintel of blackened steel.
    joint=.109;
    rail=.132;
    metal=vec3(.469,.157,.076);
    material=.90+.1*cos(6.2831853*cell.x*19.)*(1.-smoothstep(.012,.047,Deriv.x));
    depth=.145;
}else if(style==5){
    // A stretcher bond with recessed mortar, around the old sash windows.
    vec2 p=BayUV*vec2(13.,36.);
    p.x+=fract(floor(p.y)*.5);
    vec2 seam=min(fract(p),1.-fract(p));
    float grout=1.-smoothstep(.034,.073,min(seam.x*2.23,seam.y));
    float grain=fract(dot(floor(p),vec2(.819,1.427)));
    float sharp=1.-smoothstep(.21,.93,max(Deriv.x*13.,Deriv.y*36.));
    vec3 clay=mix(Painted*(.915+.36*(grain-.5)*sharp),vec3(.32,.279,.251),grout*.71*sharp);
    return vec4(mix(Painted,clay,1.-Aperture),Aperture);
}else{
    // Light-coloured apartment panels. A coloured tile accents the loggia.
    float post=1.-smoothstep(.071-aa.x,.079+aa.x,x);
    float panel=smoothstep(.797-aa.y,.81+aa.y,cell.y);
    vec3 stripe=mix(vec3(.152,.251,.235),vec3(.349,.218,.145),step(.5,fract(Address*.753)));
    vec3 precast=mix(Painted,stripe,panel*post*.82);
    return vec4(precast*(.94+.06*cell.y),Aperture);
}
float pier=1.-smoothstep(joint-aa.x,joint+aa.x,x);
float belt=1.-smoothstep(rail-aa.y,rail+aa.y,y);
float trim=max(pier,belt);
float edge=min(x-joint,y-rail);
float occlusion=smoothstep(-.004,depth,edge);
float slope=mix(.58,1.14,smoothstep(.0,.12,cell.x));
float glint=1.-smoothstep(.002,.009+aa.x,abs(x-joint+.014));
float front=1.-smoothstep(.0,.027+aa.y,cell.y);
vec3 frame=metal*(material*slope+.49*front+.42*glint*fine);
vec3 recessed=Painted*(.32+.68*occlusion);
if(shutter>.5){
    float slot=.5+.5*cos(6.2831853*cell.y*16.);
    float vent=mix(.42,slot*slot,1.-smoothstep(.015,.052,Deriv.y));
    recessed=metal*(.098+.38*vent);
}
float openGlass=(1.-trim)*(1.-shutter);
return vec4(mix(recessed,frame,trim),Aperture*openGlass);
