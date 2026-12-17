// The unprinted faces of each moving piece have a whole-tile UV offset.
// Apply identical pivots to the shadow atlas, both mirrors and the main view.
uniform vec3 linkage; // x = 1 + door travel (0 for other meshes), y = wipers, z = strap lean
mat2 coachTurn(float amount){
    float a=cos(amount),b=sin(amount);
    return mat2(a,b,-b,a);
}
void poseCoach(float u,inout vec3 p,inout vec3 n){
    if(linkage.x<.5 || u<2.)return;
    float part=floor((u+.25)/3.);
    if(part<4.5){
        float t=linkage.x-1.;
        float plug=smoothstep(.0,.32,t);
        float slider=smoothstep(.238,1.,t);
        if(part<2.5){
            // The wide exit splits and glides over the two quarter panels.
            p.xy+=vec2((part==1.?-.645:.645)*slider,.098*plug);
        }else{
            // Telescoping front entrance. Stack both leaves behind the
            // ticket reader, never out in front of the bumper.
            p.xy+=part==3.?vec2(-.487*slider,.094*plug):vec2(-.994*slider,.269*plug);
        }
    }else if(part<6.5){
        float side=part==5.?1.:-1.;
        vec2 hinge=vec2(.414*side,1.01);
        mat2 turn=coachTurn(-linkage.y*side);
        p.yz=turn*(p.yz-hinge)+hinge;
        n.yz=turn*n.yz;
    }else{
        float x=-2.01+mod(part-7.,10.)*.502;
        vec2 peg=vec2(x,2.286);
        mat2 turn=coachTurn(linkage.z*(1.+.074*sin(part*1.59)));
        p.xz=turn*(p.xz-peg)+peg;
        n.xz=turn*n.xz;
    }
}
