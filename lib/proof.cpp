#include "iso/kit.hpp"
#include "autogen.hpp"
#include "game.hpp"
#include <iostream>
#include <string_view>

static bool valid(const Scene& s){
    if(s.items.empty() || s.bottom.empty() || s.top.empty() || s.w<1 || s.h<1)return false;
    if constexpr(ISO_WORLD_3D){
        if(s.w>48 || s.h>48 || !s.focused || !std::isfinite(s.focusX) ||
           !std::isfinite(s.focusY) || !std::isfinite(s.span) || s.span<8 || s.span>32 ||
           s.focusX<0 || s.focusY<0 || s.focusX>s.w-1 || s.focusY>s.h-1){
            std::cerr<<"Invalid world dimensions or focus. Use s.focus(x,y,8..32) inside the map.\n";
            return false;
        }
    }else if(s.w+s.h>22)return false;
    bool terrain=false,prop=false,character=false;
    for(const auto& item:s.items){
        if(item.index<0||item.index>15||item.pattern<0||
           !std::isfinite(item.x)||!std::isfinite(item.y)||item.scale<1||item.scale>2)return false;
        if(item.kind==Scene::Prop || item.kind==Scene::Glow){
            if(!ISO_WORLD_3D || item.pattern>11 || !std::isfinite(item.size) ||
               item.size<.2f || item.size>4.f){
                std::cerr<<"Invalid world prop or glow\n";return false;
            }
            prop|=item.kind==Scene::Prop;
        }else if(item.pattern>7)return false;
        if(item.kind==Scene::Ground){
            terrain=true;
            if(ISO_WORLD_3D && (item.x<0||item.y<0||item.x>=s.w||item.y>=s.h||
               item.lift< -16||item.lift>128))return false;
        }
        if(item.kind==Scene::Actor){
            if(!std::isfinite(item.faceX)||!std::isfinite(item.faceY))return false;
            character|=item.name=="hero"||item.name=="walk";
            bool found=false;
            for(const auto& f:cart::frames)found|=item.name==f.name;
            if(!found){std::cerr<<"Missing actor "<<item.name<<'\n';return false;}
        }
    }
    if(ISO_WORLD_3D && (!terrain || !prop || !character)){
        std::cerr<<"World needs terrain, at least one prop and a hero or walk sprite.\n";
        return false;
    }
    return true;
}
int main(){
    Game game{};
    Scene scene;
    int ticks=0;
    game.paint(scene);
    if(game.outcome || !valid(scene)){std::cerr<<"Invalid opening scene\n";return 2;}
    bool bad=false;
    bool finished=iso::playback(cart::solution,[&](Input in){
        game.note=0;
        game.step(in);
        ++ticks;
        scene.clear();
        game.paint(scene);
        bad=!valid(scene);
        if(in.dx||in.dy||in.a||in.b||game.outcome||bad)
            std::cout<<ticks<<"  "<<scene.top<<"  "<<scene.bottom<<'\n';
        return bad||game.outcome!=0;
    });
    if(bad||!finished||game.outcome!=1){
        std::cerr<<(bad?"Invalid scene or sprite":"Replay failed to win")<<" at tick "<<ticks<<"\n";
        return 1;
    }
    std::cout<<"PASS "<<cart::title<<" in "<<ticks<<" ticks\n";
}
