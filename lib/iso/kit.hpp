#pragma once
// Public, renderer-independent cartridge interface.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <set>
#include <string>
#include <utility>
#include <vector>

// Portable rule modules, each usable independently of the graphics runtime.
#include "motion.hpp"
#include "adventure.hpp"
#include "strategy.hpp"
#include "rhythm.hpp"

struct Input {
    int dx=0,dy=0,hx=0,hy=0;
    bool a=false,b=false,holdA=false,holdB=false;
    float moveX=0,moveY=0; // world-space analog axes, length at most one
};

struct Controller {
    int x=0,y=0;
    bool a=false,b=false;
    Input read(int h,int v,bool one,bool two) {
        Input result{h!=x?h:0,v!=y?v:0,h,v,one&&!a,two&&!b,one,two,float(h),float(v)};
        x=h;y=v;a=one;b=two;
        return result;
    }
};

struct Scene {
    enum Kind { Ground, Border, Actor, Spark, Prop, Glow };
    struct Item {
        Kind kind;
        float x,y;
        int index=0,lift=0,pattern=0,scale=1;
        bool flip=false,shadow=false;
        std::string name{};
        float size=1;
        int turns=0;
        float faceX=0,faceY=0;
    };
    int w=9,h=9;
    bool focused=false;
    float focusX=0,focusY=0,span=15;
    std::vector<Item> items;
    std::string top,bottom,touchHint;
    void clear(){ items.clear();top.clear();bottom.clear();touchHint.clear();focused=false; }
    void board(int width,int height){ w=width;h=height; }
    void tile(int x,int y,int index,int pattern=0,int lift=0){
        items.push_back({Ground,float(x),float(y),index,lift,pattern});
    }
    void rim(int x,int y,int index,int lift=0){
        items.push_back({Border,float(x),float(y),index,lift});
    }
    void actor(float x,float y,std::string name,int lift=0,int scale=1,bool flip=false,bool shadow=true){
        items.push_back({Actor,x,y,0,lift,0,scale,flip,shadow,std::move(name)});
    }
    // A right-facing side profile mirrored using the projected direction.
    void facingActor(float x,float y,std::string name,float dx,float dy,int lift=0,int scale=1,bool shadow=true){
        actor(x,y,std::move(name),lift,scale,dx<0,shadow);
        items.back().faceX=dx;
        items.back().faceY=dy;
    }
    void spark(float x,float y,int index,int lift=12){
        items.push_back({Spark,x,y,index,lift});
    }
    // World mode uses x,z on the ground. Elevation is in 1/32 cell units.
    void focus(float x,float y,float width=15.f){
        focused=true;focusX=x;focusY=y;span=width;
    }
    void prop(int kind,float x,float y,int color,int lift=0,float size=1.f,int turns=0){
        Item p{Prop,x,y,color,lift,kind};
        p.size=size;p.turns=turns;
        items.push_back(p);
    }
    void glow(float x,float y,int color,int lift=24,float radius=1.f){
        Item p{Glow,x,y,color,lift};
        p.size=radius;
        items.push_back(p);
    }
    // Deterministic radial spark animation. Pass the elapsed tick count.
    void burst(float x,float y,int color,int age,int duration=18,float radius=.65f,int lift=12){
        if(age<0||age>=duration)return;
        float t=float(age)/duration;
        for(int i=0;i<6;i++){
            float angle=1.04719755f*i;
            float reach=(1-(1-t)*(1-t))*radius;
            spark(x+std::cos(angle)*reach,y+std::sin(angle)*reach,color,lift+int(32*t*(1-t)));
        }
    }
    void status(std::string s){ top=std::move(s); }
    void hint(std::string s,std::string onTouch={}){ bottom=std::move(s);touchHint=std::move(onTouch); }
};

namespace iso {
struct Frame { const char* name;const char* pixels;int width,height; };
// Decode a proof into frames. Playback goes through the same edge detector as play.
template<class Step> bool playback(const char* cursor,Step step) {
    int count=0;
    Controller controls;
    while(*cursor){
        char c=*cursor++;
        if(c==' '||c=='\t'||c=='\n')continue;
        char action=c;
        if(*cursor=='+'){
            if(c!='U'&&c!='D'&&c!='L'&&c!='R')return false;
            ++cursor;
            if(*cursor!='A'&&*cursor!='B')return false;
            action=*cursor++;
        }
        int n=0;
        while(*cursor>='0'&&*cursor<='9'){
            n=n*10+(*cursor++-'0');
            if(n>72000)return false;
        }
        int h=(c=='R')-(c=='L'),v=(c=='D')-(c=='U');
        if(!h&&!v&&c!='.'&&c!='A'&&c!='B')return false;
        for(int i=0;i<std::max(1,n);i++){
            if(++count>72000)return false;
            if(step(controls.read(h,v,action=='A',action=='B')))return true;
        }
        if(++count>72000)return false;
        if(step(controls.read(0,0,false,false)))return true;
    }
    return false;
}
}
