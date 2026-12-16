in vec2 U;
in vec3 ray;
uniform sampler2D movie;
out vec4 frag;
void main(){
    vec2 dx=dFdx(U),dy=dFdy(U);
    vec3 p=textureGrad(movie,U,dx,dy).rgb;
    // Individual LED rows are visible only through a long lens.
    vec2 cell=U*vec2(3472.,1920.);
    float scale=1.-smoothstep(.22,.98,max(fwidth(cell).x,fwidth(cell).y));
    float leds=1.-.19*scale*cos(cell.x*6.283)*cos(cell.y*6.283);
    float edge=min(min(U.x,1.-U.x)*1.78,min(U.y,1.-U.y));
    float spill=1.-smoothstep(.006,.054,edge);
    float gasket=1.-smoothstep(.0007,.0028,edge);
    vec3 luma=p*leds*(1.-.41*spill);
    luma=mix(luma,vec3(.003,.01,.014),gasket);
    luma*=weather==0?1.45:weather==1?1.37:weather==2?1.33:1.16;
    frag=vec4(aerial(luma,ray),1.);
}
