// Shared by the HDR and depth passes. The upper byte carries an
// independently weighted expression, the lower byte the phoneme.
uniform vec3 action,detail,crease,corners;
uniform float pressLips,lidRise;
uniform vec2 tongue;
layout(location=4)in vec3 blink;
layout(location=5)in vec3 jaw;
layout(location=6)in vec3 smile;
layout(location=7)in vec3 roundLips;
layout(location=8)in vec3 brows;
layout(location=9)in vec3 press;
layout(location=10)in vec3 lidN;
layout(location=11)in vec3 jawN;
layout(location=12)in vec3 smileN;
layout(location=13)in vec3 lipsN;
layout(location=14)in vec3 browN;
layout(location=15)in vec3 pressN;
vec3 pairBlend(vec3 packedValues,float speech,float muscle){
    vec3 high=floor(packedValues/256.);
    return (packedValues-high*256.-128.)*speech+(high-128.)*muscle;
}
void facePose(vec3 position,int surface,out vec3 move,out vec3 slope){
    float opening=action.y;
    if(surface==8){
        float tip=smoothstep(.054,.077,position.x);
        float arch=(1.-tip)*smoothstep(.026,.048,position.x);
        opening-=(opening+.116)*dot(tongue,vec2(tip,arch));
    }
    float side=clamp(.5+position.y*24.,0.,1.);
    float pull=corners.z*(2.*side*side*(3.-2.*side)-1.);
    float knit=crease.x*(1.+.38*pull);
    float worry=crease.y*(1.-.53*pull);
    float cheek=crease.z*(1.-action.x)*(1.+.23*pull);
    float frown=corners.x*(1.-.22*pull);
    float dimple=corners.y*(1.+.8*pull);
    // The cheek hairs use the two eyelid slots for their tangent and tint.
    // Same bind-space delta and units as Expression::blinkWeight.
    float closing=surface==12?0.:action.x-lidRise*clamp(-blink.z/12.,0.,1.);
    move=blink*closing+pairBlend(jaw,opening,knit)+pairBlend(smile,action.z,worry)
        +pairBlend(roundLips,detail.x,cheek)+pairBlend(brows,detail.y,frown)
        +pairBlend(press,pressLips,dimple);
    slope=lidN*closing+pairBlend(jawN,opening,knit)+pairBlend(smileN,action.z,worry)
        +pairBlend(lipsN,detail.x,cheek)+pairBlend(browN,detail.y,frown)
        +pairBlend(pressN,pressLips,dimple);
}
