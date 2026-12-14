#include "game.hpp"
#include "path.hpp"
#include <cstdio>
#include <cstdlib>
using namespace ww;

static void check(bool pass,const char* message,int line){
    if(pass)return;
    std::fprintf(stderr,"sim.cpp:%d failed: %s\n",line,message);
    std::exit(1);
}
#define CHECK(condition) check(bool(condition),#condition,__LINE__)

static Game room(int area){
    Game g;
    Save s;
    s.area=area;
    s.checkpoint=makeLevel(area).spawn;
    g.load(s);
    return g;
}

static void wait(Game& g,int frames){
    for(int f=0;f<frames;f++)g.step({});
}

static void walk(Game& g,V target){
    for(int f=0;f<600 && g.phase==Phase::Playing;f++){
        if(dist(target,g.player)<.16f)return;
        Input move;
        move.move=norm(target-g.player);
        g.step(move);
    }
    std::fprintf(stderr,"Walk in area %d to %.1f %.1f blocked at %.2f %.2f\n",
                 g.save.area,target.x,target.z,g.player.x,g.player.z);
    std::exit(1);
}

// Optional routes use only the same stick actions as the main replay. The
// millrace detour bypasses the shortcut entirely and rejoins the west lock.
static void detour(Game& g,int& cursor){
    auto follow=[&](std::initializer_list<V> route){for(V p:route)walk(g,p);};
    if(g.save.area==0){
        follow({{16,7},{16.5f,13.5f},{19.5f,16.5f},{19.5f,18.5f},{21,20},
                {19.5f,18.5f},{19.5f,16.5f},{16.5f,13.5f},{16,7},{17,5}});
    }else if(g.save.area==1){
        follow({{16,7},{16.5f,15.5f},{18.5f,15.5f},{18.5f,24},{13,24},{9,27},
                {3,27},{-3,22},{-3,2}});
        while(cursor<pointCount && dist(path[cursor].pos,{-3,2})>.01f)cursor++;
        CHECK(cursor<pointCount);
        CHECK(!g.open(4));
    }else{
        follow({{18,31},{18.5f,45.5f},{15.5f,45.5f},{15.5f,50},{18,52},
                {15.5f,50},{15.5f,45.5f},{18.5f,45.5f},{18,31},{17,30}});
    }
    CHECK(g.collected());
    Game restored;
    restored.load(g.save);
    CHECK(restored.collected());
}

// Throw toward the closest of the eight keyboard headings, at the camera yaw
// used by a freshly launched game. Even this coarse aim must hit every cup.
static void keyboardAim(Input& in){
    if(!in.lantern || len(in.aim)==0)return;
    constexpr float step=.7853981634f;
    float a=std::atan2(in.aim.z,in.aim.x);
    float rounded=step*std::round((a+.33f)/step)-.33f;
    in.aim={std::cos(rounded),std::sin(rounded)};
}

static void journey(bool collect,bool keyboard,bool reload){
    Game g;
    int cursor=0,last=-1,since=0,frames=0,beacons=0,locks=0,bells=0;
    while(frames++<80000 && cursor%4096<pointCount && g.phase==Phase::Playing){
        if(last!=cursor%4096){
            last=cursor%4096;
            since=frames;
            if(collect && !g.collected()){
                auto p=path[last].pos;
                if((g.save.area==0 && dist(p,{24.5f,5.5f})<.01f) ||
                   (g.save.area==1 && dist(p,{17,2})<.01f) ||
                   (g.save.area==2 && dist(p,{20,33})<.01f)){
                    detour(g,cursor);
                    last=cursor%4096;
                }
            }
        }
        if(frames>since+900){
            std::fprintf(stderr,"Stalled at waypoint %d (%.1f,%.1f), position %.2f %.2f, gates %x, HP %d\n",
                last+1,path[last].pos.x,path[last].pos.z,g.player.x,g.player.z,g.save.gates,g.health);
            std::exit(1);
        }
        Input in=drive(g,cursor);
        if(keyboard)keyboardAim(in);
        g.step(in);
        for(Event e:g.events){
            if(e==Event::Beacon)beacons++;
            if(e==Event::Gate)locks++;
            if(e==Event::Bell)bells++;
        }
        g.events.clear();
        CHECK(g.walkable(g.player));
        if(g.dirty && reload && g.lamp==Lamp::Hand && g.phase==Phase::Playing){
            auto save=g.save;
            g.load(save);
            CHECK(g.save.gates==save.gates && g.save.beacons==save.beacons);
            CHECK(dist(g.player,save.checkpoint)<.001f);
        }
    }
    CHECK(g.phase==Phase::Won);
    CHECK(g.save.beacons==7 && g.save.collectibles==(collect?7u:0u));
    CHECK(beacons==3 && locks==(collect?14:15) && bells==1);
    std::printf("Full run: %s, %s, %s, %d points, %d ticks plus detours, %d whole active seconds\n",
        keyboard?"8-way aim":"analogue aim",collect?"3 leaves + long way":"no leaves + shortcut",
        reload?"checkpoint reloads":"uninterrupted",pointCount,frames-1,g.save.seconds);
    g.load({});
    CHECK(g.phase==Phase::Playing && !g.save.gates && !g.save.beacons && !g.save.collectibles);
}

