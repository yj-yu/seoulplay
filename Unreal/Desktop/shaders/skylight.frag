#version 330
uniform int stage,samples;
uniform float pitch;
uniform sampler2D elevation;
in vec2 U;
in float height;
out vec4 frag;

// Project high points onto a cosine-weighted hemisphere. On a flat
// horizon, the visible fraction above elevation a is cos(a)^2. Evaluate
// a second, translucent horizon for leaves above the opaque surfaces.
float horizon(ivec2 p,vec2 ray,float base) {
    const int radii[14] = int[14](1,2,3,4,6,9,13,18,25,34,47,65,89,123);
    float block=0.,leaf=0.;
    for(int i=0;i<14;++i){
        vec2 offset=round(ray*float(radii[i]));
        vec3 h=texelFetch(elevation,p+ivec2(offset),0).rgb-128.;
        float inv=1./(pitch*length(offset));
        block=max(block,(max(h.r,h.g)-base)*inv);
        leaf=max(leaf,(h.b-base)*inv);
    }
    float view=1./(1.+block*block);
    float canopy=1./(1.+leaf*leaf);
    return mix(view,min(view,canopy),.56);
}
void main(){
    if(stage<3){
        float h=height;
        if(stage==2){
            float r=dot(U-.5,U-.5)*4.;
            if(r>1.)discard;
            h-=1.28*r;
        }
        frag=vec4(vec3(h+128.),1.);
        return;
    }
    ivec2 p=ivec2(gl_FragCoord.xy);
    int slice=p.y/samples;
    p.y-=slice*samples;
    p+=ivec2((textureSize(elevation,0).x-samples)/2);
    vec4 here=texelFetch(elevation,p,0);
    float ground=here.x-128.;
    if(here.a==0.){frag=vec4(1.,0.,0.,-128.);return;}
    float base=ground+(slice==0?.21:1.69);
    vec3 moment=vec3(0.);
    for(int i=0;i<16;i++){
        float a=(float(i)+.31)*.3926990817;
        vec2 ray=vec2(cos(a),sin(a));
        moment+=vec3(1.,ray)*horizon(p,ray,base);
    }
    frag=vec4(moment/16.,ground);
}
