// Cloudbound. Side-on physics on a string of suspended gardens.
struct Game {
    struct Island {int start,end,lift,tint;};
    static constexpr std::array<Island,7> land{{
        {1,7,0,9},{10,14,15,9},{17,20,24,7},{23,25,46,7},
        {29,33,28,9},{38,41,34,7},{44,47,57,9}
    }};
    static constexpr int lane=8;
    int outcome=0,note=0,age=0,life=3,base=0,face=1;
    int dash=0,respawn=0,message=0;
    float x=4,speed=0;
    bool charged=true;
    std::array<bool,6> coins{};
    iso::motion::Jump jump;

    static int island(float pos){
        for(int k=0;k<int(land.size());k++)
            if(pos>=land[k].start-.64f&&pos<=land[k].end+.64f)return k;
        return -1;
    }
    int lift(int k,int offset=0)const{
        // The central lift and the last raft move out of phase.
        if(k==3||k==5)return land[k].lift+int(7*std::sin((age+offset)*.036f+k));
        return land[k].lift;
    }
    static float coinX(int k){return (land[k].end+land[k+1].start)*.5f;}
    int coinLift(int k)const{return std::max(lift(k),lift(k+1))+52;}
    int score()const{return int(std::count(coins.begin(),coins.end(),true));}

    void rescue(){
        x=base?land[base].start+1.f:4;
        speed=0;
        face=1;
        jump={};
        jump.height=lift(base)/32.f;
        dash=0;
        charged=true;
        note=4;
        if(!--life)outcome=-1;
        else {respawn=30;message=100;}
    }

    void step(const Input& i){
        if(outcome)return;
        ++age;
        if(message)--message;
        if(respawn){--respawn;return;}
        if(!dash){
            if(std::abs(i.moveX)>.12f)face=i.moveX>0?1:-1;
            speed=iso::motion::approach(speed,.09f*i.moveX,jump.grounded?.014f:.010f);
        }
        if(i.b&&charged&&!jump.grounded){
            dash=14;
            charged=false;
            note=28;
        }
        if(dash){
            --dash;
            speed=face*.215f;
        }
        x=std::clamp(x+speed,1.f,46.5f);
        int here=island(x);
        float floor=here<0?-100.f:lift(here)/32.f;
        bool airborne=!jump.grounded;
        float rise=here<0?0.f:floor-lift(here,-1)/32.f;
        bool takeoff=jump.tick(i.a,floor,.19f,.008f,rise);
        if(takeoff)note=14;
        if(jump.grounded){
            if(airborne)note=25;
            charged=true;
            dash=0;
            if((here==2||here==4||here==5)&&base<here){
                base=here;
                message=72;
                note=21;
            }
            if(here==6&&x>=45.5f){outcome=1;return;}
        }
        if(jump.height<-.9f){rescue();return;}
        for(int k=0;k<6;k++){
            if(!coins[k]&&std::abs(x-coinX(k))<.76f&&
                    std::abs(jump.height+.38f-coinLift(k)/32.f)<.88f){
                coins[k]=true;
                note=17+k;
            }
        }
    }

    void garden(Scene& s,int k)const{
        auto a=land[k];
        int top=lift(k);
        int width=(k==3||k==5)?1:2;
        for(int j=a.start;j<=a.end;++j){
            for(int y=lane-width;y<=lane+width;y++){
                bool path=y==lane;
                s.tile(j,y,path?5:a.tint,path?4:0,top);
            }
            if(j==a.end&&k<6){
                s.rim(j,lane,6,top);
                s.glow(j,lane,6,top+7,.88f);
                if(jump.grounded&&x>=j-.58f&&x<=j+.58f)s.spark(j,lane,2,top+39);
                if(k==3||k==4)s.actor(j,lane+1,"feather",top+5,1,false,false);
            }
            if(width==2&&(j-a.start)%2==0)
                s.prop(11,j,lane+2,k%2?6:4,top,.64f);
        }
        if(k==0){
            s.prop(4,2.65f,5.75f,4,top,.87f);
            s.prop(8,1.1f,7,7,top,.99f);
            s.prop(0,6,6,10,top,.92f);
            s.prop(5,2,9,11,top,.82f);
        }else if(k==6){
            s.prop(6,46,6,3,top,.91f);
            s.glow(46,8,6,top+12,1.6f);
            s.actor(46,8,"pennant",top+6);
        }else if(width==1){
            s.prop(9,a.start+1,lane-1,8,top,.78f);
        }else{
            s.prop(8,a.end-1,6,k%2?5:7,top,1.03f);
            s.prop(0,a.end,6,10,top,.92f);
            if(k==1)s.prop(5,10,7,11,top,.84f);
        }
        if(k==2||k==4||k==5){
            s.prop(3,a.start,7,6,top,.65f);
            if(k<=base)s.glow(a.start,7,6,top+32,1.15f);
        }
    }

    std::string hint()const{
        if(outcome<0)return "Out of lives. Jump near each gold edge";
        if(outcome>0)return "Safe at the windmill!";
        if(respawn)return "Back to your last lantern";
        if(message&&x<31&&x<land[base].end-1.75f)return "Lantern checkpoint saved";
        if(dash)return "Air dash!";
        if(!jump.grounded)return charged?"Dash in the air for more distance":"Steer into the landing";
        if(x>43)return "Walk to the windmill flag";
        if(x>=29&&x<38)return "Wide gap! Jump, then Dash toward the raft";
        if(x>=38)return "One last Jump to the blue windmill";
        if(x>=21)return "Gold feathers mark long jumps. Use Dash";
        if(x>=15)return "Jump from the gold square to the lift";
        return "Run toward the coins. Jump on gold";
    }

    void paint(Scene& s)const{
        s.board(48,17);
        s.focus(std::min(45.f,x+2.2f),lane,14.8f);
        for(int k=0;k<int(land.size());k++)garden(s,k);
        for(int k=0;k<6;k++)if(!coins[k]){
            float pos=coinX(k);
            int h=coinLift(k)+int(3*std::sin(age*.06f+k));
            s.actor(pos,lane,"coin",h,1,false,false);
            s.spark(pos+.24f,lane,2,h+16);
        }
        for(int k=0;k<8;k++){
            float cx=k*6+2+std::sin(age*.009f+k)*.45f;
            s.actor(cx,k%2?3:12,"cloud",-17+k%3*7,2,k%2,false);
            if(k%2)s.actor(cx+2,3,"balloon",12+int(5*std::sin(age*.018f+k)),1,false,false);
        }
        int altitude=int(jump.height*32);
        int here=island(x);
        if(here>=0)s.actor(x,lane,"shadow",lift(here)+1,1,false,false);
        if(dash)for(int k=1;k<5;k++)
            s.actor(x-k*.28f*face,lane,"trail",altitude+6+k*3,1,false,false);
        bool stride=!jump.grounded||(std::abs(speed)>.02f&&(age/6)%2);
        s.facingActor(x,lane,stride?"walk":"hero",face,0,altitude,1,false);
        s.status("Lives "+std::to_string(life)+"    Coins "+std::to_string(score())+"/6    Isle "+
                 std::to_string(std::max(0,here>=0?here:base)+1)+"/7");
        s.hint(hint());
    }
};
