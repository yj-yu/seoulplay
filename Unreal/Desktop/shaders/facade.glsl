// Architectural lighting for surveyed meshes, in metres east, south, up.
// The same strips, washes and interior floors survive a tile handoff.
// Also compiled as a Custom expression by metro_materials.py.
if(NightLevel<.001||Design<2||Design>13)return vec3(0.,0.,0.);
float h=Site.z;
float reach=smoothstep(520.,4250.,Range);
float salt=clamp(Range*.00069,.032,1.8);
float strip=1.-Glass;
vec3 gold=vec3(1.,.514,.207);
vec3 pearl=vec3(.854,.906,1.);
vec3 moon=vec3(.357,.661,1.);
vec3 beacon=vec3(1.,.053,.011)*(1.05+5.5*pow(max(0.,cos(3.41*Clock)),6.));
vec3 light=vec3(0.,0.,0.);
if(Design==2){
    vec2 d=Site.xy-vec2(899.98,1697.52);
    float radius=length(d);
    if(h>496.12)return NightLevel*beacon*3.8;
    if(h>432.){
        // The red and white antenna is lit from below, not self-luminous.
        float red=step(.18,Paint.r-Paint.g);
        light=mix(pearl,vec3(1.,.102,.039),red)*(.093-.068*smoothstep(431.,496.,h));
        float rail=abs(fract((h-448.25)/24.+.5)-.5)*24.;
        light+=beacon*.61*red*(1.-smoothstep(.38,1.13+salt,rail));
    }else if(h>395.){
        // Four dining levels behind the wraparound glazing. Use actual
        // slab elevations, not the local texture phase on each segment.
        float ring=abs(fract((h-401.6)*.2+.5)-.5)*5.;
        float rail=1.-smoothstep(.115,.57+salt,ring);
        float tier=smoothstep(399.3,400.8,h)*(1.-smoothstep(422.1,423.9,h));
        vec2 radial=d/max(.1,radius);
        vec2 twice=vec2(2.*radial.x*radial.y,radial.x*radial.x-radial.y*radial.y);
        float bay=.5+.5*cos(9.*twice.x+5.*twice.y+3.7*floor((h-401.6)*.2));
        float shade=mix(.085+.68*bay,.44,reach);
        light=gold*(.007+.23*shade)*tier*Glass;
        light+=mix(moon,pearl,rail)*(.02+rail*.92)*tier*strip;
        light+=vec3(.063,.19,.42)*(.30+.59*exp(-.28*abs(h-424.2)))*(1.-tier);
        light+=pearl*(1.27*exp(-abs(h-425.)/(.31+salt))+
                      1.34*exp(-abs(h-400.)/(.42+salt)));
    }else if(h>275.&&radius<7.7){
        // Fan-shaped pools overlap at the middle of the fluted shaft.
        vec2 radial=d/max(.1,radius);
        float ribs=radial.x*radial.x-radial.y*radial.y;
        ribs=2.*ribs*ribs-1.;
        ribs=2.*ribs*ribs-1.;
        float beam=pow(clamp(.5+.5*ribs,0.,1.),2.);
        float down=exp(-.043*(395.-h)),up=exp(-.061*(h-275.));
        float paint=clamp((Paint.r-.37)*1.55,.21,.98);
        light=mix(vec3(.028,.087,.213),vec3(.066,.33,.58),up+down*.86);
        light*=paint*(.39+(.62+1.74*beam)*(up+down)+.54*beam);
    }else{
        light=gold*(.087*Glass+.023*strip)*smoothstep(253.,277.,h);
    }
}else if(Design==3){
    vec2 d=Site.xy-vec2(10985.6,5991.3);
    if(h>577.35&&Paint.r-Paint.g>.25)return NightLevel*beacon*3.1;
    // Jamsil's divided lantern. The curved silver fins converge as the
    // crown tapers, with a warmer interior at the observation gallery.
    float fin=abs(d.x);
    float seam=1.-smoothstep(.41,1.81+salt,fin);
    float spine=1.-smoothstep(.64,1.9+salt,abs(d.y));
    float edge=max(seam,spine*.58);
    float taper=smoothstep(483.,573.,h);
    float crown=smoothstep(495.6,498.,h);
    float gallery=smoothstep(472.,480.,h)*(1.-smoothstep(488.,494.,h));
    float ribs=(.037+.16*smoothstep(295.,490.,h))*strip;
    light=moon*(ribs+.003+.37*edge)*smoothstep(34.,70.,h);
    light+=gold*gallery*(.13+.14*strip);
    light+=pearl*(1.06*exp(-abs(h-496.)/(.64+salt))+.65*exp(-abs(h-49.)/(.41+salt)));
    light+=mix(moon,pearl,taper)*(.49*strip+.032*Glass+.52*edge+.36*taper*taper)*crown;
}else if(Design==4){
    vec2 d=Site.xy-vec2(-3326.55,5225.8);
    // The bronze curtain wall steps inward every eight storeys.
    float a=abs(dot(d,vec2(.929,-.37)));
    float b=abs(dot(d,vec2(.37,.929)));
    float inset=floor(clamp((h-40.2)/32.,0.,7.));
    float edge=1.-smoothstep(.61,2.4+salt,abs(a-25.+inset));
    float edge2=1.-smoothstep(.4,1.8+salt,abs(b-13.+.6*inset));
    float crown=smoothstep(262.,266.,h);
    float goldEdge=edge*smoothstep(6.,9.,b)+edge2*smoothstep(13.,17.,a);
    light=gold*(.014+.093*strip+.287*goldEdge+.216*crown)*smoothstep(29.,48.,h);
    light+=vec3(1.,.72,.31)*2.65*smoothstep(273.25,273.94,h);
}else if(Design==5){
    // Twin vermilion frames around dimmer blue panel glass.
    float lacquer=step(.23,Paint.r-Paint.g);
    float crown=step(.62,Paint.g)*step(272.,h);
    light=strip*mix(pearl*(.024+1.64*crown),vec3(.333,.017,.006)*(.66+.51*smoothstep(124.,351.,h)),lacquer);
}else if(Design==6||Design==7){
    float top=Design==6?smoothstep(200.,295.,h):smoothstep(211.,255.,h);
    light=mix(moon,pearl,top)*strip*(.017+.214*top*top);
    if(Design==7)light+=gold*1.5*exp(-abs(h-254.)/(1.+salt));
}else if(Design==8){
    light=strip*(Paint.r-Paint.g>.34?beacon:pearl*.071*smoothstep(110.,223.,h));
}else{
    // Masonry takes a narrow grazing wash. Keep dark tiles and tree
    // crowns dark even where they share the building's draw section.
    float beam=.5+.5*cos(Site.x*.621+Site.y*.262)*cos(Site.y*.785-Site.x*.193);
    float flood=mix(.14+1.58*beam*beam,.62,reach);
    float tile=smoothstep(.30,.78,max(Paint.r,Paint.g));
    vec3 stone=Paint*Paint;
    if(Design==9){
        float red=smoothstep(.06,.32,Paint.r-Paint.g);
        light=stone*vec3(.57,.349,.177)*flood*tile;
        light+=red*vec3(.223,.081,.028)*(.53+.83*flood);
    }else if(Design==10){
        light=pearl*stone*tile*(.15+.27*flood)+gold*Glass*.21;
    }else if(Design==11){
        light=stone*tile*mix(vec3(.081,.199,.242),vec3(.36,.311,.206),beam)*(.27+flood);
        light+=Glass*mix(moon,gold,beam)*.32;
    }else{
        float copper=step(.111,Paint.g-Paint.r);
        light=stone*(Design==12?vec3(.56,.315,.167):vec3(.295,.238,.194))*flood*tile;
        light+=vec3(.025,.159,.128)*copper*(.54+.56*flood)+gold*Glass*.13;
    }
}
return NightLevel*light;
