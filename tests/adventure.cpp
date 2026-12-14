// c++ -std=c++20 -Ilib tests/adventure.cpp -o build/adventure && build/adventure
#include "iso/kit.hpp"
#include <cstdio>
#include <cstdlib>

namespace vale {
#include "../games/ember-vale/game.hpp"
}
namespace frost {
#include "../games/frostwatch/game.hpp"
}
namespace vault {
#include "../games/moss-vault/game.hpp"
}

static void require(bool ok,const char* label){
    if(ok)return;
    std::fprintf(stderr,"FAIL %s\n",label);
    std::exit(1);
}
template<class G> void play(G& game,const char* commands) {
    iso::playback(commands,[&](const Input& input){
        game.step(input);
        return game.outcome!=0;
    });
}

static void resources(){
    using namespace iso::adventure;
    Meter pack{1,3};
    require(!pack.spend(2)&&pack.value==1,"atomic debit");
    require(!pack.spend(-1)&&pack.gain(-1)==0&&pack.drain(-1)==0,"negative inventory operations");
    require(pack.gain(20)==2&&pack.drain(5)==3&&pack.empty(),"return actual transfer");
    Vitality life{{4,4}};
    require(life.hit(2,2)&&!life.hit(3,4),"same frame protection");
    life.tick();
    require(!life.hit(3,4),"grace lasts");
    life.tick();
    require(life.hit(7,4)&&life.health.empty(),"lethal after grace");
    Progress rank;
    require(rank.earn(8)==2&&rank.level==3&&rank.xp==1&&rank.threshold==5,"XP carries over");
    Random a{42},b{42};
    for(int n=0;n<256;++n)require(a.next()==b.next(),"deterministic random stream");
    Maze<7> wall;
    wall.cells[8]=wall.cells[40]=true;
    require(wall.nextStep(1,1,5,5)==Maze<7>::Point{1,1},"no path");
}

static void rpg(){
    vale::Game g;
    play(g,".79");
    require(g.foes[0].clock==28&&g.life.health.value==5,"telegraph before damage");
    play(g,"B .50");
    require(g.life.health.value==5&&g.recharge>0,"active Veil protects");
    play(g,".920");
    require(g.outcome<0,"standing still is dangerous");
    g={};
    play(g,"R45 A130");
    require(g.choosing&&g.rank.level==2&&g.power==1,"level requires a separate choice");
    play(g,"B");
    require(g.stage==1&&g.life.health.capacity==7&&g.life.health.value==7,"heart upgrade");
    play(g,"R165 A280 A");
    require(g.stage==2&&g.power==2&&g.rank.level==3,"power upgrade");
    require(g.allowed(11,7)&&!g.allowed(11,8),"bridge clearance");
}

static void survival(){
    frost::Game g;
    play(g,"A");
    require(g.wood.empty()&&g.flame.value==1318,"no free fuel");
    play(g,"L90");
    require(g.wood.value==2&&g.stores[0].refill>0,"gather automatically");
    play(g,"A .175");
    require(g.wood.value==2,"feed requires fire");
    int heat=g.heat.value;
    play(g,"B");
    require(g.heat.value>heat&&g.wood.value==1,"portable warmth");
    play(g,"R90");
    int fire=g.flame.value;
    play(g,"A");
    require(g.flame.value==fire+538&&g.wood.empty(),"nine seconds of fuel minus two ticks");
    g={};
    play(g,".899");
    require(g.storm(),"first squall starts");
    fire=g.flame.value;
    play(g,".");
    require(g.flame.value==fire-4,"double drain in a squall");
    play(g,".900");
    require(g.outcome<0&&g.flame.empty(),"fire out");
    g={};
    play(g,"R90 .700");
    require(g.outcome<0&&g.heat.empty()&&!g.flame.empty(),"exposure loss");
}

// Walk the shortest route to the key and then to the stairs, varying only
// when to trigger Stun and how low to let HP fall before using a pod.
// Every action goes through the same controller as a player's saved proof.
static bool clearSeed(int seed,int stunAfter,int healAt){
    vault::Game g;
    for(int i=1;i<seed;++i)play(g,"B");
    for(int n=0;n<360 && !g.outcome;++n){
        auto [a,b]=g.map.nextStep(g.x,g.y,g.key?9:g.keyX(),g.key?9:g.keyY());
        if(g.health.value<=healAt && g.seeds.value)play(g,"B");
        if(g.turns>=stunAfter && !g.cooldown)play(g,"A");
        play(g,a>g.x?"R":a<g.x?"L":b>g.y?"D":"U");
    }
    return g.outcome==1;
}

static void dungeon(){
    for(int seed=1;seed<=99;++seed){
        bool won=false;
        for(int delay=1;delay<=9 && !won;++delay)
            for(int healAt=3;healAt<=6 && !won;++healAt)
                won=clearSeed(seed,delay,healAt);
        require(won,"input-only victory on every selectable seed");
    }
    vault::Game g;
    auto first=g.map.cells;
    play(g,"B");
    require(g.seed==2&&g.map.cells!=first&&g.turns==0,"select a new seed");
    for(int seed=1;seed<=99;++seed)for(int depth=1;depth<=3;++depth){
        g.seed=seed;g.floorNo=depth;g.generate();
        auto& map=g.map;
        for(int i=0;i<121;++i){
            int a=i%11,b=i/11;
            if(!map.cells[i])continue;
            if(a==1&&b==1)continue;
            auto [x,y]=map.nextStep(a,b,1,1);
            require(std::abs(x-a)+std::abs(y-b)==1,"every floor tile connects");
        }
        require(map.floor(g.keyX(),g.keyY())&&map.floor(9,9),"key and exit reachable");
    }
    g={};
    play(g,"U L .180");
    require(g.turns==0&&g.health.value==7,"blocked steps and idle cost nothing");
    play(g,"D A D R R");
    require(g.stun==0&&g.cooldown==5,"stun counts steps only");
    // Ignore the key and cross thorns into pursuing beetles on seed one.
    g={};
    play(g,"DDRRDDDDDULRDU");
    require(g.outcome<0,"beetles catch an indecisive runner");
}

int main(){
    resources();rpg();survival();dungeon();
    std::puts("PASS adventure meters, grace, XP, 99 winning seeds, 297 connected floors, upgrades, squalls, stun and loss routes");
}
