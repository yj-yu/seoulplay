// Shared by native GLSL and the UE material graph. FilmUV is a metric
// chart on the moving surface, +y up. xy return a normal slope. z is
// the local coverage for the refractive rim and the dark wet tracks.
vec2 pixelWidth=fwidth(FilmUV);
float antialias=max(.000046,max(pixelWidth.x,pixelWidth.y)*.52);
float nearFilm=(1.-smoothstep(.0012,.0038,antialias))*FilmGain;
if(nearFilm<.001)return vec3(0.,0.,0.);

vec3 film=vec3(0.,0.,0.);
for(int layer=0;layer<(FilmVertical?2:1);layer++){
    // Attached beads have no screen or clock component. The occasional
    // heavy drop accelerates and drains down its own narrow lane.
    vec2 pitch=layer==0?vec2(.0124,.0148):vec2(.029,.131);
    vec2 uv=FilmUV/pitch+FilmSeed*.031;
    uv.y+=fract(floor(uv.x)*.528714+FilmSeed*.072)*2.;
    vec2 cell=floor(uv);
    vec3 h=fract(vec3(cell.x,cell.y,cell.x)*vec3(.1517,.1803,.1678));
    h+=dot(h,h.yzx+19.871);
    vec3 rnd=fract((h.xxy+h.yzz)*h.zyx);
    vec2 q=(fract(uv)-(.25+.5*rnd.xy))*pitch;
    float radius=.00049+.00161*rnd.z*rnd.z;
    float alpha=smoothstep(.38,.61,rnd.y);
    float trail=0.;
    if(layer==1){
        float age=fract(FilmClock*(.205+.31*rnd.y)+rnd.z*11.23);
        float descend=age*age*(2.-age);
        q.y=(fract(uv.y)-.91+.82*descend)*pitch.y;
        q.x+=.0013*(sin(94.*FilmUV.y+rnd.x*13.)+.37*sin(281.*FilmUV.y));
        float run=smoothstep(.0,.18,age)*(1.-smoothstep(.86,1.,age));
        alpha=run*smoothstep(.51,.72,rnd.x);
        radius=.0016+.0012*rnd.z;
        float streak=1.-smoothstep(.00034,.0014+antialias,abs(q.x));
        trail=streak*smoothstep(.0,.007,q.y)*(1.-smoothstep(.011,.068,q.y))*
              (1.-smoothstep(.84,.943,fract(uv.y)));
        q.y*=.73;
    }
    float r=length(q);
    float mask=1.-smoothstep(max(.0,radius-antialias),radius+antialias,r);
    mask*=min(1.,radius*radius/(antialias*antialias));
    vec2 slope=q/max(r,radius)*mask;
    film+=vec3(slope,mask+.27*trail)*alpha;
}
return film*nearFilm;
