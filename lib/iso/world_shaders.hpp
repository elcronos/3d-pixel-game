#pragma once
#include "depth.hpp"
namespace iso::shaders {
inline constexpr auto vertex=ISO_GLSL R"(
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 uv;
out vec4 tint;
out vec3 world;
void main(){
    tint=vertexColor;
    uv=vertexTexCoord;
    world=vertexPosition;
    gl_Position=mvp*vec4(vertexPosition,1.);
})";

inline constexpr auto lighting=ISO_GLSL R"(
in vec3 world;
in vec4 tint;
out vec4 finalColor;
uniform int count;
uniform vec4 lights[6];
uniform vec3 colors[6];
void main(){
    vec3 c=tint.rgb;
    for(int j=0;j<6;j++){
        if(j>=count)break;
        vec3 d=world-lights[j].xyz;
        float a=max(0.,1.-dot(d,d)*lights[j].w);
        c+=colors[j]*floor(8.*a*a+.5)*.0625;
    }
    finalColor=vec4(c,tint.a);
})";

inline constexpr auto cutout=ISO_GLSL R"(
in vec2 uv;
out vec4 finalColor;
uniform sampler2D texture0;
void main(){
    vec4 c=texture(texture0,uv);
    if(c.a<.5)discard;
    finalColor=c;
})";

// Adapted from Wick & Weir. Compare four adjacent world-space depths so
// changing a material does not introduce a seam on a flat surface.
inline constexpr auto ink=ISO_GLSL R"(
in vec2 uv;
uniform sampler2D texture0,zmap;
uniform vec2 px;
uniform vec3 foot;
uniform float size,lines;
out vec4 finalColor;
float depth(vec2 p){return texture(zmap,p).r*100.;}
void main(){
    vec3 c=texture(texture0,uv).rgb;
    float d=depth(uv);
    float n=depth(uv+vec2(0.,px.y))-d, s=depth(uv-vec2(0.,px.y))-d;
    float e=depth(uv+vec2(px.x,0.))-d, w=depth(uv-vec2(px.x,0.))-d;
    float edge=smoothstep(.21,.85,max(max(n,s),max(e,w)));
    float rim=smoothstep(.45,1.4,max(n,w))*(1.-smoothstep(.18,.48,max(s,e)));
    c=mix(c,c*vec3(.36,.41,.51)+vec3(.05,.04,.08),lines*edge*.83);
    c+=lines*rim*vec3(.185,.14,.073);
    vec2 v=uv-.5;
    c*=1.-.26*dot(v,v);
    // Compare body and head at the actual cutout plane. Mark only if hidden.
    vec2 m=(uv-foot.xy-vec2(0.,size+.021))*vec2(640.,360.);
    float md=abs(m.x)+abs(m.y);
    if(md<5. && depth(foot.xy+vec2(0.,size*.38))<foot.z-.20 &&
                 depth(foot.xy+vec2(0.,size*.74))<foot.z-.20)
        c=md<3.4?vec3(1.,.91,.46):vec3(.21,.15,.15);
    finalColor=vec4(c,1.);
})";
}
