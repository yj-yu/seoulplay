in vec3 delta,normal,base;
in vec2 uv;
flat in int material;
flat in float seed;
flat in int scheme;
vec3 facadeLight(vec3 Site,vec3 Paint,float Range,float Glass,float NightLevel,float Clock){
    int Design=scheme;
#include "facade.glsl"
}
out vec4 frag;

in float aboveStreet;
uniform int fringe;
// Low hills and building shadows are too distant for the street shadow
// map. Trace the survey toward the key in a widening cone instead.
float skylineShadow(vec2 p,float altitude,float dist){
    if(fringe!=0||weather>=2||dist>10800.||hasDistricts==0)return 1.;
    vec2 stepToSun=sun.xy/max(.1,sun.z);
    float blocked=0.;
    float range=9.;
    for(int i=0;i<6;++i){
        float height=160.*district(p+range*stepToSun,max(.0,.0178*range-.45)).r;
        float gap=height-altitude-range;
        blocked=max(blocked,smoothstep(-6.,11.+.17*range,gap));
        range*=1.8;
    }
    return 1.-.79*blocked*(1.-smoothstep(6000.,10800.,dist));
}

void main(){
    vec3 pos=eye+delta;
    float dist=length(delta);
    vec3 n=normalize(normal);
    vec3 view=-delta/max(1.,dist);
    bool dusk=weather==1,night=weather==3,rain=weather==2;
    vec3 key=night?vec3(.066,.113,.214):dusk?vec3(2.04,1.11,.48):
             rain?vec3(.21,.24,.26):vec3(1.09,.972,.812);
    vec3 skyFill=night?vec3(.054,.076,.147):dusk?vec3(.155,.202,.266):
                 rain?vec3(.18,.269,.375):vec3(.158,.212,.318);
    vec3 albedo=base*base;
    vec3 shine=vec3(0.);
    float shade=1.;
    if(material==0){
        float footprint=max(0.,log2(max(dist*.000112,.1)));
        vec4 t=fringe!=0?vec4(0.):district(pos.xy,footprint);
        float wood=(hasDistricts==0||fringe!=0)?smoothstep(.032,.086,base.g-base.r):smoothstep(.20,.80,t.g);
        float water=(hasDistricts==0||fringe!=0)?smoothstep(.032,.091,base.b-base.g):smoothstep(.40,.63,t.b);
        float city=smoothstep(.009,.054,t.r);
        float road=smoothstep(.058,.42,t.a);
        float mass=noise(pos.xy*.006);
        float crown=noise(pos.xy*.152);
        vec3 field=mix(vec3(.181,.183,.164),vec3(.314,.298,.273),mass);
        field=mix(field,vec3(.095,.106,.112),road);
        float roofs=mix(.123,.326,noise(pos.xy*.037));
        field=mix(field,vec3(.83,1.03,1.02)*roofs,city);
        field*=.66+.51*crown;
        if(wood>.01){
            float rock=smoothstep(.25,.62,length(normal.xy)+.21*mass)*smoothstep(170.,660.,pos.z);
            vec3 hill=mix(vec3(.025,.064,.024),vec3(.129,.171,.068),mass);
            hill=mix(hill,vec3(.221,.208,.193),rock);
            hill*=.65+.61*crown+.27*(noise(pos.xy*.032)-.46);
            field=mix(field,hill,wood);
        }
        albedo=field;
        if(water>.01){
            vec3 r=reflect(-view,vec3(0.,0.,1.));
            float ripples=.89+.17*noise(pos.xy*vec2(.18,.39));
            shine+=water*sky(r)*ripples*(.104+.49*pow(1.-max(.0,view.z),4.));
            if(night&&fringe==0)shine+=water*shoreLight(pos,r,dist);
            albedo=mix(field,vec3(.023,.071,.083),water);
        }
        if(fringe==0&&(night||dusk))shine+=(1.-water)*(1.-wood)*streetGrid(pos.xy,t);
        shade=skylineShadow(pos.xy,max(.0,city*18.),dist);
    }else if(material==1){
        if(night||dusk){
            float side=abs(uv.y-.5);
            float footprint=clamp(dist/6200.,0.,1.);
            float edge=smoothstep(.36-.13*footprint,.49,side);
            float node=pow(max(0.,cos(uv.x*.23)),8.);
            vec3 lamps=vec3(1.,.642,.338)*(.065+.52*node)*(.12+edge);
            // Headlights and tail lights move in opposite directions.
            // The ribbon UV carries accumulated metres across bends.
            float lane=uv.y<.5?-1.:1.;
            float along=uv.x+time*lane*(12.2+lane*2.);
            float phase=along/93.+.13*sin(along*.025);
            float width=.02+.091*footprint;
            float bead=1.-smoothstep(.005,width,abs(fract(phase)-.5));
            float track=1.-smoothstep(.02,.135+.14*footprint,abs(side-.17));
            vec3 vehicles=lane>0.?vec3(.723,.83,1.):vec3(.94,.118,.034);
            shine+=(lamps+vehicles*bead*track*(.68-.52*footprint))*(night?1.:.31);
        }
    }else{
        if(material<4){
            n=normalize(cross(dFdx(delta),dFdy(delta)));
            if(dot(n,view)<0.)n=-n;
        }
        bool glass=material==3||material==6;
        if(material==3||material>=5){
            vec2 grid=material==3?vec2(dot(pos.xy,vec2(n.y,-n.x)),pos.z):uv;
            grid/=vec2(2.26,3.33);
            vec2 frame=abs(fract(grid)-.5);
            float pane=(1.-smoothstep(.29,.45,frame.x))*(1.-smoothstep(.29,.47,frame.y));
            float footprint=dist/2450.;
            pane=mix(pane,.54,smoothstep(.52,1.65,footprint));
            albedo*=1.-pane*(glass?.47:.56);
            if(night||dusk){
                float office=hash(floor(grid*.5)+seed*13.);
                float row=hash(vec2(floor(grid.y),seed));
                float activeBlock=hash(vec2(seed,31.));
                float lit=smoothstep(.63,.88,office+.24*row);
                lit=mix(lit,.237,smoothstep(1700.,5200.,dist));
                lit*=mix(.212,1.23,smoothstep(.17,.75,activeBlock));
                shine+=mix(vec3(1.,.546,.236),vec3(.54,.76,.978),smoothstep(.32,.9,row))
                       *lit*pane*(night?.297:.086);
            }
            if(glass){
                vec3 r=reflect(-view,n);
                float rim=pow(1.-clamp(dot(n,view),.0,1.),4.);
                shine+=min(vec3(2.7),sky(r))*(.063+.18*rim)*(.48+.52*pane);
            }
        }
    }
    if((material==2||material==3)&&scheme>=2&&scheme<=13)
        shine+=facadeLight(pos,base,dist,material==3?1.:0.,night?1.:dusk?.26:0.,time);
    if(material==2 && scheme==14){
        float light=base.r-base.b>.18?.43:.059;
        shine+=vec3(1.,.64,.32)*light*(night?1.:dusk?.39:rain?.51:.042);
    }
    if(material>=4)shade=skylineShadow(pos.xy,max(0.,aboveStreet),dist);
    vec3 direct=key*shade*max(.0,dot(n,sun))*skylightAt(pos);
    vec3 ambient=skyFill*(.74+.26*n.z);
    if(material>=4)ambient*=.52+.41*smoothstep(0.,37.,aboveStreet);
    frag=vec4(aerial(albedo*(ambient+direct)+shine,delta),1.);
}
