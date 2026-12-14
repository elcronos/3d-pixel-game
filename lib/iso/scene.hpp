#pragma once
#include "kit.hpp"
#include "autogen.hpp"
#include "art.hpp"

namespace iso {
inline Color rgb(unsigned n){return {static_cast<unsigned char>(n>>16),static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n),255};}
inline void drawScene(Scene& scene,float seconds){
    if(cart::background==1)paint::cavern(rgb(cart::sky),rgb(cart::horizon),seconds);
    else if(cart::background==2)paint::moonsea(rgb(cart::sky),rgb(cart::horizon),seconds);
    else backdrop(rgb(cart::sky),rgb(cart::horizon),seconds);
    // Project from grid coordinates only once. Preserve insertion order on ties.
    std::stable_sort(scene.items.begin(),scene.items.end(),[](const auto& a,const auto& b){
        if(a.kind!=b.kind)return a.kind<b.kind;
        return a.x+a.y < b.x+b.y;
    });
    Color colors[16];
    for(int i=0;i<16;i++)colors[i]=rgb(cart::palette[i]);
    for(auto& p:scene.items){
        float u=p.x-(scene.w-1)*.5f,v=p.y-(scene.h-1)*.5f;
        int x=240+int(std::round((u-v)*16)), y=143+int(std::round((u+v)*8))-p.lift;
        Color c=colors[std::clamp(p.index,0,15)];
        switch(p.kind){
        case Scene::Prop: case Scene::Glow: break; // World renderer only
        case Scene::Ground:
            tile(x,y,10+p.lift,c,p.pattern,int(p.x)*131+int(p.y)*47);
            break;
        case Scene::Border: rim(x,y,c); break;
        case Scene::Spark: sparkle(x,y,c,seconds*4+p.x+p.y);break;
        case Scene::Actor:
            for(const Frame& f:cart::frames){
                if(f.name!=p.name)continue;
                if(p.shadow)shadow(x,y,std::clamp(f.width*p.scale/3,4,11));
                sprite(x,y,f.pixels,f.width,f.height,colors,p.scale,p.flip);
                break;
            }
            break;
        }
    }
}
}
