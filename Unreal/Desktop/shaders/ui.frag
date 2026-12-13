#version 330
in vec4 tint;in vec2 U;
uniform sampler2D textAtlas,city,prints,portraits;
out vec4 frag;
void main(){
    if(U.x<0.)frag=tint;
    else if(U.x>5.5)frag=tint*texture(portraits,U-vec2(6.,0.));
    else if(U.x>3.5){
        vec2 uv=U-vec2(4.,0.);
        frag=tint*texture(prints,uv,uv.x>.5?1.6:0.);
    }
    else if(U.x>1.5)frag=tint*texture(city,U-vec2(2.,0.));
    else frag=vec4(tint.rgb,tint.a*texture(textAtlas,U).r);
}
