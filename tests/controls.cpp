// No graphics runtime. Mirror the HUD geometry and contact sampling in main.cpp.
#include "iso/kit.hpp"
#include "iso/stick.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>

namespace {
using iso::Thumbstick;

bool neutral(const Input& i){
    return !i.dx&&!i.dy&&!i.hx&&!i.hy&&!i.a&&!i.b&&!i.holdA&&!i.holdB
        &&i.moveX==0&&i.moveY==0;
}

void direction(float x,float y,int dx,int dy){
    const auto d=iso::boardDirection(x,y);
    if(d.x!=dx||d.y!=dy){
        std::fprintf(stderr,"Input (%.5f, %.5f) selected (%d, %d), expected (%d, %d)\n",
                     x,y,d.x,d.y,dx,dy);
        std::abort();
    }
}

void boardTargets(){
    // Expected world directions are independent of the function under test.
    // Top-left goes west, top-right north, bottom-left south, bottom-right east.
    struct Arrow {int sx,sy,dx,dy;};
    constexpr Arrow arrows[]={{-1,-1,-1,0},{1,-1,0,-1},{-1,1,0,1},{1,1,1,0}};
    int count=0;
    for(float r:{34.f,49.5f,147.f})for(auto a:arrows){
        // Use a nonzero, fractional stick origin as on high-density displays.
        float cx=1.58f*r+13.25f,cy=8.25f*r;
        auto hit=[&](float u,float v){
            float x=.53f*a.sx+.485f*u, y=.51f*a.sy+.485f*v;
            direction(x,y,a.dx,a.dy);

            Thumbstick pad;
            pad.begin(3,cx+x*r,cy+y*r,cx,cy,1.35f*r);
            assert(pad.origin.x==cx&&pad.origin.y==cy);
            pad.end(3); // A complete tap before the next frame.
            auto tap=pad.sample();
            direction(tap.x,tap.y,a.dx,a.dy);
            auto after=pad.sample();
            assert(after.x==0&&after.y==0);
            ++count;
        };
        hit(0,0);
        hit(-.999f*a.sx,0); // nearest vertical axis
        hit(0,-.999f*a.sy); // nearest horizontal axis
        for(int deg=0;deg<360;++deg){
            float angle=deg*std::numbers::pi_v<float>/180.f;
            for(float radius:{.5f,.95f,1.f})
                hit(radius*std::cos(angle),radius*std::sin(angle));
        }
    }
    direction(0,0,0,0);
    direction(.10f,-.10f,0,0);
    direction(.161f,0,1,0);
    direction(-.85f,.01f,-1,0);
    direction(.85f,-.01f,1,0);
    direction(-.01f,.85f,0,1);
    direction(.01f,-.85f,0,-1);
    std::printf("PASS %d diamond arrow samples including the rims and near-axis taps\n",count);
}

void gestures(){
    Thumbstick pad;
    // An off-pad start must preserve the direction of the next drag.
    pad.begin(4,180,30,30,30,40);
    assert(pad.owner==4&&pad.origin.x==180);
    assert(pad.sample().x==0);
    pad.begin(6,30,60,30,30,40);
    pad.drag(6,90,90);
    pad.end(6);
    assert(pad.owner==4&&pad.sample().y==0);
    pad.drag(4,120,30);
    for(int n=0;n<12;++n)assert(pad.sample().x==-1);
    pad.end(4);
    assert(pad.owner==-1&&pad.sample().x==0);
    pad.drag(4,40,0);
    assert(pad.sample().y==0);

    // A quick swipe after a neutral frame must be sampled once.
    pad.begin(5,30,30,30,30,40);
    assert(pad.sample().x==0);
    pad.drag(5,54,62);
    pad.end(5);
    auto shortSwipe=pad.sample();
    assert(std::abs(shortSwipe.x-.6f)<1.e-5f && std::abs(shortSwipe.y-.8f)<1.e-5f);
    assert(pad.sample().x==0);

    // Focus loss and pointer cancellation discard both held and queued motion.
    for(bool released:{false,true}){
        pad.begin(7,54,30,30,30,40);
        if(released)pad.end(7);
        pad.reset();
        auto canceled=pad.sample();
        assert(pad.owner==-1&&canceled.x==0&&canceled.y==0);
    }
    std::puts("PASS single-owner stick, sustained input, release, sub-frame swipe and cancellation");
}

void proofInputs(){
    std::vector<Input> frames;
    auto record=[&](Input i){frames.push_back(i);return false;};
    iso::playback("R+A30 L+B2\tU+A D+B\n.3",record);
    assert(frames.size()==42);
    auto chord=[&](int first,int ticks,int x,int y,bool a){
        for(int n=0;n<ticks;++n){
            const auto& i=frames[first+n];
            assert(i.hx==x&&i.hy==y&&i.moveX==x&&i.moveY==y);
            assert(i.dx==(n==0?x:0)&&i.dy==(n==0?y:0));
            assert(i.holdA==a&&i.holdB!=a);
            assert(i.a==(a&&n==0)&&i.b==(!a&&n==0));
        }
        assert(neutral(frames[first+ticks]));
    };
    chord(0,30,1,0,true);
    chord(31,2,-1,0,false);
    chord(34,1,0,-1,true);
    chord(36,1,0,1,false);
    for(int n=38;n<42;++n)assert(neutral(frames[n]));

    frames.clear();
    iso::playback("R+A R+A A B",record);
    assert(frames.size()==8&&frames[2].dx==1&&frames[2].a);
    assert(frames[4].a&&!frames[4].hx&&frames[6].b&&!frames[6].hy);

    // playback returns true only if the callback reports victory. Count all
    // calls as well, so an invalid first token cannot masquerade as a loss.
    for(auto bad:{"+A","R+","R++A","U+L","D+.","A+B","B+A",".+B","L+ A","X","30","A72001","R+A9999999"}){
        int calls=0;
        assert(!iso::playback(bad,[&](Input){++calls;return true;}));
        assert(calls==0);
    }
    int ticks=0;
    assert(iso::playback("R+A71999",[&](Input i){return ++ticks==72000&&neutral(i);}));
    ticks=0;
    assert(!iso::playback("R+A72000 B",[&](Input i){++ticks;return i.b;}));
    assert(ticks==72000);
    std::puts("PASS proof chords, press edges, holds, release ticks, invalid starts and frame budget");
}

void beatsAndEffects(){
    constexpr iso::rhythm::Beat beat{40,24,4};
    static_assert(beat.center(0)==40&&beat.center(3)==112);
    static_assert(!beat.accepts(107,3)&&beat.accepts(108,3)&&beat.offset(108,3)==-4);
    static_assert(beat.accepts(116,3)&&!beat.missed(116,3));
    static_assert(!beat.accepts(117,3)&&beat.missed(117,3));
    static_assert(!beat.missed(0,3));
    constexpr iso::rhythm::Beat precise{0,1,0};
    static_assert(precise.accepts(1,1)&&!precise.accepts(0,1)&&precise.missed(2,1));

    Scene scene;
    scene.hint("Press E","Tap Dive");
    assert(scene.bottom=="Press E"&&scene.touchHint=="Tap Dive");
    scene.hint("Shared");
    assert(scene.bottom=="Shared"&&scene.touchHint.empty());
    scene.hint("Desktop","Touch");
    scene.burst(2,3,4,-1);
    scene.burst(2,3,4,18);
    scene.burst(2,3,4,0,0);
    assert(scene.items.empty());
    scene.burst(2,3,4,0);
    assert(scene.items.size()==6);
    for(auto& p:scene.items)assert(p.x==2&&p.y==3&&p.lift==12);
    scene.clear();
    assert(scene.items.empty()&&scene.touchHint.empty()&&scene.bottom.empty());
    scene.burst(2,3,4,5,10,2.f,7);
    assert(scene.items.size()==6);
    for(int k=0;k<6;++k){
        const auto& p=scene.items[k];
        const auto& opposite=scene.items[(k+3)%6];
        assert(p.kind==Scene::Spark&&p.index==4&&p.lift==15);
        assert(std::abs(std::hypot(p.x-2,p.y-3)-1.5f)<1.e-5f);
        assert(std::abs(p.x+opposite.x-4)<1.e-5f&&std::abs(p.y+opposite.y-6)<1.e-5f);
    }
    std::puts("PASS inclusive beat windows, touch hints and radial spark lifetime");
}
}

int main(){
    boardTargets();
    gestures();
    proofInputs();
    beatsAndEffects();
}
