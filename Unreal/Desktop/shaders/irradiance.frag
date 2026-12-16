uniform samplerCube environment;
out vec4 frag;

// For irradiance divided by pi the first three bands of the clamped
// cosine kernel are 1, 2 dot(n,d), and 5/8 (3 dot(n,d)^2 - 1).
// Store each coefficient in one pixel. A uniform cube reproduces its
// input colour for every normal. Higher bands must stay signed.
float weight(int band,vec3 d){
    if(band==0)return 1.;
    if(band<4)return 2.*d[band-1];
    if(band==4)return 3.75*d.x*d.y;
    if(band==5)return 3.75*d.y*d.z;
    if(band==6)return 3.75*d.z*d.x;
    if(band==7)return .9375*(d.x*d.x-d.y*d.y);
    return .3125*(3.*d.z*d.z-1.);
}

void main(){
    int band=int(gl_FragCoord.x)+3*int(gl_FragCoord.y);
    vec4 total=vec4(0.);
    float area=0.;
    const int grid=6;
    float mip=max(0.,log2(float(textureSize(environment,0).x)/float(grid)));
    for(int y=0;y<grid;y++)
        for(int x=0;x<grid;x++){
            vec2 uv=(vec2(x,y)+.5)*(2./float(grid))-1.;
            float scale=inversesqrt(1.+dot(uv,uv));
            float solid=scale*scale*scale;
            for(int face=0;face<6;face++){
                vec3 r=vec3(uv,(face&1)==0?1.:-1.)*scale;
                vec3 d=face<2?r.yzx:face<4?r.zxy:r;
                vec4 wall=textureLod(environment,d,mip);
                float open=clamp(1.-wall.a,0.,1.);
                float skyMask=smoothstep(-.12,.12,d.z);
                vec3 vault=sky(d);
                // Direct sunlight has a separate shadowed lobe. A bright
                // shop window must not turn into a floodlight on a face.
                vec3 source=mix(haze()*.12,vault,skyMask);
                vec3 incident=clamp(wall.rgb+open*source,0.,1.65);
                total+=vec4(incident,skyMask*open)*weight(band,d)*solid;
                area+=solid;
            }
        }
    frag=total/area;
}
