// Moss Vault. A turn passes only on a successful move. Regenerate the
// entire run with the same seed to practice or compare routes.
struct Game {
    using Map = iso::adventure::Maze<11>;
    using Meter = iso::adventure::Meter;
    struct Bug {int x, y; bool alive=true;};
    int outcome=0,note=0,time=0,turns=0,floorNo=1,seed=1;
    int hold=0,stun=0,cooldown=0,flare=0,damage=0,notice=0;
    int x=1,y=1;
    float vx=1,vy=1;
    bool left=false,key=false;
    Map map;
    Meter health{7,7},seeds{1,3};
    std::array<int,121> items{};  // 1 thorn, 2 pod
    std::vector<Bug> bugs;
    std::string caption;

    Game(){generate();}
    int keyX() const {return floorNo==2 ? 1:9;}
    int keyY() const {return floorNo==2 ? 9:1;}
    void generate(){
        iso::adventure::Random random{std::uint32_t(seed*151+floorNo*2371)};
        map.carve(random,32);
        bugs.clear();items.fill(0);
        x=y=1;vx=vy=1;key=false;left=false;
        hold=cooldown=stun=damage=flare=0;
        std::vector<Map::Point> candidates;
        for(int b=1;b<=9;++b)for(int a=1;a<=9;++a){
            if(!map.floor(a,b) || a+b<6 || (a==9&&b==9) || (a==keyX()&&b==keyY()))continue;
            candidates.push_back({a,b});
        }
        // Every floor has at least 49 cells. Sample objects without replacement.
        for(int n=0;n<8+floorNo*2;++n){
            int pick=random.below(int(candidates.size()));
            auto [a,b]=candidates[pick];
            std::swap(candidates[pick],candidates.back());
            candidates.pop_back();
            if(n<1+floorNo)bugs.push_back({a,b});
            else items[b*11+a]=n<4+floorNo?2:1;
        }
    }
    void say(const char* msg){caption=msg;notice=92;}
    bool bugAt(int a,int b) const {
        for(const auto& bug:bugs)if(bug.alive && bug.x==a && bug.y==b)return true;
        return false;
    }
    void wound(){
        health.drain(1);note=1;damage=25;
        if(health.empty())outcome=-1;
    }
    void enemies(){
        if(stun){--stun;return;}
        if(turns%2)return;
        for(auto& bug:bugs)if(bug.alive){
            auto [a,b]=map.nextStep(bug.x,bug.y,x,y);
            if(a==x && b==y){
                wound();say("Bitten! Move into a beetle to squash it");
                if(outcome)return;
            }else if(!bugAt(a,b)){bug.x=a;bug.y=b;}
        }
    }
    void move(int dx,int dy){
        int a=x+dx,b=y+dy;
        if(!map.floor(a,b))return;
        ++turns;
        if(cooldown)--cooldown;
        left=dx-dy<0;x=a;y=b;note=25;
        for(auto& bug:bugs)if(bug.alive && bug.x==x && bug.y==y){
            bug.alive=false;note=14;say("Squashed! Watch for its friends");
        }
        int& item=items[y*11+x];
        if(item==1){wound();say("Thorns! Tap Seed to heal with a pod");}
        if(item==2){seeds.gain(1);note=13;say("Pod! Seed restores 2 HP");}
        item=0;
        if(outcome)return;
        if(!key && x==keyX() && y==keyY()){
            key=true;note=19;say("Key found. Reach the golden stairs below");
        }
        if(x==9 && y==9){
            if(!key)say("Door locked. Find the gold key");
            else {
                if(floorNo==3){outcome=1;return;}
                ++floorNo;generate();health.gain(1);note=22;
                say("Deeper! New floor and +1 HP");return;
            }
        }
        enemies();
    }
    void step(const Input& in){
        if(outcome)return;
        ++time;
        if(notice)--notice;
        if(damage)--damage;
        if(flare)--flare;
        if(in.b){
            if(!turns){seed=seed%99+1;generate();note=12;return;}
            if(health.value==health.capacity)say("Full health. Save your pods");
            else if(seeds.spend(1)){health.gain(2);note=17;say("Pod restored health");}
            else say("Collect the red berries for more seeds");
        }
        if(in.a && turns && !cooldown){
            stun=3;cooldown=8;flare=28;note=29;
            say("Beetles stunned for three steps");
        }
        if(in.dx||in.dy){hold=1;move(in.dx,in.dy);}
        else if(in.hx||in.hy){
            if(++hold>=18 && (hold-18)%12==0)move(in.hx,in.hy);
        }else hold=0;
        vx+=std::clamp(float(x)-vx,-.16f,.16f);
        vy+=std::clamp(float(y)-vy,-.16f,.16f);
    }
    std::string hint() const {
        if(outcome>0)return "Three vaults cleared. The spore colony lives!";
        if(outcome<0)return "No HP. Avoid thorns and step onto beetles";
        if(!turns)return "Seed "+std::to_string(seed)+"   Move to start or tap Seed to reroll";
        if(notice)return caption;
        if(health.value<=3 && !seeds.empty())return "Low health! Seed heals 2 HP";
        if(key)return "Take the key to the glowing stairs";
        if(!cooldown)return "Stun stops beetles. Walk onto them to win";
        return "Find the key. Beetles move every other step";
    }
    void paint(Scene& s) const {
        s.board(11,11);
        for(int b=0;b<11;++b)for(int a=0;a<11;++a){
            if(!map.floor(a,b)){
                bool edge=!a||!b||a==10||b==10;
                s.tile(a,b,edge?4:5,0,edge?4:6);
                if((a==0 && (b==4||b==8)) || (b==0 && (a==4||a==8)))
                    s.actor(a,b,"pillar",4);
                else if((a==0 && b==6) || (b==0 && a==6) || (a==10 && b==1) || (b==10 && a==1))
                    s.actor(a,b,"torch",4);
                else if((a+b*2+floorNo)%3==1)
                    s.actor(a,b,"weed",edge?4:6,1,a%2,false);
                continue;
            }
            s.tile(a,b,(a==9 && b==9)?11:2,7,0);
            if(items[b*11+a]==1)s.actor(a,b,"thorns");
            if(items[b*11+a]==2)s.actor(a,b,"pod");
            if(!key && a==keyX() && b==keyY()){
                s.rim(a,b,12);s.actor(a,b,"key",4+int(std::sin(.06f*time)*2));
                s.spark(a,b,12,22);
            }
        }
        if(x!=9 || y!=9)s.actor(9,9,"stair");
        if(key){s.rim(9,9,12);s.spark(9,9,13,20);}
        for(const auto& bug:bugs)if(bug.alive){
            if(!stun && turns%2 && std::abs(bug.x-x)+std::abs(bug.y-y)==1)
                s.rim(bug.x,bug.y,9);
            int offset=items[bug.y*11+bug.x] || (!key && bug.x==keyX() && bug.y==keyY())
                || (bug.x==9 && bug.y==9)?11:0;
            s.actor(bug.x,bug.y,stun?"stunned":"beetle",offset,1,bug.x>x);
        }
        if(flare)for(auto [a,b]:Map::directions)
            s.spark(x+a*(28-flare)*.081f,y+b*(28-flare)*.081f,14,10);
        bool stride=std::abs(vx-x)+std::abs(vy-y)>.08f;
        s.actor(vx,vy,stride?"walk":"hero",stride?2:0,1,left);
        s.rim(x,y,damage?9:14);
        s.status("Floor "+std::to_string(floorNo)+"/3  HP "+std::to_string(health.value)+
                 "  Pod "+std::to_string(seeds.value)+"  Stun "+(cooldown?std::to_string(cooldown):"OK"));
        s.hint(hint());
    }
};
