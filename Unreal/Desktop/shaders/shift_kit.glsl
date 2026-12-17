// Shift workers. Coordinates are metres on the fitted, unposed garment.
// The retroreflective repair is sewn through the sleeve, not the torso.
// x = -1 nurse, 1 standard coat, 2 mended coat; y = HandStory::Lamp,
// z = pressure on the internal load cell (also moves on a false positive).
uniform vec3 shiftKit;
float tapeBand(float d,float width,float aa){
    return 1.-smoothstep(width-aa,width+aa,abs(d));
}
float workPanels(inout vec3 albedo,inout float roughness,inout float fuzz,float response,float aa){
    float tube=smoothstep(.22,.8,sleeve);
    float side=abs(rest.y);
    float level=rest.z+.116*side;
    float shoulder=smoothstep(1.349-aa,1.349+aa,level)*smoothstep(.126,.174,side);
    float cuff=1.-smoothstep(1.05-aa,1.05+aa,rest.z);
    float waist=(1.-smoothstep(.964-aa,.964+aa,level))*(1.-tube);
    float patch=max(shoulder,max(tube*cuff,waist));
    // Graphite oilcloth edged with a narrow amber welt.
    vec3 oilcloth=vec3(.019,.032,.043)*response;
    float weld=tapeBand(level-1.362,.0026,aa)*smoothstep(.126,.174,side);
    float edge=tube*tapeBand(rest.z-1.051,.0032,aa);
    albedo=mix(albedo,oilcloth,patch);
    albedo=mix(albedo,vec3(.797,.337,.083)*response,max(weld,edge));
    roughness=mix(roughness,.42,patch);
    float tape=0.;
    if(shiftKit.x>1.5){
        // Sewn after the N42 stop. The visible dashes follow the arm
        // as the wearer raises it. A second, narrower strip sits below.
        float h=rest.z+.037*rest.x-.056*side-1.209;
        float stitch=tapeBand(abs(h)-.024,.001,aa);
        float tab=tapeBand(h,.020,aa);
        float fine=tapeBand(h+.037,.0045,aa);
        float yarn=.64+.31*cos((rest.x+side)*511.);
        float gaps=1.-smoothstep(.40,.50,abs(fract(28.*(rest.x+side)+13.*h)-.5));
        albedo=mix(albedo,oilcloth*1.45,tube*tapeBand(h,.027,aa));
        tape=tube*max(fine,tab*(.57+.43*gaps));
        albedo=mix(albedo,vec3(.566,.627,.605)*(.65+.35*response),tape);
        albedo+=tube*stitch*yarn*vec3(.74,.585,.363);
        roughness=mix(roughness,.26,tape);
        fuzz*=1.-tape;
    }
    return tape;
}
// The ceramic sleeve has three curved shells, a slotted load bridge and
// two sets of indicator windows. They are built in the same coordinates
// as Tools/cast/streetwear.py's hard surface, before the elbow bends.
vec3 loadCell(inout vec3 a,inout float r,float aa){
    float z=rest.z;
    vec2 p=rest.xy-vec2(.006,-.235+.010*(z-.88)/.18);
    float theta=atan(p.y/.915,p.x);
    float phase=fract(theta*(1.5/3.14159265));
    float arc=phase-.5;
    float slice=abs(arc);
    float core=tapeBand(z-.969,.041,aa);
    float shell=core*(1.-smoothstep(.451,.487,slice));
    float port=tapeBand(arc*.105,.017,aa)*tapeBand(z-.972,.031,aa);
    float inlay=tapeBand(arc*.105,.013,aa)*tapeBand(z-.972,.027,aa);
    float visible=1.-smoothstep(.0016,.0048,aa);
    float machined=.065*visible*noise(rest.xz*1476.+832.*p.y);
    vec3 graphite=vec3(.011,.021,.031)+machined*.37;
    vec3 shellPaint=vec3(.413,.468,.482)+machined;
    a=mix(a,shellPaint,shell*.87);
    a=mix(a,vec3(.083,.11,.12),core*smoothstep(.39,.47,slice));
    a=mix(a,vec3(.133,.177,.183),port);
    a=mix(a,graphite,inlay);
    a=mix(a,graphite,tapeBand(z-.896,.015,aa));
    float serial=tapeBand(z-.953,.003,aa)*inlay*step(.47,fract(arc*57.));
    a+=vec3(.46,.52,.535)*serial*visible;
    float contacts=0.;
    float bars=0.;
    float live=0.;
    for(int i=0;i<3;i++){
        float h=float(i);
        float dotRow=tapeBand(z-.989+h*.011,.00273,aa)*inlay;
        float band=tapeBand(z-.903+h*.009,.0027,aa);
        float slot=max(dotRow,band);
        contacts+=slot;
        bars+=slot*step(h+.5,abs(shiftKit.y));
        live+=tapeBand(z-.981+h*.009,.0014,aa)*tapeBand(slice*.105-.034,.004,aa)
              *smoothstep(h*.245,(h+1.)*.245,shiftKit.z);
    }
    // A copper end cap and spring witness mark stay visible without power.
    float cap=max(tapeBand(z-.932,.0035,aa),tapeBand(z-.874,.0019,aa));
    a=mix(a,vec3(.503,.228,.095),cap);
    a=mix(a,vec3(.165,.21,.215),clamp(contacts,0.,1.)*.68);
    r=mix(r,.29,shell);
    vec3 glow=shiftKit.y<0.?vec3(4.3,.16,.034):shiftKit.y<1.5?vec3(4.24,1.48,.076):
              shiftKit.y<2.5?vec3(.074,4.72,2.97):vec3(.358,6.5,1.71);
    return glow*bars+vec3(3.,.84,.11)*live;
}
