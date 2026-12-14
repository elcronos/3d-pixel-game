#include "game.hpp"
#include <algorithm>
#include <cassert>
#include <utility>
#include <functional>
#include <queue>
namespace ww {
using std::max;
using std::min;
Cell Level::at(int x,int z)const {
    if(x<minX || z<minZ || x>=minX+width || z>=minZ+height)return {};
    return cells[(z-minZ)*width+(x-minX)];
}
namespace {
using T=Tile;
using P=PropType;
struct Builder {
    Level l;
    void put(int x,int z,T t,int g=-1) {
        assert(x>=l.minX && x<l.minX+l.width && z>=l.minZ && z<l.minZ+l.height);
        Cell& cell=l.cells[(z-l.minZ)*l.width+(x-l.minX)];
        if(t==T::Path && cell.type!=T::Grass)return;
        if(t==T::Stone && cell.type!=T::Water)return;
        cell={t,g};
    }
    void rect(int x,int z,int u,int v,T t=T::Grass,int g=-1) {
        for(int i=x;i<=u;i++)for(int j=z;j<=v;j++)put(i,j,t,g);
    }
    void island(int x,int z,int u,int v) {
        // Shear off corners in uneven steps for readable channels.
        for(int i=x;i<=u;i++)for(int j=z;j<=v;j++){
            int edge=min(i-x,u-i)+min(j-z,v-j);
            if(edge>=((i*7+j*13+2100)%5<2?3:2))put(i,j,T::Grass);
        }
    }
    void lane(std::initializer_list<V> points,T t=T::Path,int size=2) {
        V a=*points.begin();
        for(V b:points){
            int n=max(1,int(len(b-a)*3));
            for(int i=0;i<=n;i++){
                V p=a+(b-a)*(float(i)/n);
                int x=int(std::round(p.x)),z=int(std::round(p.z));
                rect(x,z,x+size-1,z+size-1,t);
            }
            a=b;
        }
    }
    void prop(P type,V p,float w,float d,float h){l.props.push_back({type,p,w,d,h});}
    void pine(float x,float z,float h){prop(P::Tree,{x,z},h*.60f,h*.60f,h);}
    void grove(std::initializer_list<V> points){
        for(V p:points)pine(p.x,p.z,3.6f+float(int(std::abs(p.x*31+p.z*13))%33)*.1f);
    }
    void rock(float x,float z,float d){prop(P::Rock,{x,z},d,d*.85f,d*.7f);}
    void rail(float x,float z,float length,bool vertical=false){prop(P::Fence,{x,z},vertical?.24f:length,vertical?length:.24f,.96f);}
    void gate(V socket,int x,int z,int u,int v,bool guard=false,bool shortcut=false) {
        Gate g{socket,{.5f*(x+u),.5f*(z+v)},shortcut};
        if(guard) {g.guard=int(l.nests.size());l.nests.push_back(socket);}
        rect(x,z,u,v,T::Gate,int(l.gates.size()));
        l.gates.push_back(g);
        put(int(socket.x),int(socket.z),T::Grass);
    }
    void green();
    void reedmill();
    void weir();
};
void Builder::green() {
    l.name="Cottage Green";
    l.spawn={-2,1}; l.beacon={-24,-13}; l.exit={-31,-11}; l.collectible={21,20};
    // Doorstep, east quay and the bronze cup across the brook.
    island(-14,-11,4,12); rect(3,-4,4,4);
    island(9,-6,21,10); rect(7,-3,9,-2); rect(8,-4,11,-2);
    lane({{-3,0},{-2,1},{4,1}},T::Path,2);
    lane({{9,1},{13,1},{17,5},{21,5}});
    gate({7,-2},5,0,8,2);
    prop(P::Cottage,{-3,-3},5.6f,4.2f,4.9f);
    grove({{-13,-5},{-11,-7},{-8,-9},{-7,-6},{-4,-8},{-1,-7},{1,-9},{3,-6},{-10,-3},{-12,1},{-13,4},
           {-9,6},{-12,7},{-8,10},{-6,9},{-2,11},{3,9},{2,7},{-7,3},{10,-3},{12,-4},{15,-3},{19,-5},
           {19,0},{11,8},{14,7},{10,5},{20,9}});
    pine(-9,0,5.8f); pine(1.6f,-4,4.5f); pine(-4.5f,6.8f,3.5f);
    rail(-5.9f,3.5f,3.8f); rail(1.4f,3.8f,4.6f); rail(-7.8f,2.4f,2.25f,true);
    rail(2.4f,-1.7f,3.2f); rail(12,3.7f,4.6f); rail(18,2,3.5f);
    rock(3.3f,-2.5f,.8f); rock(-6.7f,-1.6f,.85f); rock(-1,6.3f,1.35f); rock(9.7f,3.2f,1.15f);
    // A glint in the reed bed rewards an early detour.
    island(15,17,23,23); lane({{16,10},{16,13},{19,16},{19,18}},T::Stone);
    grove({{17,20},{18,22},{22,19}}); rock(21,22,1.4f);
    // Carry light across the bent ford to the orchard.
    island(28,0,40,14); lane({{21,5},{24,5},{24,7},{28,7}},T::Stone);
    lane({{28,7},{31,7},{33,5},{33,0}});
    grove({{30,2},{35,2},{38,3},{39,6},{36,9},{33,12},{31,10},{29,11},{38,11}});
    rail(31.4f,3.8f,3,true); rail(36,5,5,true); rock(34,9,1.7f);
    rect(32,-7,34,-1,T::Bridge); island(26,-20,40,-8);
    lane({{33,-8},{33,-12},{30,-15},{26,-15}});
    grove({{28,-18},{31,-19},{34,-17},{37,-18},{37,-12},{36,-9},{29,-11},{27,-12}});
    rail(31,-10,4,true); rail(29,-17.5f,4); rock(35,-13,1.3f);
    island(8,-25,20,-10); rect(21,-13,23,-12);
    gate({23,-12},21,-16,25,-14);
    lane({{20,-15},{15,-15},{11,-19},{11,-25}});
    grove({{9,-13},{11,-13},{15,-11},{17,-12},{19,-18},{16,-20},{14,-23},{17,-24},{9,-20}});
    rail(13.5f,-21,4,true); rock(12,-13.5f,1.2f);
    // A second river at the high meadows winds back toward the bell road.
    island(-14,-42,9,-31); lane({{11,-25},{11,-28},{6,-28},{6,-32}},T::Stone);
    lane({{6,-31},{6,-35},{4,-37},{-3,-37},{-8,-34},{-14,-34}});
    grove({{7,-40},{3,-40},{-2,-41},{-5,-39},{-12,-40},{-13,-37},{-1,-33},{2,-34},{-5,-32},{-11,-32}});
    prop(P::Cottage,{-9,-40},4.1f,3,3.8f);
    rail(1,-35,4); rail(-8,-37.5f,4); rock(4,-33,1.3f);
    island(-34,-40,-20,-24); rect(-20,-38,-17,-37);
    gate({-17,-37},-19,-35,-15,-33);
    lane({{-20,-34},{-26,-34},{-29,-31},{-29,-24}});
    grove({{-32,-38},{-29,-37},{-25,-36},{-22,-39},{-33,-33},{-31,-29},{-26,-29},{-24,-26},{-21,-30}});
    rail(-26,-30,4,true); rock(-30,-35,1.2f);
    island(-34,-18,-20,-7); lane({{-29,-24},{-29,-21},{-26,-21},{-26,-18}},T::Stone);
    lane({{-26,-18},{-26,-13},{-24,-13}});lane({{-27,-13},{-29,-11},{-31,-11}});
    grove({{-33,-13},{-31,-16},{-28,-16},{-22,-15},{-21,-10},{-26,-9},{-30,-8}});
    const V banks[]={{3,1},{27,-15},{-13,-34}};
    for(int i=0;i<int(l.gates.size());i++)l.gates[i].approach=banks[i];
}
void Builder::reedmill(){
    l.name="Reedmill";
    l.spawn={-4,4};l.beacon={-28,-22};l.exit={-35,-24};l.collectible={9,27};
    // Main yard: the western towpath is flooded. A barrel bridge to the east
    // is folded up on the other bank until the mill winch is reached.
    island(-9,-10,5,12); lane({{-9,5},{-4,5},{-3,2},{-3,-10}});
    lane({{-3,2},{5,2}});lane({{-3,7},{-3,12}});
    grove({{-8,-6},{-7,-9},{-6,-4},{1,-6},{4,-7},{3,-3},{-8,0},{-7,8},{-5,10},{2,8},{4,6}});
    rail(-5.6f,-4,5.3f,true);rail(.7f,-2,4,true);rail(2,4.8f,4);rock(.6f,6.5f,1.3f);
    island(-15,-32,5,-16);rect(1,-15,3,-13);
    gate({2,-13},-4,-15,-2,-11,true);
    lane({{-3,-16},{-3,-21},{0,-24},{5,-24}});
    prop(P::Mill,{-8,-26},6,5,6.8f);
    lane({{-8,-23},{-8,-21},{-3,-21}});
    grove({{-13,-28},{-14,-24},{-12,-18},{-9,-30},{-4,-30},{0,-28},{4,-30},{2,-19},{-6,-17}});
    rail(-9,-19,5);rail(-1,-19,4,true);rock(-3,-25.8f,1.7f);
    // The upper race bends around an island. Moths here can be left
    // feeding on dry land before walking the far bank.
    island(13,-34,28,-16);
    lane({{5,-24},{8,-24},{8,-27},{13,-27}},T::Stone);
    lane({{13,-27},{17,-27},{20,-23},{24,-23},{26,-27},{28,-27}});
    grove({{15,-30},{19,-31},{21,-28},{23,-29},{26,-31},{14,-21},{18,-20},{20,-18},{27,-20}});
    prop(P::Cottage,{18,-32},4.4f,3,4.2f);
    rock(22,-26,1.8f); rail(16,-24,4);rail(22,-21,5);
    island(34,-40,48,-22); rect(31,-24,34,-23);
    gate({31,-24},29,-28,33,-26,true);
    lane({{34,-27},{36,-27},{39,-30},{41,-29},{41,-22}});
    grove({{35,-35},{38,-38},{42,-36},{46,-37},{44,-31},{46,-27},{36,-24},{44,-24}});
    prop(P::Mill,{39,-35},5,4,6.5f);rail(39,-25,5,true);rock(43,-29,1.3f);
    // A slow pool guardian attacks the marked patch of decking.
    island(34,-14,51,3);rect(40,-21,42,-15,T::Bridge);
    l.creature={44,-18};l.hasCreature=true;
    lane({{41,-14},{41,-10},{38,-5},{34,-5}});
    grove({{37,-11},{39,-9},{44,-10},{46,-13},{49,-8},{46,-3},{36,-1},{42,1}});
    rail(37,-7.3f,4);rail(43.8f,-7,5,true);rock(40,-3,1.3f);
    island(12,-10,28,11);rect(28,-9,31,-8);
    gate({31,-8},29,-6,33,-4);
    lane({{28,-5},{23,-5},{20,-2},{20,5},{17,6},{16,10}});
    lane({{20,2},{12,2}});
    grove({{13,-6},{16,-8},{20,-7},{24,-9},{26,-2},{24,2},{27,7},{22,8},{14,9}});
    prop(P::Mill,{17,-6},5,4,7);
    rail(17,-.6f,5); rail(22.7f,3,4,true); rock(23,-2,1.2f);
    // The lower winch releases the west lock across the mill yard.
    island(-33,-6,-16,12); gate({14,6},-15,4,-10,6,true);
    gate({13,-2},6,1,11,3,false,true);
    lane({{-16,5},{-20,5},{-24,1},{-29,1},{-29,-6}});
    grove({{-18,-3},{-21,-2},{-31,-3},{-32,3},{-29,7},{-26,9},{-21,8},{-18,10}});
    rail(-23,-2,5);rock(-26,4,1.5f);
    // Optional shortcut skips the low route through the reed beds and its leaf.
    island(-11,19,21,33);
    lane({{16,11},{16,15},{18,15},{18,19}},T::Stone);
    lane({{18,19},{18,24},{13,24},{9,27},{3,27},{-3,22},{-3,19}});
    // The west winch also releases this downstream span. Until then the
    // pond can only be entered from the east, preserving the circuit.
    rect(-4,13,-2,18,T::Gate,3);
    grove({{-9,22},{-7,25},{-9,30},{-2,28},{1,21},{5,24},{8,31},{13,30},{16,27},{19,30},{12,21},{15,20}});
    rail(6,25,5);rail(15,26,4);rock(0,26,1.8f);
    l.nests.push_back({5,25});
    island(-38,-29,-20,-14);
    lane({{-29,-6},{-29,-10},{-25,-10},{-25,-14}},T::Stone);
    lane({{-25,-14},{-25,-18},{-28,-22},{-35,-24}});
    grove({{-36,-18},{-34,-21},{-33,-27},{-28,-26},{-24,-24},{-22,-20},{-30,-17}});
    rail(-30,-20,4);rock(-23,-18,1.4f);
    const V banks[]={{-2,-9},{27,-27},{35,-5},{20,5},{17,2}};
    for(int i=0;i<int(l.gates.size());i++)l.gates[i].approach=banks[i];
}
void Builder::weir(){
    l.name="Bell Weir";l.spawn={-33,38};l.collectible={18,52};l.beacon={25,-58};l.exit={17,-59};
    // Lower basin. Three feeder channels weave through the drowned village.
    island(-40,25,-24,44);
    lane({{-33,38},{-33,34},{-30,31},{-24,31}});
    grove({{-39,31},{-36,28},{-32,27},{-28,28},{-37,37},{-36,42},{-30,41},{-26,39},{-27,35}});
    prop(P::Cottage,{-33,29},4.4f,3,4);rail(-30,35,4,true);rock(-36,33,1.5f);
    island(-17,20,2,44);rect(-21,27,-17,28);
    gate({-21,27},-23,30,-18,32,true);
    lane({{-17,31},{-11,31},{-6,26},{2,26}});
    grove({{-15,24},{-12,22},{-10,27},{-6,22},{0,22},{-14,35},{-12,41},{-5,38},{-7,33},{0,32}});
    prop(P::Cottage,{-3,35},5,4,4.4f);rail(-9,34,5);rail(-2,29,6);rock(-7,30,1.4f);
    l.nests.push_back({-1,24});
    // A submerged lane crosses a half-collapsed ferry. Follow the stones
    // to the east or take the old jetty south to a sheltered leaf.
    island(12,22,28,43);
    lane({{2,26},{6,26},{6,30},{12,30}},T::Stone);
    lane({{12,30},{17,30},{20,33},{23,33},{25,31},{28,31}});lane({{18,31},{18,43}});
    grove({{14,26},{17,23},{20,26},{25,25},{27,28},{14,34},{16,39},{21,37},{24,41},{26,36}});
    prop(P::Mill,{22,26},5,4,6.5f);rail(15.5f,33,4);rail(20.5f,39,4,true);rock(21,30,1.4f);
    island(12,49,24,56);lane({{18,43},{18,45},{15,45},{15,49}},T::Stone);
    grove({{14,53},{18,55},{22,51}});rock(19,50,1.1f);
    island(35,22,55,38);rect(31,35,35,36);
    gate({31,35},29,30,34,32);
    lane({{35,31},{39,31},{42,34},{48,34},{50,31},{50,27},{46,24},{46,22}});
    grove({{36,26},{40,24},{43,27},{49,24},{53,27},{53,34},{48,37},{40,36},{37,34}});
    prop(P::Cottage,{45,30},5,4,5);rock(40,28,1.5f);rail(48,31,4,true);
    // The surge beneath the raft gives the dash a second use.
    island(37,-7,57,11);
    rect(45,12,47,21,T::Bridge);l.creature={49,16};l.hasCreature=true;
    lane({{46,11},{46,8},{43,4},{37,4}});
    grove({{39,-3},{42,0},{46,-4},{51,-5},{54,-2},{55,5},{50,8},{42,8},{38,7}});
    prop(P::Mill,{49,1},6,4,7);rail(41,6.5f,4);rock(46,5,1.1f);
    island(11,-7,29,12);rect(29,0,33,1);
    gate({33,0},30,3,36,5,true);
    lane({{29,4},{25,4},{21,8},{16,8},{14,6},{14,2},{11,0}});
    grove({{12,-4},{17,-5},{21,-4},{25,-2},{27,1},{25,9},{21,11},{13,10}});
    prop(P::Cottage,{19,2},5,4,4.3f);rock(22,4,1);rail(18,5.7f,5);
    // The second channel swings back above the cottages.
    island(-10,-11,3,8);
    lane({{11,0},{7,0},{7,-5},{3,-5}},T::Stone);
    lane({{3,-5},{-2,-5},{-5,-2},{-5,2},{-10,2}});
    grove({{1,-9},{-3,-8},{-8,-9},{-9,-4},{0,1},{1,6},{-5,6}});
    rail(-2.7f,0,5,true);rock(-7,-1,1.4f);
    island(-39,-16,-18,12);rect(-18,-3,-14,-2);
    gate({-14,-2},-17,1,-11,3,true);
    lane({{-18,2},{-23,2},{-27,6},{-32,6},{-35,3},{-35,-6},{-30,-11},{-30,-16}});
    grove({{-37,-11},{-35,-14},{-32,-7},{-32,0},{-37,7},{-31,10},{-25,8},{-21,6},{-21,-2},{-24,-8},{-27,-13}});
    prop(P::Mill,{-28,-2},6,5,7);rail(-32,3.5f,4);rail(-27,-9,5,true);rock(-24,-4,1.6f);
    // The high weir. A narrow approach leads across the drowned quays
    // to a paired swarm. One pool of light on dry land will hold both.
    island(-39,-40,-18,-23);
    lane({{-30,-16},{-30,-19},{-34,-19},{-34,-23}},T::Stone);
    lane({{-34,-23},{-34,-29},{-30,-33},{-26,-33},{-22,-28},{-18,-28}});
    grove({{-37,-35},{-33,-37},{-28,-36},{-23,-37},{-20,-33},{-21,-25},{-26,-26},{-31,-27},{-37,-27}});
    prop(P::Cottage,{-28,-28},4,3,4);rail(-23,-34,4);rock(-33,-33,1.3f);
    island(-10,-40,7,-20);rect(-13,-32,-10,-31);
    gate({-13,-31},-17,-29,-11,-27);
    lane({{-10,-28},{-6,-28},{-2,-24},{3,-24},{7,-28}});
    grove({{-8,-35},{-3,-36},{3,-37},{5,-32},{-5,-23},{1,-21},{-1,-30}});
    prop(P::Mill,{0,-34},5,4,7);rail(1,-27,4);rock(-5,-30,1.2f);
    island(16,-37,36,-18);
    lane({{7,-28},{11,-28},{11,-32},{16,-32}},T::Stone);
    lane({{16,-32},{21,-32},{24,-29},{24,-23},{29,-23},{34,-28},{36,-28}});
    grove({{18,-35},{23,-35},{28,-33},{31,-35},{34,-32},{18,-27},{21,-24},{26,-19},{31,-21},{35,-24}});
    prop(P::Cottage,{29,-28},4,3,4.4f);rail(26.4f,-26,4,true);rock(21,-29,1.2f);
    l.nests.push_back({25,-28});
    island(43,-40,63,-16);rect(39,-25,43,-24);
    gate({39,-24},37,-29,42,-27,true);
    lane({{43,-28},{47,-28},{51,-33},{57,-33},{62,-28},{63,-28}});
    grove({{45,-34},{49,-36},{55,-38},{60,-35},{48,-23},{53,-20},{60,-24},{45,-20}});
    prop(P::Cottage,{54,-27},5,4,5);rail(52,-30,4);rock(59,-27,1.7f);
    island(71,-39,88,-18);
    lane({{63,-28},{66,-28},{66,-25},{71,-25}},T::Stone);
    lane({{71,-25},{78,-25},{82,-29},{82,-39}});
    grove({{72,-32},{76,-36},{80,-37},{85,-35},{86,-28},{83,-24},{78,-20},{74,-22}});
    prop(P::Mill,{76,-31},5,4,7);rail(80,-32,5,true);rock(80,-23,1.4f);
    island(73,-68,95,-48);
    lane({{82,-39},{82,-43},{86,-43},{86,-48}},T::Stone);
    lane({{86,-48},{86,-53},{82,-59},{73,-59}});
    grove({{75,-64},{79,-65},{85,-62},{91,-63},{93,-58},{90,-52},{82,-51},{76,-51}});
    rail(82,-55,5);rock(87,-57,1.4f);prop(P::Cottage,{90,-58},4,3,4.1f);
    island(44,-70,63,-46);rect(63,-56,69,-55);
    gate({69,-56},64,-60,72,-58,true);
    l.gates.back().secondGuard=int(l.nests.size());
    l.nests.push_back({76,-57});
    // Bell road: settle the water, carry the last light up the final ford.
    lane({{63,-59},{59,-59},{55,-63},{50,-63},{47,-60},{47,-56},{44,-54}});
    grove({{46,-66},{52,-68},{58,-66},{61,-63},{60,-53},{56,-50},{48,-51},{52,-55}});
    prop(P::Cottage,{54,-59},5,3,4);rail(50,-58,4,true);rock(56,-61,1.1f);
    island(10,-69,34,-48);
    lane({{44,-54},{40,-54},{40,-58},{34,-58}},T::Stone);
    lane({{34,-58},{25,-58},{21,-58},{17,-59}});
    prop(P::Tower,{17,-62},5,4,7);
    prop(P::Cottage,{28,-64},5,4,5);prop(P::Cottage,{23,-65},4,3,4);
    grove({{12,-66},{16,-67},{21,-68},{32,-63},{12,-58},{14,-53},{18,-54},{25,-52},{31,-54},{28,-50}});
    rail(22,-55,5);rail(30,-55,4);rock(14,-60,1.3f);
    const V banks[]={{-25,31},{27,31},{38,4},{-9,2},{-18,-28},{35,-28},{74,-59}};
    for(int i=0;i<int(l.gates.size());i++)l.gates[i].approach=banks[i];
}
}
Level makeLevel(int area){
    Builder b;
    if(area==1)b.reedmill();
    else if(area==2)b.weir();
    else b.green();
    return std::move(b.l);
}
Game::Game(){load({});}
void Game::say(std::string text,float duration){message=std::move(text);messageTime=duration;}
void Game::load(Save s) {
    if(s.area<0 || s.area>2)s={};
    level=makeLevel(s.area);
    save=s;
    player=save.checkpoint;
    lamp=Lamp::Hand;
    dim=0;
    if(!std::isfinite(player.x)||!std::isfinite(player.z)||std::abs(player.x)>200||std::abs(player.z)>200||
       !walkable(player)||level.at(player).type==T::Stone)player=save.checkpoint=level.spawn;
    nav.next.clear();
    lastShore=light=player;
    lightY=1;
    pose=Pose::Idle;phase=Phase::Playing;
    invulnerable=1.7f;
    health=3;
    time=poseTime=dashTime=flight=foot=dashCooldown=messageTime=elapsed=transition=0;
    facing={1,0};
    swarms.clear();
    for(V p:level.nests)swarms.push_back({p,p,{1,0}});
    creature={level.creature,level.creature,0,0,1};
    socket=-1;
    dirty=false;events.clear();message.clear();
}
void Game::retry(){load(save);transition=.42f;say("Lantern rekindled",1.4f);}
bool Game::blocked(V p,float r)const{
    if(dist(p,level.beacon)<1.04f+r || dist(p,level.exit)<(save.area==2?.74f:.27f)+r)return true;
    for(const auto& gate:level.gates)if(dist(p,gate.socket)<.58f+r)return true;
    for(const auto& q:level.props){
        V d=p-q.pos;
        if(std::abs(d.x)>q.w*.5f+r || std::abs(d.z)>q.d*.5f+r)continue;
        if(q.type==P::Tree){if(len(d)<q.w*.12f+r)return true;}
        else if(q.type==P::Rock){if(len(d)<q.w*.43f+r)return true;}
        else return true;
    }
    return false;
}
bool Game::revealed(V center)const{
    if(lamp!=Lamp::Hand)return center.x==std::round(player.x) && center.z==std::round(player.z);
    return dist(center,player)<=(dim>0?1.7f:3.45f);
}
bool Game::walkable(V p)const{
    auto c=level.at(p);
    if(c.type==T::Water || (c.type==T::Gate && !open(c.gate)))return false;
    if(c.type==T::Stone && !revealed({std::round(p.x),std::round(p.z)}))return false;
    return !blocked(p);
}
bool Game::guarded(int i)const{
    if(i<0 || i>=int(level.gates.size()) || open(i))return false;
    auto& g=level.gates[i];
    for(int guard:{g.guard,g.secondGuard}){
        if(guard<0)continue;
        const auto& swarm=swarms[guard];
        if(swarm.mood!=Mood::Feed || dist(swarm.pos,g.socket)<4.8f)return true;
    }
    return false;
}
Landing Game::preview(const Input& in)const{
    V aim=norm(in.aim); if(len(aim)<.01f)aim=facing;
    float reach=std::clamp(in.distance,.5f,6.f);
    V tip=player+aim*reach;
    // Catch a nearby cup in a broad cone. The simulation and reticle share this result.
    int cup=-1;
    float best=1000;
    for(int i=0;i<int(level.gates.size());i++){
        V p=level.gates[i].socket-player;
        float d=len(p),along=p.x*aim.x+p.z*aim.z,across=std::abs(p.z*aim.x-p.x*aim.z);
        float score=across+std::abs(d-reach)*.2f;
        if(d<=min(6.75f,reach+1.2f) && ((d<.9f && along>=0) || (along>.76f*d && across<2.9f)) && score<best){
            cup=i;best=score;
        }
    }
    if(cup>=0)return {level.gates[cup].socket,cup};
    auto valid=[this](V p){
        auto c=level.at(p);
        return c.type!=T::Water && c.type!=T::Stone && (c.type!=T::Gate||open(c.gate)) && !blocked(p,.20f);
    };
    if(valid(tip))return {tip};
    // Prefer actual dry ground near the intended endpoint, never a disappearing tile.
    V result=lastShore;
    best=1000;
    int px=int(std::round(player.x)),pz=int(std::round(player.z));
    for(int x=px-7;x<=px+7;x++)for(int z=pz-7;z<=pz+7;z++){
        V p{float(x),float(z)};
        float d=dist(tip,p);
        if(d<best && dist(p,player)<=6.35f && valid(p)){result=p;best=d;}
    }
    return {result};
}
void Game::checkpoint(V p){
    save.checkpoint=p;
    dirty=true;
    events.push_back(Event::Checkpoint);
}
void Game::interact(){
    if(!lit() && dist(player,level.beacon)<=2.45f){
        if(lamp!=Lamp::Hand){say("Recall the lantern first");return;}
        save.beacons|=1u<<save.area;
        checkpoint(player);events.push_back(Event::Beacon);say("Beacon lit!",2);
    }else if(lit() && dist(player,level.exit)<=2.5f){
        if(save.area==2){phase=Phase::Won;events.push_back(Event::Bell);dirty=true;return;}
        Save s=save;
        ++s.area;
        s.gates=0;
        s.checkpoint=makeLevel(s.area).spawn;
        load(s);
        transition=.7f;
        checkpoint(player);
    }else say(hint(),1.25f);
}
void Game::step(const Input& in,float dt){
    if(phase!=Phase::Playing)return;
    time+=dt;
    auto tick=[dt](float& x){x=max(0.f,x-dt);};
    if(transition>0){tick(transition);return;}
    elapsed+=dt;
    if(elapsed>=1){elapsed-=1;save.seconds++;}
    tick(messageTime);tick(invulnerable);tick(poseTime);tick(dashCooldown);tick(dashTime);tick(dim);
    if(in.turning)invulnerable=max(invulnerable,.6f);
    Landing predicted{};
    if(in.lantern && lamp==Lamp::Hand)predicted=preview(in);
    if(len(in.move)>.01f && dashTime<=0)facing=norm(in.move);
    if(in.dash && dashCooldown<=0){
        dashDir=facing;
        dashTime=.19f;dashCooldown=.95f;
        invulnerable=max(invulnerable,.30f);
        events.push_back(Event::Dash);
    }
    V delta=(dashTime>0?dashDir*10.f:in.move*3.05f)*dt;
    V prev=player;
    V next=player+V{delta.x,0};if(walkable(next))player=next;
    next=player+V{0,delta.z};if(walkable(next))player=next;
    if(level.at(player).type!=T::Stone)lastShore=player;
    float walked=dist(prev,player);
    if(walked>0){
        foot+=walked;
        if(foot>.94f){foot-=.94f;events.push_back(level.at(player).type==T::Stone?Event::Water:Event::Foot);}
    }
    if(in.lantern && lamp!=Lamp::Recall){
        if(lamp==Lamp::Hand){
            landing=predicted;origin=player;flight=0;
            lamp=Lamp::Flying;pose=Pose::Throw;events.push_back(Event::Throw);
        }else{
            if(message.find("Recall")!=std::string::npos)messageTime=0;
            origin=light;flight=0;lamp=Lamp::Recall;
            pose=Pose::Recall;events.push_back(Event::Recall);
        }
        poseTime=.26f;
    }
    if(lamp==Lamp::Flying || lamp==Lamp::Recall){
        bool out=lamp==Lamp::Flying;
        flight=min(1.f,flight+dt/(out?.34f:.22f));
        light=origin+((out?landing.pos:player)-origin)*flight;
        lightY=(out?1-flight:flight)*.75f+.25f+std::sin(flight*3.14159f)*(out?1.7f:.8f);
        if(flight>=1){
            if(out){
                socket=landing.socket;
                lamp=socket>=0?Lamp::Socket:Lamp::Ground;
                events.push_back(Event::Land);
                if(socket>=0 && !open(socket)){
                    if(guarded(socket))say("Draw the moths away from the cup");
                    else{
                        save.gates|=1u<<socket;
                        health=3;
                        if(level.at(player).type!=T::Stone)checkpoint(player);
                        else dirty=true;
                        events.push_back(Event::Gate);
                        if(save.area==1 && socket==3)say("West lock open. Try the shortcut.",3);
                        else if(save.area==2 && socket==6)say("The bell road rises from the water",3);
                        else say(level.gates[socket].shortcut?"Millrace shortcut open":"Sluice latched. Recall the light.",2.2f);
                    }
                }
            }else lamp=Lamp::Hand;
        }
    }
    if(lamp==Lamp::Hand){light=player;lightY=1;}
    if(lamp==Lamp::Socket)lightY=1.1f;
    if(dashTime>0)pose=Pose::Dash;
    else if(poseTime<=0 || pose==Pose::Dash)pose=walked>0?Pose::Walk:Pose::Idle;
    if(!collected() && dist(player,level.collectible)<1.55f){
        save.collectibles|=1u<<save.area;dirty=true;
        events.push_back(Event::Collect);say("Gilded leaf found",2);
    }
    if(in.interact){interact();if(phase!=Phase::Playing || transition>0)return;}
    if(!in.turning)attack(dt);
}
namespace {
constexpr int size=Level::width*Level::height;
int indexOf(V p){
    return (int(std::round(p.z))-Level::minZ)*Level::width+int(std::round(p.x))-Level::minX;
}
V centerOf(int i){
    return {float(i%Level::width+Level::minX),float(i/Level::width+Level::minZ)};
}
}
bool Game::canGuide(V p)const{
    auto tile=level.at(p);
    return tile.type!=Tile::Water && (tile.type!=Tile::Gate || open(tile.gate)) && !blocked(p);
}
void Game::guideTo(V target)const{
    // Flood from the next authored casting position. Prefer painted paths.
    // Only a change in the objective or water levels rebuilds this field.
    if(nav.gates==save.gates && !nav.next.empty() && dist(nav.target,target)<.01f)return;
    nav.gates=save.gates;
    nav.target=target;
    nav.next.assign(size,-1);
    std::vector<int> score(size,1000000);
    std::vector<int> cost(size,0);
    using Node=std::pair<int,int>;
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> pending;
    float radius=canGuide(target)?.1f:1.8f;
    for(int i=0;i<size;i++){
        V p=centerOf(i);
        if(!canGuide(p))continue;
        cost[i]=level.cells[i].type==Tile::Grass?15:10;
        if(dist(p,target)<radius){
            score[i]=int(dist(p,target)*10);
            pending.push({score[i],i});
            nav.next[i]=i;
        }
    }
    while(!pending.empty()){
        auto [steps,i]=pending.top();
        pending.pop();
        if(steps!=score[i])continue;
        for(int j:{i-1,i+1,i-level.width,i+level.width}){
            if(j<0 || j>=size || !cost[j] || steps+cost[j]>=score[j])continue;
            // Rails can span a seam without obstructing either cell center.
            if(blocked((centerOf(i)+centerOf(j))*.5f))continue;
            score[j]=steps+cost[j];
            nav.next[j]=i;
            pending.push({score[j],j});
        }
    }
}
V Game::objective()const{
    V target=lit()?level.exit:level.beacon;
    int gate=-1;
    if(!lit()){
        for(int i=0;i<int(level.gates.size());i++)
            if(!open(i)&&!level.gates[i].shortcut){gate=i;break;}
        if(save.area==1 && open(3) && !open(4) && player.x>10 && player.z<=11)gate=4;
    }
    if(gate>=0){
        V cup=level.gates[gate].socket;
        if(dist(player,cup)<=6.75f)return cup;
        target=level.gates[gate].approach;
    }else if(dist(player,target)<=2.45f)return target;
    guideTo(target);
    int i=indexOf(player);
    if(nav.next[i]<0){
        // A trunk can obstruct a cell center while its edge remains walkable.
        float nearest=4;
        for(int j=i-level.width,end=i+level.width;j<=end;j+=level.width)
            for(int k=j-1;k<=j+1;k++)if(k>=0 && k<size && nav.next[k]>=0 && dist(player,centerOf(k))<nearest){
                nearest=dist(player,centerOf(k));i=k;
            }
        if(nav.next[i]<0)return target;
    }
    V out=centerOf(i);
    for(int n=0;n<7 && nav.next[i]!=i;n++){
        int j=nav.next[i];
        V delta=centerOf(j)-player;
        bool clear=true;
        int steps=int(len(delta)*10)+1;
        for(int t=1;t<=steps;t++)if(!canGuide(player+delta*(float(t)/steps))){clear=false;break;}
        if(!clear)break;
        out=centerOf(j);i=j;
    }
    return out;
}
std::string Game::hint()const{
    if(lit())return dist(player,level.exit)<2.5f?(save.area==2?"Interact to ring the bell":"Interact to travel on"):
        (save.area==2?"Reach the hilltop bell":"Follow the road sign");
    if(dist(player,level.beacon)<2.45f)return lamp==Lamp::Hand?"Interact to light the beacon":"Recall your lantern";
    if(dim>0)return "Smothered! Move while it rekindles";
    if(lamp==Lamp::Socket)return socket>=0 && !open(socket)?"Recall and lure the moths away":"Recall your lantern";
    if(lamp==Lamp::Ground){
        for(const auto& s:swarms){
            if(dist(light,s.home)<15.5f && (s.mood==Mood::Turn || s.mood==Mood::Swarm))return "Wait for the moths to settle";
        }
        return "Recall your lantern";
    }
    for(int i=0;i<int(level.gates.size());i++){
        auto& g=level.gates[i];
        if(open(i)||dist(player,g.socket)>11)continue;
        if(g.shortcut && (!open(3) || player.x<9))continue;
        if(guarded(i)){
            if(save.area==2 && i==6)return "Draw both swarms away from the cup";
            return "Throw away from the cup to lure moths";
        }
        if(dist(player,g.socket)<6.75f)return g.shortcut?"Throw to open the shortcut":"Throw into the bronze cup";
        return "Approach the bronze cup";
    }
    if(level.hasCreature && dist(player,creature.pos)<8)return "Dash out of the ripple";
    for(auto& s:swarms)
        if(s.mood!=Mood::Feed && s.mood!=Mood::Return && dist(player,s.home)<10)
            return "Throw behind you to lure moths";
    for(int x=-4;x<=4;x++)for(int z=-4;z<=4;z++)
        if(level.at(player+V{float(x),float(z)}).type==T::Stone)return "Carry light to reveal the ford";
    if(save.area==1 && open(3) && player.x>2)return "Return to the west lock";
    if(save.area==2 && !open(6))return open(3)?"Find the last sluice":"Follow the old mill road uphill";
    return "Follow the trail to the beacon";
}
void Game::damage(const char* why){
    if(invulnerable>0 || phase!=Phase::Playing)return;
    invulnerable=2.6f;
    events.push_back(Event::Hurt);
    if(--health<=0){
        phase=Phase::Failed;
        say(why,60);
    }else say(why,1.75f);
}
void Game::attack(float dt){
    // The moths commit to a pool of light. Recalling it leaves them
    // circling the last patch of warmth for a generous crossing window.
    for(int i=0;i<int(swarms.size());i++){
        Swarm& s=swarms[i];
        s.timer=max(0.f,s.timer-dt);
        bool ground=lamp==Lamp::Ground || lamp==Lamp::Socket;
        bool hand=lamp==Lamp::Hand;
        bool nearby=dist(light,s.home)<(ground?15.5f:7.8f);
        int ward=-1;
        for(int j=0;j<int(level.gates.size());j++)
            if(level.gates[j].guard==i || level.gates[j].secondGuard==i)ward=j;
        bool retired=ward>=0 && open(ward);
        V protectedPoint=ward>=0?level.gates[ward].socket:s.home;
        auto steer=[&](V target,float speed) {
            V d=target-s.pos;
            if(len(d)>.01f)s.dir=norm(d);
            s.pos=s.pos+s.dir*min(len(d),speed*dt);
        };
        auto resting=[&](){
            s.mood=Mood::Rest;
            s.timer=1.2f;
        };
        auto turn=[&](){
            s.mood=Mood::Turn;
            s.timer=.85f;
            s.dir=norm(light-s.pos);
            events.push_back(Event::Warning);
        };
        auto feed=[&](){
            s.mood=Mood::Feed;
            s.timer=7;
            if(dist(s.pos,protectedPoint)<4.8f)say("Try a landing farther away",2.2f);
            else if(!guarded(ward))say("Moths settled. Recall now.",2.5f);
        };
        if(retired){
            s.mood=Mood::Return;
            steer(s.home+V{1.5f,-2.4f},.82f);
            continue;
        }
        switch(s.mood){
        case Mood::Rest:{
            float a=time*.95f+i;
            steer(s.home+V{std::sin(a)*.82f,std::cos(a)*.64f},1.4f);
            if(nearby && (ground || (hand && dim<=0 && s.timer<=0)))turn();
            break;
        }
        case Mood::Turn:
            if(ground||hand)s.dir=norm(light-s.pos);
            if(s.timer<=0)s.mood=Mood::Swarm;
            break;
        case Mood::Swarm:
            if(!nearby || (hand && dim>0)){
                s.mood=Mood::Return;
                break;
            }
            if(ground || hand){
                steer(light,ground?5.2f:3.85f);
                if(dist(s.pos,light)<.86f){
                    if(ground)feed();
                    else if(invulnerable<=0){
                        damage("Moths smothered you. Throw a lure.");
                        dim=2.1f;
                        events.push_back(Event::Smother);
                        s.mood=Mood::Return;
                    }else{s.mood=Mood::Return;}
                }
            }
            break;
        case Mood::Feed:
            if(ground && nearby){
                if(dist(light,s.pos)<1.3f)s.timer=7;
                else if(dist(s.pos,protectedPoint)<=4.8f)turn();
            }
            if(s.timer<=0)s.mood=Mood::Return;
            break;
        case Mood::Return:
            steer(s.home,2.75f);
            if(dist(s.pos,s.home)<.2f)resting();
            if(ground && nearby)turn();
            break;
        }
    }
    if(!level.hasCreature || phase!=Phase::Playing)return;
    auto& c=creature;
    c.pos=level.creature+V{.53f*std::sin(time*.74f),.68f*std::sin(time*.41f)};
    c.cooldown=max(0.f,c.cooldown-dt);
    c.splash=max(0.f,c.splash-dt);
    if(c.windup>0){
        c.windup=max(0.f,c.windup-dt);
        if(c.windup==0){
            c.splash=.48f;
            c.cooldown=2.8f;
            events.push_back(Event::Water);
            if(dist(player,c.target)<2.3f)damage("Surge! Dash out of the ring.");
        }
    }else if(c.cooldown<=0 && dist(c.pos,player)<6.7f){
        c.target=player;
        c.windup=1.12f;
        events.push_back(Event::Warning);
    }
}




}
