flat in vec3 anchor;
flat in vec4 frame,action;
uniform sampler2D terrain;
uniform vec3 front,across,up;
out vec4 frag;
void main(){
    ivec2 size=textureSize(terrain,0);
    vec2 uv=gl_FragCoord.xy/vec2(size)*2.-1.;
    float z=texelFetch(terrain,ivec2(gl_FragCoord.xy),0).r;
    float depth=.18*4400./(4400.-z*4399.82);
    vec3 p=(front+across*uv.x+up*uv.y)*depth;
    vec3 delta=(p-anchor)/action.x;
    vec2 side=vec2(-frame.y,frame.x);
    vec2 q=vec2(dot(delta.xy,frame.xy),dot(delta.xy,side));
    float height=delta.z-dot(q,frame.zw);
    float shade;
    // Preserve uppers and vertical edges. Slightly recessed paving
    // still receives the penumbra under a sole straddling a joint.
    float gap=max(-height,height*2.34);
    if(action.w<0.){
        // Integrate a broad diffuse penumbra toward the sheltered side
        // of each pedestrian. Direction comes from the local sky field.
        vec3 skylight=streetExposure(eye+anchor,vec3(0.,0.,1.));
        vec2 drift=vec2(dot(skylight.yz,frame.xy),dot(skylight.yz,side));
        vec2 offset=q+drift*.51;
        vec2 body=offset*vec2(1.72,1.99);
        float upper=exp(-dot(body,body));
        float shins=exp(-dot(q,q)*8.);
        shade=(.192*upper+.202*shins)*(1.-smoothstep(.011,.134,gap));
    }else{
        // Independent heel and forefoot lobes follow roll and sole lift.
        float roll=sin(action.z);
        float heel=action.y+max(0.,-roll)*.218;
        float toe=action.y+max(0.,roll)*.218;
        vec2 hind=(q-vec2(-.027,0.))/vec2(.088+heel,.072+heel*.4);
        vec2 fore=(q-vec2(.129,0.))/vec2(.115+toe,.081+toe*.4);
        float pad=max(exp(-dot(hind,hind)-heel*22.),exp(-dot(fore,fore)-toe*22.));
        vec2 broad=(q-vec2(.055,0.))*vec2(5.6,7.43);
        shade=(.74*pad+.206*exp(-dot(broad,broad)-action.y*7.))*(1.-smoothstep(.008,.068,gap));
    }
    frag=vec4(shade*abs(action.w)*vec3(1.,.978,.939),0.);
}
