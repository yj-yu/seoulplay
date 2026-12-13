#version 330
in vec4 tint;in vec2 U;
uniform sampler2D textAtlas,city;
out vec4 frag;
void main(){
    if(U.x<0.)frag=tint;
    else if(U.x>1.5)frag=tint*texture(city,U-vec2(2.,0.));
    else frag=vec4(tint.rgb,tint.a*texture(textAtlas,U).r);
}