static void lantern(){
    Game g;
    walk(g,{3,1});
    Input in;
    in.aim={4,-3};in.lantern=true;in.move={-1,0};in.dash=true;
    auto predicted=g.preview(in);
    CHECK(predicted.socket==0);
    CHECK(!g.walkable({6,1}));
    g.step(in);
    CHECK(g.lamp==Lamp::Flying);
    wait(g,22);
    CHECK(g.lamp==Lamp::Socket && g.open(0) && g.dirty && g.walkable({6,1}));
    CHECK(dist(predicted.pos,g.light)<.001f);
    in.dash=false;in.move={};
    g.step(in); wait(g,14);
    CHECK(g.lamp==Lamp::Hand && g.open(0));
    auto save=g.save;g.load(save);
    CHECK(g.open(0) && g.walkable({6,1}));
    // Interrupt flight before reaching another cup.
    g.load({});
    walk(g,{3,1});
    g.step(in);wait(g,5);g.step(in);wait(g,30);
    CHECK(g.lamp==Lamp::Hand && !g.open(0) && dist(g.light,g.player)<.001f);
    // A player on the ford can always recall. The stone underfoot stays lit
    // and walking to the next stone is impossible without carrying the lamp.
    g.player={24,5};
    CHECK(g.walkable({24,6}) && !g.walkable({27,7}));
    CHECK(!g.revealed({27,7}));
    in.aim={1,0};g.step(in);wait(g,30);
    CHECK(g.lamp==Lamp::Ground);
    CHECK(g.level.at(g.light).type!=Tile::Stone && g.level.at(g.light).type!=Tile::Water);
    CHECK(g.walkable(g.player) && !g.walkable({24,6}) && !g.revealed({24,6}));
    g.step(in);wait(g,14);
    CHECK(g.lamp==Lamp::Hand && g.walkable({24,6}));
    std::puts("Preview, mid-flight recall, gate persistence and submerged footing passed");
}

static void pressure(){
    Game g=room(1);
    walk(g,{-3,2});walk(g,{-3,-7});walk(g,{-2,-9});
    Input camera;
    camera.turning=true;
    for(int i=0;i<300;i++)g.step(camera);
    CHECK(g.health==3 && g.phase==Phase::Playing);
    int frames=0;
    bool turned=false,dimmed=false,relit=false;
    while(g.phase==Phase::Playing && ++frames<1700){
        g.step({});
        turned|=g.swarms[0].mood==Mood::Turn;
        dimmed|=g.dim>0;
        relit|=dimmed && g.dim==0;
    }
    CHECK(g.phase==Phase::Failed && !g.message.empty() && turned && dimmed && relit);
    g.retry();
    CHECK(g.phase==Phase::Playing && dist(g.player,g.level.spawn)<.001f && g.health==3);
    std::printf("Moth loss after %d exposed ticks, turn safety, rekindling and retry passed\n",frames);
    // Test the gate denial, then solve from the same spot without retrying.
    walk(g,{-3,2});walk(g,{-3,-7});walk(g,{-2,-9});
    Input cast;
    cast.lantern=true;cast.aim={4,-4};
    g.step(cast);wait(g,40);
    CHECK(g.lamp==Lamp::Socket && !g.open(0) && g.guarded(0));
    g.step(cast);wait(g,16);
    cast.aim={0,1};g.step(cast);wait(g,241);
    CHECK(!g.guarded(0));
    g.step(cast);wait(g,210);
    cast.aim={4,-4};g.step(cast);wait(g,25);
    CHECK(g.open(0));
    for(int area=1;area<=2;area++)for(bool dodge:{false,true}){
        Game c=room(area);
        c.player=c.level.creature+V{-3,0};
        c.facing={0,1};
        c.light=c.player;
        CHECK(c.walkable(c.player));
        wait(c,64);
        CHECK(c.creature.windup>1 && dist(c.creature.target,c.player)<.001f);
        V target=c.creature.target;
        for(int i=0;i<50;i++)c.step(camera);
        CHECK(c.creature.windup>1 && c.health==3);
        wait(c,55);
        CHECK(c.creature.windup>0 && c.health==3);
        Input escape;
        escape.dash=dodge;
        c.step(escape);wait(c,18);
        CHECK(c.creature.splash>0 && dist(target,c.creature.target)<.001f);
        CHECK(c.health==(dodge?3:2));
    }
    std::puts("Guarded socket recovery, creature windup, pause immunity, dash timing passed");
}

