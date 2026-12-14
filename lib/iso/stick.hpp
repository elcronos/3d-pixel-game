#pragma once
#include <algorithm>
#include <cmath>

namespace iso {
// A diamond board has four diagonal exits. Use the quadrant for angled
// presses. Retain the keyboard direction for a nearly axial drag.
struct BoardDirection {int x=0,y=0;};
inline BoardDirection boardDirection(float x,float y){
    float ax=std::abs(x),ay=std::abs(y);
    if(ax*ax+ay*ay<.0256f)return {};
    if(ay<ax*.035f)return {x>0?1:-1,0};
    if(ax<ay*.035f)return {0,y>0?1:-1};
    if(x>0)return y>0?BoardDirection{1,0}:BoardDirection{0,-1};
    return y<0?BoardDirection{-1,0}:BoardDirection{0,1};
}
// Screen coordinates, all distances in the same units (CSS or framebuffer pixels).
struct Thumbstick {
    struct Axis { float x=0, y=0; };
    int owner=-1;
    Axis origin{}, axis{}, tap{};
    float radius=1;
    bool consumed=false;

    void reset(){ *this={}; }
    void begin(int finger, float x,float y,float cx,float cy,float r){
        if(owner>=0)return;
        owner=finger;
        radius=std::max(1.f,r);
        origin=std::hypot(x-cx,y-cy)<=radius ? Axis{cx,cy} : Axis{x,y};
        consumed=false; tap={};
        drag(finger,x,y);
    }
    void drag(int finger,float x,float y){
        if(finger!=owner || owner<0)return;
        float dx=x-origin.x, dy=y-origin.y, n=std::hypot(dx,dy);
        const float strength=std::clamp((n/radius-.065f)/.59f,0.f,1.f);
        axis=n>0 ? Axis{dx*strength/n,dy*strength/n} : Axis{};
        if(!consumed&&strength>0)tap=axis;
    }
    void end(int finger){
        if(finger!=owner)return;
        owner=-1; axis={};
    }
    // A complete gesture between frames still gets one simulation tick.
    Axis sample(){
        Axis result=owner>=0 ? axis : tap;
        if(owner<0 || axis.x!=0 || axis.y!=0){consumed=true; tap={};}
        return result;
    }
};
}
