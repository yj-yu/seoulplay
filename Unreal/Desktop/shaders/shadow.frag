#version 330
in vec2 U;
in float leafCover;
uniform int cutout;
uniform sampler2D trees;
void main(){
    if(cutout==0)return;
    if(cutout==2){
        if(leafCover<1.){
            float threshold=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
            if(leafCover<=threshold)discard;
        }
        if(U.x>1.5 && U.x<7.5)return;
    }
    if(texture(trees,U.x>7.5 && cutout==2?U-vec2(8.,0.):U).a<.42)discard;
}
