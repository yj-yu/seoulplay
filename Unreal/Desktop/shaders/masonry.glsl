// Metres east, south, up. RGB is the linear colour of the finish and W
// is relief in metres. Match the same courses across triangulated arches.
// Design, Site, Axis, Paint, Pixel, Rain, Grain, HandCut.
vec3 base=Paint*Paint;
float h=Site.z;
float horizontal=step(.69,abs(Axis.z));
float along=abs(Axis.x)>abs(Axis.y)?Site.y:Site.x;
vec2 st=horizontal>.5?Site.xy:vec2(along,h);
float nearFace=1.-smoothstep(.12,.59,Pixel);
float textureFine=1.-smoothstep(.019,.107,Pixel);
float lift=0.;
float moisture=Rain*(.74+.26*horizontal);
float red=Paint.r-Paint.g;
float moss=Paint.g-Paint.r;
float blue=Paint.b-Paint.r;
float banding=.56+.2*cos(st.x*1.7+sin(st.y*4.6))+.24*cos(st.y*2.1+sin(st.x*1.4));
float grain=(Grain-.49)*textureFine;
if(HandCut>.5){
    base*=.96+grain*.51+.055*banding-.167*moisture;
    return vec4(base,grain*.00076);
}
bool gate=Design==9;
bool civic=Design==12;
bool brick=civic&&red>.109&&Paint.g<.396;
bool dressed=(gate||civic||Design==13)&&abs(red)<.119&&blue<.066&&Paint.g>.37;
if(dressed||brick){
    // Grey granite base courses and the much finer brickwork on the
    // former railway hall. Quoins and cornices remain separate stones.
    vec2 size=brick?vec2(.243,.081):gate?vec2(1.18,.46):vec2(.883,.412);
    if(gate&&Site.x<0.&&Site.y<0.)size=vec2(1.14,.493);
    vec2 uv=st/size;
    uv.x+=.5*step(.5,fract(.5*floor(uv.y)));
    vec2 block=floor(uv);
    vec3 key=fract(block.xyx*vec3(.11369,.12721,.10971));
    key+=dot(key,key.yzx+33.33);
    key=fract((key.xxy+key.yzz)*key.zyx);
    vec2 q=(.5-abs(fract(uv)-.5))*size;
    float seam=brick?.0049:.0093;
    float chamfer=brick?.0028:.0135;
    float edge=min(q.x,q.y)-.006*max(0.,.18-grain-.43*key.y);
    float spread=.00066+Pixel*.38;
    float area=min(1.,(seam+.5*chamfer)/spread);
    float fill=smoothstep(seam-.5*chamfer-spread,seam+chamfer+spread,edge);
    float joint=area*(1.-fill);
    float lip=area*smoothstep(seam-spread,seam+chamfer+spread,edge)*
                      (1.-smoothstep(seam+chamfer-spread,seam+2.2*chamfer+spread,edge));
    float detail=1.-smoothstep(.31*size.y,.95*size.y,Pixel);
    float patina=1.-smoothstep(.002,.25*size.y,edge);
    vec3 grade=mix(vec3(.67,.75,.85),vec3(1.06,1.0,.87),key.x);
    float tone=.76+.36*key.z+.126*banding-.26*patina;
    if(brick){
        vec3 fire=mix(vec3(.154,.031,.016),vec3(.421,.109,.048),key.y);
        vec3 cement=vec3(.334,.255,.181);
        base=mix(base*1.08,fire*(.64+.65*key.x),.62*detail);
        base=mix(base,cement,joint*.68);
        base*=1.-.117*patina*detail+.13*lip;
    }else{
        base*=mix(vec3(.827,.848,.859),grade*tone,detail);
        base*=1.-.94*joint+.26*lip;
    }
    float streak=sin(st.x*18.5+.44*sin(st.y*3.4))*cos(st.x*37.2+st.y*.6);
    base*=.96+.92*grain+.044*streak*nearFace;
    base*=1.-moisture*(.21+.19*patina*detail);
    lift=detail*(brick?.0048:.015)*(fill-.35+.21*key.z)+grain*.0015;
}else if(gate&&blue>.005&&Paint.g<.429&&moss<.097){
    // Overlapping grey giwa. Follow the ridge, with a round cap over
    // each butt seam and shorter overlaps down the slope.
    vec2 run=abs(Axis.x)>.38?vec2(Site.y,Site.x):Site.xy;
    if(horizontal<.5)run=vec2(along,h);
    vec2 plate=run*vec2(4.16,2.48);
    vec2 q=fract(plate)-.5;
    float cover=1.-smoothstep(.127,.194,abs(q.x));
    float flange=1.-smoothstep(.041,.124,.5-abs(q.y));
    float shape=.83+.38*cover-.38*flange+.12*cos(6.283*q.x);
    base*=mix(.84,shape+.39*grain,textureFine)*(1.-.33*moisture);
    lift=(.034*cover-.011*flange)*textureFine;
}else if(gate&&moss>.079&&Paint.b<Paint.g){
    // Bands of lotus petals beneath the overhang. Ornaments fade to
    // the mean pigment before individual strokes become subpixel.
    vec2 vine=horizontal>.5?Site.xy:vec2(along,h);
    vec2 cell=fract(vine*vec2(1.64,2.47))-.5;
    vec2 bulb=cell*vec2(1.23,1.);
    float rad=length(bulb);
    float angle=atan(bulb.y,bulb.x+.000001);
    float crown=.261+.069*cos(angle*6.);
    float aa=clamp(1.58*Pixel,.01,.18);
    float petal=1.-smoothstep(crown-aa,crown+aa,rad);
    float margin=1.-smoothstep(.018,.032+aa,abs(rad-crown));
    float stamen=1.-smoothstep(.058,.111+aa,rad);
    float lines=1.-smoothstep(.014,.034+aa,abs(abs(cell.y)-.421));
    vec3 pigment=mix(base,vec3(.053,.218,.202),.51+petal*.49);
    pigment=mix(pigment,vec3(.32,.048,.018),petal);
    pigment=mix(pigment,vec3(.66,.451,.21),max(stamen,max(margin,lines))*.76);
    base=mix(base*1.14,pigment,textureFine*.86)*(.93+.46*grain-.18*moisture);
    lift=lines*.003*textureFine;
}else if(gate&&(red>.16||Paint.g<.18)){
    // Oiled pillars and the muntins on inset wooden doors.
    float stained=smoothstep(.11,.29,red);
    float fibre=sin(st.x*154.+2.8*sin(h*3.7+st.x*37.));
    base*=.93+textureFine*(.104*fibre+.38*grain);
    if(stained<.48&&horizontal<.5){
        vec2 q=abs(fract(st*vec2(6.4,4.5))-.5);
        float bars=smoothstep(.343,.431,max(q.x,q.y));
        vec3 lightWood=vec3(.167,.073,.031)*(.54+.21*banding+.11*fibre);
        base=mix(vec3(.016,.015,.012),lightWood,bars*textureFine);
        lift=.014*bars*textureFine;
    }
    base*=1.-.16*moisture;
}else if(civic&&moss>.11&&Paint.b<Paint.g){
    // Patinated copper dome with standing seams up the gores.
    vec2 uv=vec2(along*1.64,h*.86);
    vec2 q=abs(fract(uv)-.5);
    float rib=smoothstep(.426,.479,max(q.x,q.y));
    base*=.83+.39*banding+grain*.93+rib*.28*nearFace;
    lift=.019*rib*nearFace;
}else if((Design==11||Design==10||Design==13||Design==2)&&Paint.g>.32){
    // Brushed metal shells, with sealed panel edges and a lock pin.
    vec2 q=abs(fract(st*vec2(.61,1.04))-.5);
    float lip=1.-smoothstep(.001,.016+.58*Pixel,.5-max(q.x,q.y));
    float bolt=1.-smoothstep(.004,.014+.55*Pixel,length(q-.457));
    float energy=min(1.,.019/max(.001,Pixel));
    base*=.92+.17*banding+.31*grain-(.67*lip+.49*bolt)*energy;
    base*=1.-.22*moisture;
    lift=-.008*lip*energy;
}else{
    base*=.953+.12*banding+.54*grain-.134*moisture;
}
return vec4(max(base,vec3(0.,0.,0.)),lift);
