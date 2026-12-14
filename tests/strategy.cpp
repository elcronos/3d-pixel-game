// c++ -std=c++20 -Ilib tests/strategy.cpp -o build/strategy && build/strategy
#include "iso/kit.hpp"
#include "iso/strategy.hpp"
#include <cassert>
#include <iostream>
#include <vector>

namespace kitchen {
#include "../games/sprout-cafe/game.hpp"
}
namespace rooftops {
#include "../games/velvet-heist/game.hpp"
}

template<class G>
static void play(G& g,const char* commands) {
    iso::playback(commands,[&](Input i){g.step(i);return g.outcome!=0;});
}

static void serviceTest(){
    kitchen::Game shift;
    play(shift,"A A D"); // no double harvest or step off the deck
    assert(shift.day==1 && shift.fruit==3);
    play(shift,"ULARRRA");
    assert(shift.menu[0].batch.ready() && !shift.menu[1].batch.ready());
    play(shift,"BBA");
    assert(shift.tray==1 && shift.coins==4 && shift.menu[1].batch.idle());
    play(shift,"UUA");
    assert(shift.coins==7 && shift.tray<0);
    kitchen::Game late;
    for(int n=0;n<kitchen::Game::Shift;n++)play(late,"B");
    assert(late.outcome==-1);
    late={};
    assert(!late.outcome && !late.day && !late.coins);
}

static void moonlightTest(){
    rooftops::Game g;
    assert(g.forecast().lit(4,7));
    play(g,"R");
    assert(g.lives==2 && g.turn==1);
    assert(g.forecast().lit(5,4) && !g.forecast().lit(5,6));
    play(g,"BBBBBB BBBBBB");
    assert(g.outcome==-1);
    g={};
    play(g,"ARRRR");
    assert(!g.outcome && !g.cloak && !g.charged && g.lives==3 && g.closed(9));
    play(g,"UUU");
    assert(g.collected==1 && g.charged && !g.closed(9) && g.closed(18));
    play(g,"DD RR A RRRR DD UU RRRRR BBB RRR A RR UUU A DDD RRR");
    assert(g.lives==3 && g.collected==3 && g.outcome==1);
}

int main() {
    using namespace iso::strategy;
    Batch pot;
    assert(pot.idle() && !pot.tick() && !pot.ready() && !pot.take());
    assert(!pot.start(-1) && !pot.start(3, 0));
    assert(pot.start(3, 4) && !pot.start(2));
    assert(!pot.tick(-2) && !pot.tick(2) && pot.remaining() == 1 && !pot.take());
    assert(pot.tick(60) && !pot.tick() && pot.ready() && !pot.start(1));
    assert(pot.take() == 4 && pot.idle() && !pot.take());
    assert(pot.start(0) && pot.ready() && pot.take() == 1);
    int path[] = {4,5,6,5,4,5,6,5};
    for (int i=0;i<8;i++) {
        assert(shuttle(i,4,6)==path[i]);
        assert(shuttle(i*2+1,4,6,0,2)==path[i]);
        assert(shuttle(i,6,4)==10-path[i]);
        assert(shuttle(i,4,6,-4)==path[i]);
        assert(shuttle(i,4,4)==4);
    }
    std::vector<int> lit;
    auto wall=[](int x,int y){return x==4 || y==0;};
    auto visit=[&](int x,int y){lit.push_back(10*x+y);};
    ray(0,3,1,0,7,wall,visit);
    ray(4,3,-1,-1,5,wall,visit);
    ray(1,2,0,-1,3,wall,visit);
    ray(3,2,5,0,3,wall,visit);
    assert((lit==std::vector<int>{13,23,33,11}));
    serviceTest();
    moonlightTest();
    std::cout << "PASS strategy production, patrols, sales, stealth and retries\n";
}
