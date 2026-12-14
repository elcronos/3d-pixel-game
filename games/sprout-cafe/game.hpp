// Running a cafe. Every move or successful job advances one kitchen turn.
struct Game {
    using Batch = iso::strategy::Batch;
    static constexpr int Quota=20, Shift=76;
    struct Recipe {
        int x, cost, turns, payout, color;
        std::string dish;
        Batch batch;
    };
    std::array<Recipe,2> menu{{
        {3,2,4,5,7,"pie",{}},
        {6,1,2,3,5,"jam",{}}
    }};
    int outcome=0, note=0, x=4, y=6, coins=0, fruit=0, tray=-1, day=0;
    int anim=0, repeat=0, feedback=0, flight=0, runner=0;
    float px=4, py=6;
    bool left=false;
    Batch crop;
    std::string message;

    void say(const std::string& s) { message=s; feedback=90; }
    bool onFarm() const {return x==4 && y==6;}
    int readyOrder() const {
        for(int n=0;n<2;n++) if(menu[n].batch.ready())return n;
        return -1;
    }
    bool floor(int i,int j) const {
        return i>=3 && i<=6 && j>=3 && j<=6;
    }
    bool work() {
        if(onFarm()){
            if(!crop.idle()){say("Berries grow back with each turn");return false;}
            if(fruit>3){say("Basket full. Work at a gold or red stove");return false;}
            fruit+=3;
            crop.start(6);
            note=9;
            return true;
        }
        for(int n=0;n<2;n++){
            auto& r=menu[n];
            if(x!=r.x)continue;
            if(y==3){
                if(tray!=n){say("Bring a tray of "+r.dish+" here");return false;}
                coins+=r.payout; tray=-1; note=19;
                say("Table served!  +"+std::to_string(r.payout)+" coins");
                return true;
            }
            if(y!=5)continue;
            if(r.batch.ready()){
                if(tray>=0){say("Serve your tray first, or call Runner");return false;}
                r.batch.take();tray=n;note=16;
                return true;
            }
            if(!r.batch.idle()){say("Still cooking. Move or use Runner to wait");return false;}
            if(fruit<r.cost){say("Work on green to pick more berries");return false;}
            fruit-=r.cost; r.batch.start(r.turns);note=12;
            return true;
        }
        say("Use Work on a colored diamond");return false;
    }
    void dispatch(){
        const int n=readyOrder();
        if(n<0){say("Waiting one turn");note=4;return;}
        auto& r=menu[n];
        r.batch.take();
        coins+=r.payout-1;
        flight=37;runner=n;note=17;
        say("Runner took "+r.dish+" for "+std::to_string(r.payout-1)+" coins");
    }
    void turn(){
        day++;
        if(coins>=Quota){outcome=1;note=26;}
        else if(day>=Shift){outcome=-1;note=27;}
    }
    void step(const Input& i){
        if(outcome)return;
        ++anim;
        if(feedback>0)--feedback;
        if(flight>0)--flight;
        int dx=i.dx,dy=i.dy;
        if(dx||dy)repeat=20;
        else if(i.hx||i.hy){
            if(--repeat<=0){dx=i.hx;dy=i.hy;repeat=12;}
        }else repeat=0;
        bool growing=!crop.idle();
        bool advance=false;
        bool idle0=menu[0].batch.idle(),idle1=menu[1].batch.idle();
        if(i.a){feedback=0;advance=work();}
        else if(i.b){dispatch();advance=true;}
        else if((dx||dy)&&floor(x+dx,y+dy)){
            x+=dx;y+=dy;left=dx-dy<0;feedback=0;note=25;advance=true;
        }
        if(advance){
            // A newly planted crop or newly started recipe takes its full duration.
            if(growing&&crop.tick())crop.take();
            if(!idle0&&menu[0].batch.tick())note=14;
            if(!idle1&&menu[1].batch.tick())note=14;
            turn();
        }
        px+=std::clamp(x-px,-.125f,.125f);
        py+=std::clamp(y-py,-.125f,.125f);
    }
    std::string hint() const {
        if(outcome>0)return "All smiles! "+std::to_string(coins)+" coins before closing";
        if(outcome<0)return "Closed short of 20. Runner saves delivery turns";
        if(feedback)return message;
        if(onFarm()){
            if(!crop.idle())return "Crop in "+std::to_string(crop.remaining())+" turns. Runner waits or delivers";
            if(!fruit)return "Work here to pick 3 berries";
            return "Gold stove bakes pie. Red pot makes jam";
        }
        for(int n=0;n<2;n++){
            const auto& r=menu[n];
            if(x!=r.x)continue;
            if(y==3)return (tray==n?"Work to serve ":"Table wants ")+r.dish+" for "+std::to_string(r.payout)+" coins";
            if(y!=5)continue;
            if(r.batch.ready())return "Work takes "+r.dish+". Runner delivers for 1 less";
            if(!r.batch.idle())return r.dish+" ready in "+std::to_string(r.batch.remaining())+" turns. Runner waits";
            if(tray==n)return "Take "+r.dish+" to the matching guest diamond";
            return "Work makes "+r.dish+" for "+std::to_string(r.cost)+(n==0?" berries":" berry");
        }
        if(tray>=0)return "Bring "+menu[tray].dish+" to the matching guest";
        if(readyOrder()>=0)return "Work at a ready stove or send Runner";
        if(!fruit)return "Work on green to pick 3 berries";
        return "Work by the pie oven or jam pot";
    }
    void paint(Scene& s)const{
        s.board(10,10);
        for(int j=0;j<10;j++)for(int i=0;i<10;i++){
            bool water=i==0||j==0||i==9||j==9;
            bool grass=i<2||i>7||j<2||j>7;
            int h=water?0:grass?3:5;
            int tint=water?12:grass?10:floor(i,j)?3:2;
            for(const auto& r:menu)
                if(i==r.x&&(j==3||j==5))tint=r.color;
            if(i==4&&j==6)tint=10;
            s.tile(i,j,tint,water?1:grass?0:5,h);
            if(floor(i,j)&&tint!=3)s.rim(i,j,8,h+1);
            if(water&&((i+j)%5==1))s.actor(i,j,"pad",1,1,false,false);
        }
        for(int i:{1,3,8})s.actor(i,1,"tree",3,1,i==8);
        for(int j:{3,6})s.actor(1,j,"tree",3);
        for(int i:{1,3,6,8})s.actor(i,8,"buds",3);
        for(int j:{3,6})s.actor(8,j,"buds",3);
        for(int i:{2,7}){
            s.actor(i,2,"shade",5);
            s.actor(i,7,"barrel",5);
        }
        s.actor(4,7,crop.idle()?"crop":"buds",5);
        s.actor(5,7,crop.idle()?"crop":"buds",5);
        for(int n=0;n<2;n++){
            const auto& r=menu[n];
            const int stove=n?7:2;
            s.actor(stove,5,n?"pot":"oven",5);
            s.actor(r.x,2,n?"bear":"fox",5);
            s.actor(r.x,2,r.dish,27+(anim/30)%2,1,false,false);
            if(r.batch.ready()){
                s.actor(stove,5,r.dish,24+(anim/15)%2,1,false,false);
                s.spark(stove,5,7,36);
            }else if(!r.batch.idle())s.actor(stove,5,"steam",21+(anim/6)%5,1,false,false);
        }
        const bool moving=px!=x||py!=y;
        s.actor(px,py,moving&&(anim/6)%2?"walk":"hero",5,1,left);
        if(tray>=0)s.actor(px,py,menu[tray].dish,31,1,false,false);
        if(flight){
            float t=1-flight/37.f;
            s.actor(menu[runner].x,5-3*t,"bird",19+int(11*std::sin(t*3.14f)),1,false,false);
        }
        s.status("$"+std::to_string(coins)+"/20  Fruit "+std::to_string(fruit)+"  Turns "+std::to_string(Shift-day));
        s.hint(hint());
    }
};
