#pragma once
#include "kit.hpp"
#include "raylib.h"

namespace iso {
struct Orbit {
    static constexpr float elevation=.69f, initial=.34f;
    int heading=0, anim=0;
    float yaw=initial,from=0,turn=0,fx=0,fy=0,fz=0;
    bool tracking=false;
    bool raw=false,outlines=true,snap=true,hideUI=false;
    int width=640,height=360;
    Camera3D camera{};
    float rx=0,rz=0,cx=0,cz=0,span=16;
    void restart(){
        heading=anim=0;yaw=initial;tracking=false;
    }
    void rotate(int direction){
        if(anim)return;
        from=yaw;turn=direction*PI*.5f;
        heading=(heading+direction+4)%4;
        anim=20;
    }
    void step(){
        if(!anim)return;
        float t=1-(--anim)/20.f;
        yaw=from+turn*t*t*(3-2*t);
        if(!anim)yaw=initial+heading*PI*.5f;
    }
    // Apply the new basis on a quarter turn, never inject a new key edge.
    template<class T> void axes(T& x,T& z)const {
        for(int n=0;n<heading;n++){T temp=x;x=z;z=-temp;}
    }
    // Continuous input follows the interpolated camera through a turn.
    void analog(float& x,float& z)const {
        if(!anim){axes(x,z);return;}
        float a=yaw-initial,c=cosf(a),s=sinf(a),old=x;
        x=c*x+s*z;z=c*z-s*old;
    }
    void aim(const Scene& scene,int w,int h,int ticks){
        bool small=w<640||h<360;
        width=raw?16*std::max(1,std::min(w/16,h/9)):small?320:640;
        height=width*9/16;
        span=scene.span;
        float s=sinf(elevation),c=cosf(elevation);
        rx=cosf(yaw);rz=-sinf(yaw);
        float lift=0;
        for(const auto& item:scene.items){
            if(item.kind==Scene::Actor&&(item.name=="hero"||item.name=="walk")){
                lift=item.lift/32.f;
                break;
            }
        }
        if(!tracking||std::hypot(fx-scene.focusX,fz-scene.focusY)>span*.46f||std::abs(fy-lift)>span*.2f){
            fx=scene.focusX;fy=lift;fz=scene.focusY;tracking=true;
        }
        float k=1-std::pow(.83f,float(ticks));
        fx+=(scene.focusX-fx)*k;fy+=(lift-fy)*k;fz+=(scene.focusY-fz)*k;
        // Frame a little more of the roofs above the player. Snap only the
        // view basis, after smoothing. The eye and aim share the translation.
        float side=fx*rx+fz*rz,forward=fz*rx-fx*rz-span*.057f-fy*c/s;
        float texel=span/width;
        if(snap&&!raw){
            side=std::round(side/texel)*texel;
            forward=std::round(forward*s/texel)*texel/s;
        }
        cx=side*rx-forward*rz;cz=side*rz+forward*rx;
        camera={{cx-rz*40*c,40*s,cz+rx*40*c},{cx,0,cz},{0,1,0},span*9/16,CAMERA_ORTHOGRAPHIC};
    }
    bool facesLeft(const Scene::Item& item)const{
        if(item.faceX==0&&item.faceY==0)return item.flip;
        return item.faceX*rx+item.faceY*rz<0;
    }
    Vector3 project(float x,float y,float z)const{
        float forward=(z-cz)*rx-(x-cx)*rz;
        return {.5f+((x-cx)*rx+(z-cz)*rz)/span,
                .5f+(y*cosf(elevation)-forward*sinf(elevation))/(span*9/16),
                39.9f-forward*cosf(elevation)-y*sinf(elevation)};
    }
};
}
