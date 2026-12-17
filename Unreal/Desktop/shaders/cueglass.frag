#version 330
in vec3 relative,normalWorld;
in vec2 uv;
flat in int finish;
out vec4 frag;
uniform samplerCube environment;
uniform sampler2D formation;
uniform vec3 sun,river,along,echo;
uniform float inspect;
uniform int facet,weather,marked;
void main(){
    vec3 n=normalize(normalWorld),v=normalize(-relative),r=reflect(-v,n);
    float sky=smoothstep(-.28,.51,r.z);
    bool night=weather==3;
    vec3 zenith=night?vec3(.114,.207,.389):vec3(.49,.73,1.);
    vec3 floorLight=night?vec3(.063,.027,.019):vec3(.32,.223,.18);
    vec3 soft=normalize(v+vec3(-.62,.43,.65));
    vec4 environmentLight=textureLod(environment,r,finish==6?1.8:2.4);
    vec3 ambient=mix(floorLight,zenith,sky);
    vec3 scene=ambient*(1.-environmentLight.a)+environmentLight.rgb;
    float edge=1.-clamp(dot(v,n),0.,1.);
    vec3 warm=vec3(1.,.758,.471);
    if(finish!=6){
        vec3 base=finish==0?vec3(.023,.031,.044):finish==1?vec3(.60,.324,.127):
                  finish==2?vec3(.47,.501,.519):finish==3?vec3(.058,.048,.044):vec3(.82,.875,.813);
        float lambert=clamp(.58+.43*dot(n,soft),.12,1.);
        float smoothness=finish==0?.24:finish==3?.06:.8;
        vec3 key=mix(zenith,vec3(1.1,.934,.817),.78)*lambert;
        vec3 polished=.71*clamp(scene,0.,2.)+key*.21+.073*edge;
        float flash=pow(max(0.,dot(r,soft)),84.);
        float dawn=pow(max(.0,dot(r,sun)),124.)*(weather<=1?2.6:.15);
        vec3 lit=base*(mix(key*.32,polished,smoothness)+vec3(.027,.022,.017));
        lit+=mix(vec3(.8),base,smoothness)*(.15+.80*smoothness)*(flash*1.57+dawn);
        if(finish==4)lit=vec3(1.7,.632,.141);
        if(finish==5)lit+=vec3(.08,.141,.162);
        frag=vec4(lit,1.);
        return;
    }
    float fresnel=.023+.78*pow(edge,4.);
    float rim=smoothstep(.873,1.07,length(uv*vec2(.89,.902)));
    float coat=fresnel+.076*rim+.017;
    vec3 tint=mix(vec3(.081,.143,.188),vec3(.049,.116,.129),uv.y*.5+.5);
    vec3 lens=tint*coat+vec3(.68,.893,1.)*clamp(scene,.0,1.5)*(fresnel+.043*sky);
    if(facet!=0){
        // The ray leaves a curved filter. Its azimuth and elevation
        // address the real formation, even when it is behind the camera.
        vec2 p=vec2(atan(dot(r,along),dot(r,river)),asin(clamp(r.z,-1.,1.)));
        vec2 q=(p-vec2(0.,.25))*vec2(.625,1.25)+.5;
        vec2 border=smoothstep(vec2(0.),vec2(.045),min(q,1.-q));
        vec3 stars=texture(formation,q).rgb;
        lens+=stars*border.x*border.y*vec3(.48,.683,.962)*(.184+.352*inspect);
    }
    vec3 amber=vec3(1.65,.65,.15);
    vec3 frost=vec3(.23,1.221,1.51);
    float gate=0.;
    for(int i=0;i<3;i++){
        vec2 d=uv-vec2(-.137+.137*float(i),-.682);
        float mask=exp(-dot(d,d)*326.);
        vec3 signal=i==2?frost:amber;
        lens+=signal*mask*(.125+1.25*echo[i])*inspect;
        gate+=echo[i];
    }
    lens+=mix(amber,frost,clamp(echo.z+float(marked),0.,1.))*
             pow(max(.0,1.-abs(uv.y+.764)),94.)*(1.-smoothstep(.22,.57,abs(uv.x)))*(.27+.21*gate)*inspect;
    frag=vec4(lens,min(.9,coat+.055+.129*inspect));
}