// Probe every ford, all dry shoreline approaches and all keyboard aim angles.
static void coast(){
    int throws=0;
    for(int area=0;area<3;area++){
        Game g=room(area);
        for(auto& prop:g.level.props)CHECK(g.level.at(prop.pos).type!=Tile::Water);
        for(int z=Level::minZ;z<Level::minZ+Level::height;z++){
            for(int x=Level::minX;x<Level::minX+Level::width;x++){
                V p{float(x),float(z)};
                auto c=g.level.at(p);
                if(c.type==Tile::Water || c.type==Tile::Gate)continue;
                g.player=p;
                if(!g.walkable(p))continue;
                if(c.type!=Tile::Stone && g.walkable(p+V{1,0}) && g.walkable(p+V{-1,0}) &&
                   g.walkable(p+V{0,1}) && g.walkable(p+V{0,-1}))continue;
                for(int k=0;k<8;k++){
                    float a=k*.78539816f-.33f;
                    Input in;
                    in.aim={std::cos(a),std::sin(a)};
                    auto landing=g.preview(in);
                    auto tile=g.level.at(landing.pos).type;
                    CHECK(tile!=Tile::Water && tile!=Tile::Stone && tile!=Tile::Gate);
                    CHECK(landing.socket>=0 || g.walkable(landing.pos));
                    CHECK(dist(p,landing.pos)<=6.76f);
                    throws++;
                }
            }
        }
    }
    std::printf("Checked %d shoreline and stepping-stone previews\n",throws);
}

static void compass(){
    // Check guidance independently of the authored input recording. Lock state
    // is advanced at each valid casting location, with timed hazards frozen.
    for(int area=0;area<3;area++){
        Game g=room(area);
        int gate=0;
        int count=int(g.level.gates.size());
        int frame=0,stuck=0;
        for(;frame<30000;frame++){
            V target=g.objective();
            if(gate<count){
                V cup=g.level.gates[gate].socket;
                if(dist(target,cup)<.1f){
                    Input aim;aim.aim=cup-g.player;
                    CHECK(g.preview(aim).socket==gate);
                    g.save.gates|=1u<<gate;
                    gate++;
                    continue;
                }
            }else if(!g.lit() && dist(g.player,g.level.beacon)<2.45f){
                g.save.beacons|=1u<<area;
                continue;
            }else if(g.lit() && dist(g.player,g.level.exit)<2.45f)break;
            V previous=g.player;
            Input in;in.move=norm(target-previous);in.turning=true;
            g.step(in);
            stuck=dist(previous,g.player)<.001f?stuck+1:0;
            if(stuck>80)break;
        }
        std::printf("Compass in area %d guided through %d locks to (%.2f,%.2f), target (%.2f,%.2f) after %d frames\n",
            area,gate,g.player.x,g.player.z,g.objective().x,g.objective().z,frame);
        CHECK(gate==count && g.lit() && dist(g.player,g.level.exit)<2.45f);
    }
}

int main(){
    compass();
    Game bell=room(2);
    auto finale=bell.level.gates[6];
    CHECK(bell.guarded(6));
    auto& first=bell.swarms[finale.guard];
    auto& second=bell.swarms[finale.secondGuard];
    first.mood=Mood::Feed;first.pos={80,-59};
    CHECK(bell.guarded(6));
    second.mood=Mood::Feed;second.pos=first.pos;
    CHECK(!bell.guarded(6));
    first.mood=Mood::Rest;
    CHECK(bell.guarded(6));
    lantern();
    pressure();
    coast();
    journey(false,false,false);
    journey(false,true,false);
    journey(true,false,false);
    journey(false,false,true);
}
