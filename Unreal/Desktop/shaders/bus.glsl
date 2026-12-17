// Riverline. Plate and window UVs use the same orientation as the FBX.
// Only the first quarter of the atlas is addressed by the route animation.
uniform int busLine,serviceBoard,noticeBoard,cabin;
uniform vec3 linkage;
float windshield(vec3 p){
    // Distance from the two real pantograph pivots to a swept blade.
    if(p.x<4.72 || p.z<1.02 || p.z>2.45)return 0.;
    vec2 glass=vec2(abs(p.y)-.414,p.z-1.01);
    float radius=length(glass);
    float a=atan(glass.y,glass.x);
    float tip=1.-smoothstep(.636,.68,radius);
    float bottom=smoothstep(.186,.243,glass.y);
    float wipe=1.-smoothstep(1.617,1.68,a);
    float fresh=1.-smoothstep(.05,.74,abs(a-.424-linkage.y));
    return bottom*tip*wipe*(.76+.24*fresh);
}


vec4 riverline(vec3 color,vec3 base,vec3 n,vec3 v,vec3 env,vec3 direct,float glaze){
    float cosine=clamp(dot(n,v),0.,1.);
    float film=pow(1.-cosine,4.);
    float night=weather==3?1.:weather==0?.16:.53;
    vec3 q=localPoint;
    vec3 skybox=clamp(env,0.,5.8);
    if(code==81){
        // One reflection for the nearest sheet. The low-iron glazing leaves
        // the warm lights and silhouettes in the saloon legible at night.
        if(cabin!=0){
            // A faint warm internal reflection from the two lighting rails.
            // Retain the street through the glass, even at night.
            float edge=pow(1.-clamp(abs(dot(n,v)),0.,1.),4.);
            vec3 silver=vec3(.011,.029,.043)+skybox*.062;
            float spill=exp(-abs(q.z-2.166-.084*v.z)*31.);
            silver+=vec3(.85,.747,.563)*spill*.56;
            silver+=glaze*(vec3(.34,.417,.482)+skybox*.54);
            return vec4(silver,clamp(.057+.061*night+.24*edge+.43*glaze+.051*spill,0.,.78));
        }
        if(dot(N,v)<0.)discard;
        vec3 pane=vec3(.011,.024,.036)+skybox*vec3(.38,.564,.727)*(.735+film*.65);
        pane+=vec3(.051,.083,.165)*max(0.,n.z)+direct*1.53;
        pane+=glaze*(vec3(.162,.197,.223)+skybox*.28);
        float band=smoothstep(2.08,2.53,q.z);
        return vec4(pane,clamp(.33-.055*night+film*.49+.135*band+.26*glaze,0.,.96));
    }
    if(code==82 || code==83){
        vec2 uv=U+vec2(0.,code==82?float(busLine)*.125:0.);
        vec3 texel=pow(texture(plate,uv).rgb,vec3(2.2));
        if(code==82){
            if(serviceBoard>0 && !(q.z>2.46 && q.x< -3.2 && abs(q.y)>1.15)){
                float id=q.z<2.53?float(noticeBoard):float(serviceBoard-1);
                vec2 panel=clamp((U*2048.-vec2(6.))/vec2(2036.,244.),0.,1.);
                vec2 signUV=(vec2(4.,128.*id+4.)+panel*vec2(1016.,120.))/vec2(textureSize(passMap,0));
                texel=pow(texture(passMap,signUV).rgb,vec3(2.04));
            }
            // Resolve individual diffusers only above the sampling limit.
            vec2 lamp=uv*vec2(446.,480.);
            vec2 d=abs(fract(lamp)-.5);
            float grid=1.-smoothstep(.288,.55,length(d));
            float local=1.-smoothstep(.29,.856,length(fwidth(lamp)));
            color=vec3(.0018,.004,.008)+texel*(2.25-.69*night)*mix(1.,.42+.93*grid,local);
            color+=skybox*(.024+.124*film);
        }else{
            color=texel*(max(color,vec3(.18))+.059+.045*night)+skybox*(.023+.136*film);
        }
    }
    if(code==78 || code==79 || code==80 || code==90){
        float metallic=code==80?.54:code==79?.82:1.;
        float sheen=.079+.372*film+.104*glaze;
        color=color*(.93-.13*film)+skybox*(sheen+.096*base)*metallic+direct*metallic;
        color+=base*vec3(.117,.163,.203)*night;
        if(code==78) color+=base*vec3(.232,.176,.182);
        if(code==90) color+=base*.123;
    }
    if(code>=85 && code<=89){
        // Broad sheets of light between the roof rails, cool spill at the
        // windows and a dark return below each sill. Work in the moving
        // frame so the fabric weave never swims as the bus turns.
        vec3 m=normalize(transpose(mat3(model))*n);
        vec3 w=transpose(mat3(model))*v;
        vec3 metal=reflect(-w,m);
        float side=abs(q.y);
        float downlight=.32+.68*smoothstep(-.72,.93,m.z);
        float beam=.84+.16*cos(q.x*3.507);
        float upper=smoothstep(.39,2.52,q.z);
        float glow=.46+.54*upper;
        float lateral=.17+.83*abs(m.y);
        float rim=pow(1.-clamp(abs(dot(m,w)),0.,1.),4.);
        vec3 fill=vec3(.419,.465,.549)*(.6+.47*lateral)*(.94-.24*upper);
        vec3 tube=beam*glow*vec3(1.,.81,.617)*downlight;
        vec3 lit=base*(.185+fill+.842*tube)+color*.25;
        if(code==85 || code==89){
            // Jacquard seat centres. Cross the warp with a low-contrast
            // pattern of interrupted river lines. Fade out before aliasing.
            vec2 woven=vec2(q.y,q.z+q.x*.67);
            float pixel=length(fwidth(woven));
            float thread=(1.-smoothstep(.00086,.0033,pixel));
            float grain=hash(floor(woven*694.))-.5;
            float a=sin(woven.x*998.+1.78*sin(woven.y*564.));
            float b=cos(woven.y*1147.);
            float crest=sin(woven.y*158.+1.56*sin(woven.x*58.));
            float weave=(1.-smoothstep(.007,.019,pixel))*smoothstep(.78,.972,crest);
            lit=lit*(.902+(.115*a+.071*b+.298*grain)*thread);
            lit+=vec3(.029,.126,.153)*(.14+.86*glow)*weave;
            lit+=rim*vec3(.078,.115,.142)*(.26+.74*upper);
        }else if(code==88 && q.z<.694 && m.z>.77){
            // Pigmented non-slip floor, dark at the bases of the chairs.
            float fine=1.-smoothstep(.0017,.0086,length(fwidth(q.xy)));
            float chips=hash(floor(q.xy*294.));
            float rubber=(.78+.22*noise(q.xy*42.))+fine*(smoothstep(.792,.971,chips)*.48-.11);
            float recess=smoothstep(.33,1.21,side);
            float seam=abs(fract((q.x+.68)/.885)-.5)*.885;
            float baseOcclusion=1.-smoothstep(.074,.37,length(vec2(seam,side-.929)));
            float socket=abs(fract((q.x+.111)*.6667+.5)-.5)*1.5;
            float post=length(vec2(socket,side-.528));
            float pool=(1.-smoothstep(.017,.18,post))*.35;
            float edge=1.-smoothstep(.001,.005,abs(abs(q.y)-.465));
            lit=lit*rubber*(1.-.575*recess)*(1.-.41*baseOcclusion)*(1.-pool);
            lit+=.045*vec3(.71,.818,1.)*rim*(1.-recess)+.037*edge;
        }else if(code==86){
            float light=pow(max(0.,metal.z),7.);
            float window=pow(max(.0,abs(metal.y)),37.);
            lit=base*(.213+.82*tube+.46*fill)+color*.228;
            lit+=vec3(1.,.81,.54)*light*.44+vec3(.59,.76,.921)*window*.247;
            lit+=rim*(.04+.17*glow)*skybox;
        }else{
            float joints=1.-smoothstep(.022,.331,abs(q.z-.415));
            lit*=.84-.27*joints;
            lit+=.054*rim*skybox;
        }
        color=lit;
    }
    if(code==84)color=vec3(3.63,2.831,2.162);
    if(code==2)color=vec3(3.72,5.33,6.15);
    if(code==3)color=vec3(.98,.016,.007)*(1.17+3.84*braking);
    return vec4(color,1.);
}
