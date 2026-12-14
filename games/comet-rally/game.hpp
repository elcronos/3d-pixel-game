// Comet Rally. A three-leg skyway sprint against a moving ghost.
struct Game {
    int outcome=0,note=0,stage=0,time=0;
    int turbo=0,limp=0,bank=1,transition=0,flash=0;
    bool racing=false;
    float row=11,progress=0,rival=0;
    iso::motion::Drive bike;
    std::array<bool,3> charged{};
    std::array<bool,4> crashed{};
    static constexpr float leg=36;
    static constexpr int road[3][7]={
        {11,11,8,8,12,14,11},
        {11,14,14,10,7,8,11},
        {11,8,11,14,11,8,11}
    };
    static constexpr int pads[3]={5,17,29};
    static constexpr int drums[4]={9,14,22,32};

    float center(float d)const{
        d=std::clamp(d,0.f,leg);
        int n=std::min(5,int(d/6.f));
        float t=d/6.f-n;
        return road[stage][n]+(road[stage][n+1]-road[stage][n])*t;
    }
    int lane(float d)const{return int(std::round(center(d)));}
    float barrel(int j)const{
        return lane(drums[j])+((stage+j)%2?1.45f:-1.45f);
    }
    float lead()const{return stage*leg+progress-rival;}
    bool rough()const{return std::abs(row-lane(progress))>2.5f;}

    void step(const Input& i){
        if(outcome)return;
        ++time;
        if(!racing){
            if(!i.a&&!i.b&&!i.hy)return;
            racing=true;
        }
        if(transition){
            if(!--transition){
                ++stage;
                progress=0;row=11;
                bike.lateral=0;
                charged.fill(false);crashed.fill(false);
                bank=std::max(1,bank);
                note=13+stage;
            }
            return;
        }
        if(turbo)--turbo;
        if(limp)--limp;
        if(flash)--flash;
        if(i.a && !turbo && bank && !limp){
            --bank;
            turbo=78;
            note=28;
        }

        // Steering has inertia. Brake steadies the bike on a tight corner.
        float target=limp?.015f:rough()?.028f:i.holdB?.042f:turbo?.104f:.064f;
        float steer=i.moveY;
        if(i.holdB&&std::abs(steer)<.1f)steer=std::clamp(center(progress+1.5f)-row,-1.f,1.f);
        bike.tick(steer,target,.0021f,i.holdB?.022f:.008f,.083f);
        progress=std::min(leg,progress+bike.speed);
        row=std::clamp(row+bike.lateral,4.f,18.f);
        rival+=.058f+.001f*stage;

        for(int k=0;k<3;k++){
            if(!charged[k]&&std::abs(progress-pads[k])<.50f && std::abs(row-lane(pads[k]))<1.05f){
                charged[k]=true;
                bank=std::min(3,bank+1);
                flash=20;
                note=18;
            }
        }
        for(int j=0;j<4;j++){
            if(!crashed[j]&&iso::motion::near({progress,row},{float(drums[j]),barrel(j)},.62f)){
                crashed[j]=true;
                turbo=0;
                limp=52;
                note=3;
            }
        }
        if(progress>=leg){
            if(stage==2)outcome=1;
            else {transition=55;note=21;}
        }
        if(rival>=3*leg&&lead()<0)outcome=-1;
    }

    void scenery(Scene& s)const{
        for(int x=0;x<45;++x){
            int y=lane(x-4);
            for(int j=-7;j<=7;++j){
                if(std::abs(j)<=2){
                    bool checker=x==4||x==40;
                    int color=checker?(j%2?3:0):2;
                    if(j==0&&!checker&&(x%4==1||x%4==2))color=15;
                    s.tile(x,y+j,color,3);
                }else{
                    bool curb=std::abs(j)==3;
                    int edge=stage==1?8:stage==2?12:9;
                    s.tile(x,y+j,curb?(x%3?edge:3):1,curb?3:4,curb?0:-2);
                }
            }
            for(int side:{-1,1}){
                int z=y+side*7;
                if(x%4==1){
                    s.prop(9,x,z,stage==1?8:10,-2,1.05f);
                    s.glow(x,z,stage==1?14:10,14,1.6f);
                }else if(x%3==0)s.prop(0,x,z,stage==1?7:11,-2,.84f+.17f*(x%5));
                else s.prop(1,x,z,8,-2,.58f);
                if(x%6==3){
                    s.prop(3,x,y+side*6,5,-2,.74f);
                    s.glow(x,y+side*6,5,25,1.2f);
                }
                if(x==4||x==40){
                    s.prop(10,x,y+side*6,11,-2,.86f);
                    s.actor(x,y+side*6,"flag",34,1,false,false);
                }
            }
        }
        for(int k=0;k<3;++k)if(!charged[k]){
            int x=pads[k]+4,y=lane(pads[k]);
            s.rim(x,y,10);
            s.facingActor(x,y,"boost",1,0,4,1,false);
            s.glow(x,y,10,12,1.2f);
        }
        for(int j=0;j<4;++j)if(!crashed[j])
            s.actor(drums[j]+4,barrel(j),"pad");
        s.actor(11,1,"moon",95,2,false,false);
        for(int j=0;j<16;j++)s.spark(2+2.7f*j,1+(j%2),3,50+(j*17)%50);
    }

    std::string hint()const{
        if(outcome)return outcome>0?"First across the line! Skyway trophy won":"Violet took the cup. Boost on the straights";
        if(!racing)return "Boost to start. Steer across lanes";
        if(transition)return "Split complete! Next skyway ahead";
        if(limp)return "Barrel hit! Steer back to the center";
        if(rough())return "Off track! Hold Brake to rejoin";
        if(flash)return "Charge collected!";
        if(turbo)return "Boost! Follow the silver racing line";
        if(!bank)return "Cross cyan arrows to refill Boost";
        return "Dodge red barrels. Brake helps on bends";
    }
    void paint(Scene& s)const{
        s.board(45,23);
        float x=4+progress;
        s.focus(std::min(43.f,x+2.7f),center(progress+2),16.8f);
        scenery(s);
        float r=rival-leg*stage;
        if(r>=-1&&r<=leg+1)
            s.facingActor(4+r,center(r)-1.65f,"rival",1,0,0);
        if(turbo){
            for(int j=1;j<=4;j++)s.spark(x-.5f-j*.33f,row,6,4+j*2);
            s.facingActor(x-.91f,row,"flame",1,0,4,1,false);
            s.glow(x,row,5,10,1.35f);
        }
        if(limp)s.spark(x,row,4,30+time%8);
        s.facingActor(x,row,turbo||std::abs(bike.lateral)>.03f?"walk":"hero",1,0);
        int gap=int(std::round(lead()*10));
        s.status("Leg "+std::to_string(stage+1)+"/3   "+(gap>=0?"Lead ":"Trail ")+
                 std::to_string(std::abs(gap))+"m   Boost "+std::to_string(bank));
        s.hint(hint());
    }
};
