// c++ -std=c++20 -Ilib tests/motion.cpp -o build/motion-test && build/motion-test
#include "iso/motion.hpp"
#include "iso/kit.hpp"
#include <cassert>
#include <cstdio>

namespace match {
#include "../games/tide-cup/game.hpp"
}
namespace rally {
#include "../games/comet-rally/game.hpp"
}
namespace gardens {
#include "../games/cloudbound/game.hpp"
}

template<class G> void play(G& game,const char* inputs){
    iso::playback(inputs,[&](Input in){game.step(in);return game.outcome!=0;});
}

static void checkGames(){
    // The point is not awarded at launch. A lost ball resets for a new serve.
    match::Game otter{};
    play(otter,"A .330");
    assert(otter.points==0 && otter.foe==1 && otter.serving);
    play(otter,"A .330 A .330");
    assert(otter.outcome==-1 && otter.foe==3);
    otter={};
    play(otter,"A .153 B .48 A .160");
    assert(otter.points==1 && otter.foe==0 && otter.serving);
    play(otter,"A .153 B .48 A .160 A .153 B .48 A .100");
    assert(otter.outcome==1 && otter.points==3);

    rally::Game rider{};
    play(rider,".180");
    assert(!rider.racing && rider.progress==0);
    play(rider,"A .10");
    assert(rider.turbo>0 && rider.bank==0 && rider.progress>0);
    play(rider,".55");
    assert(rider.charged[0] && rider.bank==1);
    play(rider,".2200");
    assert(rider.outcome==-1);
    rider={};
    play(rider,"U54");
    assert(rider.rough());
    play(rider,"B80");
    assert(!rider.rough());

    gardens::Game hare{};
    play(hare,"R1800");
    assert(hare.outcome==-1 && hare.life==0);
    hare={};
    play(hare,"R35 A R77 A R65");
    assert(hare.base==2 && hare.life==3 && hare.score()==2);
    play(hare,"R56");
    assert(hare.base==2 && hare.life==2 && hare.x==18);
    hare={};
    play(hare,"R35 A R77 A R65 A R54 A R15 B R42 A R15 B R42 A R50");
    assert(hare.outcome==1 && hare.life==3 && hare.score()==6);
    std::puts("PASS Tide Cup points and match, Comet Rally steering, charge and loss, Cloudbound lives, checkpoint and coins");
}

// Continuous stick pressure plus jump and dash taps. Sweep the launch tile
// and moving lift phase so a successful single replay cannot mask tunneling.
static void checkContinuousRuns(){
    int successes=0;
    for(float strength:{.8f,.9f,1.f})for(float offset:{-.45f,-.1f,.3f}){
        for(int start=0;start<175;start+=7){
            gardens::Game game{};
            Controller pad{};
            int dashAt=-1;
            for(int tick=0;tick<start;++tick)game.step({});
            for(int tick=0;tick<650 && !game.outcome;++tick){
                int tile=game.island(game.x);
                bool launch=game.jump.grounded && tile>=0 && tile<6
                    && game.x>=game.land[tile].end+offset;
                if(launch && (tile==3||tile==4))dashAt=tick+18;
                Input next=pad.read(1,0,launch,tick==dashAt);
                next.moveX=strength;
                game.step(next);
            }
            assert(game.outcome==1 && game.life==3);
            ++successes;
        }
    }
    std::printf("PASS %d continuous-run combinations of joystick strength, takeoff and lift phase\n",successes);
}

int main(){
    checkGames();
    checkContinuousRuns();
    using namespace iso::motion;
    assert(Vec{}.unit().length()==0);
    assert(near(Vec{3,4}.unit(),{.6f,.8f},.0001f));
    assert(near({2,1},{2,2},1));
    assert(!near({2,1},{2,2},.999f));
    assert(approach(-1,1,.5f)==-.5f);
    assert(approach(2,1,5)==1);
    assert(approach(2,1,-1)==2);

    float x=11,v=3;
    assert(reflect(x,v,0,10,.5f) && x==9 && v==-1.5f);
    assert(!reflect(x,v,0,10) && x==9 && v==-1.5f);
    x=-12;
    assert(reflect(x,v,0,10) && x==8 && v==-1.5f);
    x=22;v=4;
    assert(reflect(x,v,0,10,.5f) && x==2 && v==1);
    assert(!reflect(x,v,2,2) && v==0);

    Drive cart;
    for(int i=0;i<12;i++)cart.tick(2,.06f,.01f,.02f,.10f);
    assert(cart.speed==.06f && cart.lateral==.10f);
    for(int i=0;i<10;i++)cart.tick(0,0,.01f,.02f,.10f);
    assert(cart.speed==0 && cart.lateral==0);

    Jump j;
    assert(j.tick(true,0));
    assert(!j.tick(true,0)); // no second jump in air
    for(int i=0;i<60;++i)j.tick(false,1);
    assert(j.grounded && j.height==1);
    for(int i=0;i<4;++i)j.tick(false,-100);
    assert(j.tick(true,-100)); // forgiving edge
    for(int i=0;i<60;++i)j.tick(false,0);
    assert(j.grounded && j.height==0);
    for(int i=0;i<10;++i)j.tick(false,-100);
    assert(!j.tick(true,-100)); // too far past the edge
    Jump rising{1.506f,-.146f,false,0,0};
    rising.tick(false,49.f/32,.19f,.008f,1.f/32);
    assert(rising.grounded && rising.height==49.f/32);
    rising.tick(false,48.f/32,.19f,.008f,-1.f/32);
    assert(rising.grounded && rising.height==48.f/32);
    Jump early{.1f,-.1f,false,0,0};
    assert(!early.tick(true,0) && early.grounded);
    assert(early.tick(false,0)); // buffered press on approach
    std::puts("PASS motion vectors, contact, rebounds, steering, coyote time, jump buffering and landings");
}
