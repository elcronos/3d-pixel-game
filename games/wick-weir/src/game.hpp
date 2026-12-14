#pragma once
#include <array>
#include <string>
#include <vector>
#include <cmath>
#include <cstdint>
namespace ww {
struct V {
    float x=0,z=0;
    V operator+(V b)const{return {x+b.x,z+b.z};}
    V operator-(V b)const{return {x-b.x,z-b.z};}
    V operator*(float b)const{return {x*b,z*b};}
};
inline float len(V a){return std::sqrt(a.x*a.x+a.z*a.z);}
inline float dist(V a,V b){return len(a-b);}
inline V norm(V a){float n=len(a);return n>0.0001f?a*(1/n):V{};}
enum class Tile { Water, Grass, Path, Bridge, Stone, Gate };
struct Cell { Tile type=Tile::Water; int gate=-1; };
enum class PropType { Tree, Fence, Cottage, Rock, Mill, Tower };
struct Prop { PropType type; V pos; float w,d,h; }; // width, depth, height. Fence long axis = greater of w,d.
struct Gate { V socket, crossing; bool shortcut=false; int guard=-1,secondGuard=-1; V approach{}; };
struct Level {
    static constexpr int minX=-45, minZ=-75, width=155, height=135;
    std::vector<Cell> cells=std::vector<Cell>(width*height);
    Cell at(int x,int z)const;
    Cell at(V p)const{return at(int(std::round(p.x)),int(std::round(p.z)));}
    std::vector<Prop> props;
    std::vector<Gate> gates;
    V spawn{},beacon{},collectible{},exit{}; // Interact with exit to advance or ring bell.
    std::vector<V> nests;
    V creature{}; bool hasCreature=false;
    const char* name="";
};
Level makeLevel(int area);
enum class Lamp { Hand, Flying, Ground, Socket, Recall };
enum class Event { Foot, Water, Throw, Recall, Land, Gate, Bell, Dash, Collect, Beacon, Smother, Warning, Hurt, Checkpoint };
enum class Phase { Playing, Failed, Won };
enum class Pose { Idle, Walk, Throw, Recall, Dash };
enum class Mood { Rest, Turn, Swarm, Feed, Return };
struct Swarm { V home,pos,dir; Mood mood=Mood::Rest; float timer=0; };
struct Creature { V pos,target; float windup=0, splash=0, cooldown=0; };
struct Save {
    int area=0; unsigned gates=0,beacons=0,collectibles=0;
    V checkpoint{-2,1}; int seconds=0;
};
struct Input {
    V move{}; // world, length <=1
    V aim{}; // world direction or zero = facing, optional range in distance
    float distance=6;
    bool lantern=false, dash=false, interact=false, turning=false;
};
struct Landing { V pos; int socket=-1; };
struct Game {
    Save save{};
    bool dirty=false; // write save on dirty and clear
    Level level;
    V player{},facing{1,0},light{}; // light x,z always, including flight
    float lightY=0, time=0, dashCooldown=0, dim=0, invulnerable=0, transition=0;
    int health=3;
    Lamp lamp=Lamp::Hand;
    Phase phase=Phase::Playing;
    Pose pose=Pose::Idle;
    std::vector<Swarm> swarms;
    Creature creature{};
    std::string message; float messageTime=0;
    std::vector<Event> events; // consume/clear after all steps, accumulates
    Game();
    void load(Save s);
    void retry();
    void step(const Input&,float dt=1.f/60);
    Landing preview(const Input&)const;
    bool open(int i)const{return i>=0 && i<32 && (save.gates&(1u<<i));}
    bool lit()const{return save.beacons&(1u<<save.area);}
    bool collected()const{return save.collectibles&(1u<<save.area);}
    bool guarded(int i)const;
    bool revealed(V center)const; // same logic as collision
    bool walkable(V p)const;
    std::string hint()const; // contextual action/objective, input agnostic
    V objective()const; // target for compass
private:
    Landing landing{};
    V origin{},dashDir{},lastShore{};
    struct Guidance { V target{}; unsigned gates=0; std::vector<int> next; };
    mutable Guidance nav;
    bool canGuide(V p)const;
    void guideTo(V target)const;
    float poseTime=0, flight=0, dashTime=0, foot=0, elapsed=0;
    int socket=-1;
    void checkpoint(V p);
    void say(std::string text,float duration=3);
    void damage(const char* why);
    void attack(float dt);
    void interact();
    bool blocked(V p,float margin=0.16f)const;
};
}
