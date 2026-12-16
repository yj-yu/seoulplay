// Site, Local and Foot are world position, tile position and pixel width in metres.
// Park and forest tints encode land use. Leave mineral, water and clay alone.
float grass=smoothstep(.018,.063,min(Tone.g-Tone.r,Tone.g-Tone.b));
if(grass>.001){
    // Two scales of periodic value noise. Wrap the four corner IDs before
    // hashing so even a triangle on the last metre meets the next tile.
    vec2 field=vec2(0.,0.);
    for(int octave=0;octave<2;++octave){
        vec2 count=octave==0?vec2(143.,117.):vec2(1290.,1671.);
        vec2 q=Local*(count/500.);
        vec2 f=fract(q);
        f=f*f*(3.-2.*f);
        vec4 x=floor(q.x)+vec4(0.,1.,0.,1.);
        vec4 y=floor(q.y)+vec4(0.,0.,1.,1.);
        x-=count.x*floor(x/count.x);
        y-=count.y*floor(y/count.y);
        vec4 a=fract(x*.1031), b=fract(y*.103), c=fract(x*.0973);
        vec4 d=a*(b+33.33)+b*(c+33.33)+c*(a+33.33);
        vec4 nodes=fract((a+b+2.*d)*(c+d));
        vec2 row=mix(nodes.xz,nodes.yw,f.x);
        field[octave]=mix(row.x,row.y,f.y)-.5;
    }
    float mass=field.x*(1.-smoothstep(.82,3.4,Foot));
    float tufts=field.y*(1.-smoothstep(.059,.34,Foot));
    float crown=mass+.44*tufts;
    float sunlit=smoothstep(.34,.63,Tone.g);
    vec3 moss=mix(vec3(.036,.075,.036),vec3(.104,.158,.066),sunlit);
    float dry=smoothstep(.15,.65,crown+.09*sunlit);
    vec3 paint=mix(moss,vec3(.223,.201,.094),dry*.65);
    // Broad passes of the mower, with sub-centimetre straw only at the
    // closest walking distances. Suppress detail *before* it aliases.
    float stripe=sin(dot(Local,vec2(1.00530965,.75398224))+.27*crown);
    paint*=1.+.49*mass+.53*tufts+.055*stripe*sunlit*(1.-smoothstep(.45,2.,Foot));
    float stalk=fract(68.24*Local.x+15.64*Local.y+1.7*tufts);
    float cut=1.-smoothstep(.03,.22,abs(stalk-.46));
    paint*=1.+.43*(cut-.24)*(1.-smoothstep(.002,.007,Foot))
             +1.11*(Grain.r-.52)*(1.-smoothstep(.027,.27,Foot));
    paint*=1.-.26*Rain;
    Stone=mix(Stone,paint,grass);
    Hard*=1.-grass;

    // Continue the existing granite surface through Sungnyemun's 5.38 m
    // opening. A darker kerb and two bronze inlays run out into the court.
    vec2 gate=Site-vec2(-238.24,723.39);
    if(abs(gate.x)<15. && gate.y> -22. && gate.y<104.){
        float trimAA=max(.006,min(.43,Foot*.53));
        float breadth=2.44+1.16*smoothstep(7.,18.,abs(gate.y));
        // Bend east at the far end, around the old parcel on the west.
        float path=abs(gate.x-8.*smoothstep(31.,76.,gate.y))-breadth;
        float paving=1.-smoothstep(-trimAA,trimAA,path);
        float lip=1.-smoothstep(.167-trimAA,.167+trimAA,abs(path+.21));
        float fold=(1.-smoothstep(.026-trimAA,.026+trimAA,abs(path+.49)))*min(1.,.043/trimAA);
        vec3 border=mix(vec3(.353,.332,.289),vec3(.106,.118,.122),lip);
        border=mix(border,vec3(.643,.538,.353),fold);
        float soil=(1.-smoothstep(.03,.44,path))*(1.-paving);
        Stone*=1.-soil*.34;
        Stone=mix(Stone,border,paving*grass);
        Hard=mix(Hard,1.,paving*grass);
    }
}

// The court crosses four 500 m cells. Build the brass inlay in survey
// space, on the actual walking surface, without a separate raised slab.
vec2 lobby=Site-vec2(10985.55,5991.30);
float span=max(abs(lobby.x),abs(lobby.y));
if(span<39.){
    float width=max(.004,Foot*.51);
    float r=length(lobby);
    float track=min(abs(lobby.x),abs(lobby.y));
    float ring=min(abs(r-4.96),abs(r-6.73));
    float rail=min(abs(track-4.96),abs(track-5.15));
    float vein=min(ring,max(6.73-r,rail));
    float inlay=(1.-smoothstep(.021-width,.021+width,vein))*min(1.,.046/width);
    float inset=smoothstep(4.96-width,4.96+width,min(track,r))*(1.-smoothstep(5.15-width,5.15+width,track));
    float well=1.-smoothstep(4.96-width,4.96+width,r);
    vec3 paving=mix(vec3(.261,.241,.218),vec3(.052,.074,.091),max(well,inset));
    paving=mix(paving,vec3(.75,.515,.215),inlay);
    float edge=1.-smoothstep(37.92,38.7,span);
    Stone=mix(Stone,paving,edge);
    Hard=mix(Hard,1.,edge);
}
