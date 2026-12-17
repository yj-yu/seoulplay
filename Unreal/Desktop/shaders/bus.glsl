// Riverline. Plate and window UVs use the same orientation as the FBX.
// Only the first quarter of the atlas is addressed by the route animation.
uniform int busLine;

vec4 riverline(vec3 color,vec3 base,vec3 n,vec3 v,vec3 env,vec3 direct,float glaze){
    float cosine=clamp(dot(n,v),0.,1.);
    float film=pow(1.-cosine,4.);
    float night=weather==3?1.:weather==0?.16:.53;
    vec3 q=localPoint;
    vec3 skybox=clamp(env,0.,5.8);
    if(code==81){
        // One reflection for the nearest sheet. The low-iron glazing leaves
        // the warm lights and silhouettes in the saloon legible at night.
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
        float downlight=.34+.66*smoothstep(-.79,.91,n.z);
        float scatter=(.75+.25*cos(q.x*3.507))*(.77+.23*cos((abs(q.y)-.66)*5.3));
        color+=base*vec3(1.,.812,.58)*(.17+.59*scatter*downlight)*(.65+.46*night);
        if(code==86)color+=skybox*(.072+.16*film);
    }
    if(code==84)color=vec3(3.63,2.831,2.162);
    if(code==2)color=vec3(3.72,5.33,6.15);
    if(code==3)color=vec3(.98,.016,.007)*(1.17+3.84*braking);
    return vec4(color,1.);
}
