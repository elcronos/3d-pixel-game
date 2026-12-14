#pragma once
// Fixed-step building blocks. Units are cells, cells per tick and ticks at 60 Hz.
// No renderer, world bounds, input device or game state is assumed here.
#include <algorithm>
#include <cmath>

namespace iso::motion {
struct Vec {
    float x=0,y=0;
    Vec operator+(Vec b) const { return {x+b.x,y+b.y}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y}; }
    Vec operator*(float n) const { return {x*n,y*n}; }
    float length() const { return std::hypot(x,y); }
    Vec unit() const {
        float n=length();
        return n>1.e-6f ? (*this)*(1.f/n) : Vec{};
    }
};

// Sum the two radii before passing a combined contact distance.
inline bool near(Vec a,Vec b,float radius){
    Vec d=a-b;
    return radius>=0 && d.x*d.x+d.y*d.y<=radius*radius;
}

inline float approach(float current,float target,float delta){
    float d=std::max(0.f,delta);
    return current+std::clamp(target-current,-d,d);
}

// Mirror overshoot to keep edge rebounds free of sticky frames. Pass the
// center's allowed interval, already inset by the ball's radius. Displacements
// longer than a court are folded too. Restitution attenuates per impact.
inline bool reflect(float& position,float& speed,float low,float high,float restitution=1){
    if(!(high>low)){position=low;speed=0;return false;}
    if(position>=low && position<=high)return false;
    float span=high-low;
    float q=position<low?low-position:position-high;
    float phase=std::fmod(q,2*span);
    float offset=std::min(phase,2*span-phase);
    position=position<low?low+offset:high-offset;
    float count=std::ceil(q/span);
    speed*=std::pow(std::clamp(restitution,0.f,1.f),count);
    if(std::fmod(count,2.f)!=0)speed=-speed;
    return true;
}

// Arcade vehicle controller. Integrate speed along a centerline, lateral across
// it. A negative target reverses. Send zero steering to recenter the wheels.
struct Drive {
    float speed=0,lateral=0;
    void tick(float steer,float targetSpeed,float throttle=.002f,
              float handling=.012f,float maxLateral=.085f){
        speed=approach(speed,targetSpeed,throttle);
        lateral=approach(lateral,std::clamp(steer,-1.f,1.f)*maxLateral,handling);
    }
};

// World-up height over one-way platforms. Supply the highest surface under
// the actor, or e.g. -100 in empty air. Detect a downward crossing before
// landing, so a character can pass through a new platform from below.
// For lifts, floorDelta is this floor's vertical travel since the last tick.
// Use the previous surface for the crossing test, even on the first frame
// above a moving platform.
struct Jump {
    float height=0,velocity=0;
    bool grounded=true;
    int grace=6,buffer=0;
    bool tick(bool jumpPressed,float floor,float impulse=.19f,float gravity=.008f,float floorDelta=0){
        if(jumpPressed)buffer=7;
        float oldFloor=floor-floorDelta;
        if(grounded && std::abs(height-oldFloor)<.0001f){
            height=floor;
            oldFloor=floor;
            grace=6;
        }
        grounded=false;
        bool launched=buffer>0 && grace>0;
        if(launched){
            velocity=impulse;
            buffer=grace=0;
        }
        float previous=height;
        velocity-=std::max(0.f,gravity);
        height+=velocity;
        if(!launched && previous>=oldFloor && height<=floor){
            height=floor;
            velocity=0;
            grounded=true;
            grace=6;
        }else if(grace>0)--grace;
        if(buffer>0)--buffer;
        return launched;
    }
};
}
