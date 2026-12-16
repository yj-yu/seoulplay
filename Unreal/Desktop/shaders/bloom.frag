#version 330
in vec2 U;
out vec4 frag;
uniform sampler2D image;
uniform float threshold;
uniform int stage,supersampled;

// A continuous knee keeps a subpixel light stable as it traverses
// the pixel grid. Preserve its chromaticity and limit extreme fireflies.
vec3 spill(vec3 value){
    // One invalid half-float would otherwise grow into a black rectangle
    // across five bilinear reductions. Discard only that sample's glow.
    if(any(isnan(value))||any(isinf(value)))return vec3(0.);
    value=max(value,vec3(0.));
    float energy=max(value.r,max(value.g,value.b));
    float knee=threshold*.43;
    float a=clamp(energy-threshold+knee,0.,2.*knee);
    float excess=max(energy-threshold,a*a/(4.*knee));
    return value*(excess/(max(.0001,energy)*(1.+.084*excess)));
}
vec3 four(vec2 d){
    return texture(image,U+d).rgb+texture(image,U-d).rgb+
           texture(image,U+vec2(d.x,-d.y)).rgb+texture(image,U+vec2(-d.x,d.y)).rgb;
}
void main(){
    vec2 texel=1./vec2(textureSize(image,0));
    vec3 sum=vec3(0.);
    if(stage==0){
        // Select highlights before averaging the camera samples. Odd
        // dimensions use bilinear taps at pixel centres of the new grid.
        if(supersampled!=0){
            for(int y=0;y<4;++y)for(int x=0;x<4;++x)
                sum+=spill(texture(image,U+texel*(vec2(x,y)-1.5)).rgb);
            sum*=.0625;
        }else{
            for(int y=0;y<2;++y)for(int x=0;x<2;++x)
                sum+=spill(texture(image,U+texel*(vec2(x,y)-.5)).rgb);
            sum*=.25;
        }
    }else if(stage==1){
        // Overlapping 2x2 boxes approximate a low-pass Gaussian before
        // decimation. Both axial and diagonal taps sum to unity.
        vec2 dx=vec2(2.*texel.x,0.),dy=vec2(0.,2.*texel.y);
        sum=(texture(image,U).rgb+four(texel))*.125;
        sum+=four(2.*texel)*.03125;
        sum+=(texture(image,U+dx).rgb+texture(image,U-dx).rgb+
              texture(image,U+dy).rgb+texture(image,U-dy).rgb)*.0625;
    }else{
        // Filtered expansion. Fixed decay keeps the central lobe tight
        // and the distant veil weak around signs and traffic signals.
        vec2 dx=vec2(texel.x,0.),dy=vec2(0.,texel.y);
        sum=texture(image,U).rgb*.25+four(texel)*.0625;
        sum+=(texture(image,U+dx).rgb+texture(image,U-dx).rgb+
              texture(image,U+dy).rgb+texture(image,U-dy).rgb)*.125;
        sum*=.78;
    }
    frag=vec4(sum,1.);
}
