#version 330
in vec2 U;
uniform int cutout;
uniform sampler2D trees;
void main(){if(cutout!=0&&texture(trees,U).a<.42)discard;}
