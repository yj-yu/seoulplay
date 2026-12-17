#version 330
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in float face;
uniform float seconds;
uniform vec3 vantage;
uniform int juvenile;
uniform int ocean;
uniform vec3 eye;
uniform mat4 vp;
out vec3 P,N,source;
out vec2 U;
flat out int part;

mat2 rotate(float a){
    float s=sin(a),c=cos(a);
    return mat2(c,s,-s,c);
}

// A traveling wave runs from the trunk into the caudal peduncle.
// Accumulate small joint rotations to preserve length. The flukes
// change pitch ahead of the reversal of each stroke.
vec3 skin(vec3 p,float beat){
    if(part==2){
        vec2 root=vec2(sign(p.y)*1.14,-.51);
        float range=clamp(abs(p.y)-1.08,0.,1.);
        p.yz=root+rotate(sign(p.y)*range*(.254*sin(beat*.5+sign(p.y))-.16))*(p.yz-root);
    }
    float s=6.45-p.x;
    // Propagate from tail to shoulder so each pivot moves with its parent.
    vec2 pivot=vec2(-5.85,.10);
    p.xz=pivot+rotate(.41*sin(beat-3.84)*smoothstep(11.61,12.82,s))*(p.xz-pivot);
    pivot=vec2(-4.21,.12);
    p.xz=pivot+rotate(.248*sin(beat-2.94)*smoothstep(9.45,11.8,s))*(p.xz-pivot);
    pivot=vec2(-2.47,.11);
    p.xz=pivot+rotate(.19*sin(beat-2.05)*smoothstep(7.71,9.97,s))*(p.xz-pivot);
    pivot=vec2(.15,.0);
    p.xz=pivot+rotate(.13*sin(beat-1.34)*smoothstep(4.86,7.72,s))*(p.xz-pivot);
    return p;
}

void main(){
    part=int(face+.5);
    source=pos;
    U=uv;
    bool calf=juvenile!=0;
    float t=seconds;
    float beat=t*(calf?1.68:1.27)+(calf?4.41:1.09);
    vec3 p=skin(pos,beat);
    // The same deformation gradient rotates the shading normal. Fin
    // roots and the moving tail keep their highlights during a turn.
    vec3 a=normalize(abs(normal.z)<.8?cross(normal,vec3(0.,0.,1.)):cross(normal,vec3(1.,0.,0.)));
    vec3 b=cross(normal,a);
    vec3 u=skin(pos+a*.003,beat)-p;
    vec3 w=skin(pos+b*.003,beat)-p;
    vec3 n=normalize(cross(u,w));
    float roll=.44*sin(.357*t-.744)-.068+(calf?.08:0.);
    float pitch=.168+.117*sin(.53*t+.36)+.051*sin(beat);
    float turn=.409+.243*cos(.316*t)+vantage.x*.106;
    // A second installation wraps the player, with no intervening
    // 2D display. Follow the actual tangent of a rising elliptical orbit.
    float yaw=.15*t+.042*sin(t*.37)-.172-(calf?.41:0.);
    if(ocean!=0){
        turn=atan(6.46*sin(yaw),13.6*cos(yaw));
        pitch=atan(2.744*sin(yaw),length(vec2(13.6*cos(yaw),6.46*sin(yaw))))+.086*sin(beat);
        roll=.19+.31*sin(.41*t-.61);
    }
    mat2 r=rotate(roll),q=rotate(pitch),h=rotate(turn);
    p.yz=r*p.yz; n.yz=r*n.yz;
    p.xz=q*p.xz; n.xz=q*n.xz;
    p.xy=h*p.xy; n.xy=h*n.xy;
    vec3 centre=vec3(.055+.698*sin(t*.248-.68),.65*sin(.38*t),.38+.339*sin(.61*t));
    if(calf){
        p*=.364;
        // Keep a length of water between the calf and the sweeping
        // pectoral fin, including the low viewpoint at the listening post.
        centre+=vec3(1.78+.53*sin(t*.69),4.36,-2.61+.147*sin(.68*t));
    }
    if(ocean!=0){
        centre=vec3(13.6*sin(yaw),-3.66-6.46*cos(yaw),
                    7.33-2.744*cos(yaw)+.45*sin(2.*yaw+.3));
        if(calf)centre+=vec3(-.67,1.61,4.15);
        P=p+centre;
        N=n;
        gl_Position=vp*vec4(P-eye,1.);
        return;
    }
    P=p+centre; N=n;
    // Off-axis virtual tank. The foreground moves more than the back
    // as a pedestrian walks along the curved panel.
    float depth=22.-P.y;
    vec2 screen=(P.xz-vantage.xy*P.y*.41)*22./depth;
    gl_Position=vec4(screen/vec2(9.24,5.20),-P.y/14.,1.);
}
