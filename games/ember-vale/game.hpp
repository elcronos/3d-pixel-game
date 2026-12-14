// Ember Vale. An expanding spell catches every spirit in the circle.
struct Game {
    using Vitality = iso::adventure::Vitality;
    struct Spirit {
        float cx, cy, x = 0, y = 0;
        int hp, period, clock;
        float targetX = 0, targetY = 0;
        int flash = 0;
        Spirit(float a, float b, int life, int interval, int first)
            : cx(a), cy(b), x(a), y(b), hp(life), period(interval), clock(first) {}
    };
    std::array<Spirit,6> foes{{
        {5,5.5f,4,124,108}, {7.6f,8.5f,4,124,155},
        {15.3f,7,8,116,95}, {18,5.2f,8,121,140}, {18,8.8f,8,134,185},
        {29,7,45,76,88}
    }};
    int outcome=0, note=0, time=0, power=1, stage=0;
    int veil=0, recharge=0, pulse=0, hurt=0, hits=0, finish=0;
    bool choosing=false, moving=false, ready=false;
    float x=3, y=7, facingX=1, facingY=0, castX=0, castY=0;
    Vitality life{{5,5}};
    iso::adventure::Progress rank{1,0,2,1};

    static bool channel(int col) { return (col>=10 && col<=12) || (col>=21 && col<=23); }
    static bool arch(int col) { return col==11 || col==22; }
    bool allowed(float a,float b) const {
        int col=int(a+.5f);
        if (a<1.7f || a>31.3f || b<3.7f || b>10.3f) return false;
        if (a>9.55f+stage*11) return false;
        if (channel(col) && std::abs(b-7)>(arch(col)?.65f:1.2f)) return false;
        return true;
    }
    static float distance(float a,float b,float c,float d) {return std::hypot(a-c,b-d);}
    static int ground(int col) { return channel(col)?2:0; }
    int first() const { return stage==0 ? 0 : stage==1 ? 2 : 5; }
    int past() const { return stage==0 ? 2 : stage==1 ? 5 : 6; }
    int period() const {return 30-2*stage;}
    bool threatened(const Spirit& e,bool boss) const {
        float dx=std::abs(e.targetX-x),dy=std::abs(e.targetY-y);
        return distance(x,y,e.targetX,e.targetY)<1.23f ||
               (boss && std::max(dx,dy)<3.2f && std::min(dx,dy)<.55f);
    }
    void step(const Input& in) {
        if(outcome)return;
        ++time;
        if(finish){ if(--finish==0)outcome=1; return; }
        if(choosing){
            if(!in.holdA&&!in.holdB)ready=true;
            if(!ready||(!in.a&&!in.b))return;
            if(in.a)++power; else life.health.capacity+=2;
            life.health.gain(life.health.capacity);
            choosing=false; ++stage; note=19;
            return;
        }
        life.tick();
        if(veil)--veil;
        if(hurt)--hurt;
        if(recharge)--recharge;
        if(pulse)--pulse;
        moving=in.moveX!=0 || in.moveY!=0;
        if(moving){
            facingX=in.moveX;facingY=in.moveY;
            float a=x+facingX/15, b=y+facingY/15;
            if(allowed(a,y))x=a;
            if(allowed(x,b))y=b;
            if(time%15==0)note=25;
        }
        if(in.b && !recharge){veil=63;recharge=185;note=29;}
        if(in.holdA && pulse==0){
            pulse=period();castX=x;castY=y;note=28;hits=0;
        }
        bool cleared=true;
        for(int k=first();k<past();++k){
            auto& e=foes[k];
            if(!e.hp)continue;
            bool boss=k==5;
            e.x=e.cx+.48f*std::sin(.024f*time+k);
            e.y=e.cy+(boss?1.5f:.51f)*std::cos(.034f*time+k);
            if(e.flash)--e.flash;
            if(pulse && !(hits&(1<<k)) && distance(e.x,e.y,castX,castY)<=radius()){
                hits|=1<<k;e.hp=std::max(0,e.hp-power);e.flash=9;note=9+k;
                if(!e.hp){
                    if(!boss)rank.earn(1);
                    note=18; continue;
                }
            }
            cleared=false;
            if(distance(e.x,e.y,x,y)>6.1f && e.clock>46)continue;
            if(--e.clock==46){e.targetX=x;e.targetY=y;note=3;}
            if(e.clock==0){
                if(!veil && threatened(e,boss) && life.hit(1,65)){
                    hurt=28;note=1;
                    if(life.health.empty()){outcome=-1;return;}
                }
                e.clock=e.period;
            }
        }
        if(cleared){
            moving=false;veil=pulse=recharge=hurt=0;note=22;
            if(stage==2) finish=84; else {choosing=true;ready=false;}
        }
    }
    float radius() const { return std::min(3.2f,.27f*(period()-pulse+1)); }
    void circle(Scene& s,float a,float b,float r,int color,int h) const {
        for(int j=0;j<24;++j){
            float t=.2617994f*j;
            s.spark(a+r*std::cos(t),b+r*std::sin(t),color,h);
        }
    }
    void terrain(Scene& s) const {
        for(int i=0;i<34;++i)for(int j=0;j<15;++j){
            bool bridge=channel(i)&&std::abs(j-7)<=1;
            bool water=j<2 || j>12 || (channel(i)&&!bridge);
            bool path=std::abs(j-7)<=1;
            if(water){s.tile(i,j,10,1,-7);continue;}
            s.tile(i,j,bridge?11:path?12:j<4||j>10?14:13,bridge?5:path?7:0,ground(i));
            if(arch(i)&&j==7){
                s.prop(7,i,j,12,2,1,1);
                int gate=i==11?1:2;
                if(stage<gate && !choosing){
                    s.prop(9,i,j,3,2,.94f);
                }else s.actor(i,j,"mark",18,1,false,false);
            }
            if(bridge)continue;
            if(j==2 && i%2==0)s.prop(0,i,j,(i%4)?7:14,0,1.2f);
            if(j==3 && i%3==2)s.prop(8,i,j,i%2?3:2,0,1.2f);
            if(j==11&&i%5==1)s.prop(9,i,j,8,0,.75f);
            if(j==12&&i%4==0)s.prop(8,i,j,3,0,.72f);
            if((j==3||j==11)&&i%11==4){
                s.prop(3,i,j,5);s.glow(i,j,5,38,1.2f);
            }
            if(i==0 || i==33){
                if(j%2)s.prop(0,i,j,14,0,1.2f);
                else s.prop(8,i,j,2,0,.95f);
            }
            if((i==1||i==32)&&j%4==1)s.prop(10,i,j,11,0,1.35f);
            if((i==1||i==32)&&j%4==3)s.prop(9,i,j,8,0,.92f);
            if((j==11||j==3)&&i%4==3)s.prop(11,i,j,15);
        }
    }
    void paint(Scene& s) const {
        s.board(34,15);s.focus(x,y,13.7f);terrain(s);
        for(int j=0;j<7;++j){
            float a=std::fmod(time*.022f+j*1.9f,14.f)-7.f;
            s.actor(x+a,2.f+j*1.58f,"petal",29+int(19*std::sin(time*.04f+j)),1,false,false);
        }
        for(int k=0;k<6;++k){
            const Spirit& e=foes[k];
            if(!e.hp)continue;
            bool boss=k==5;
            int bob=8+int(3*std::sin(.06f*time+k));
            s.actor(e.x,e.y,boss?"king":"wisp",bob,boss?2:1);
            int count=boss?(e.hp+4)/5:e.hp;
            for(int p=0;p<count;++p)s.spark(e.x+.19f*(p-.5f*(count-1)),e.y,5,bob+(boss?54:23));
            if(e.flash)s.actor(e.x,e.y,"spark",bob+7,2,false,false);
            if(e.clock<=46){
                int tint=e.clock<14?3:15;
                circle(s,e.targetX,e.targetY,1.23f,tint,4);
                if(boss)for(int j=-6;j<=6;++j){
                    s.spark(e.targetX+j*.5f,e.targetY,tint,6);
                    s.spark(e.targetX,e.targetY+j*.5f,tint,6);
                }
                s.actor(e.targetX,e.targetY,"curse",e.clock/2+5,1,false,false);
            }
        }
        if(pulse && radius()<3.2f){
            circle(s,castX,castY,radius(),5,7);
            s.glow(castX,castY,5,10,2.f);
        }
        if(veil)circle(s,x,y,.8f,9,16);
        if(hurt)s.actor(x,y,"heart",44,1,false,false);
        s.facingActor(x,y,moving&&(time/6)%2?"walk":"hero",facingX,facingY,ground(int(x+.5f)));
        if(choosing||finish)circle(s,x,y,1.3f,9,19+int(std::sin(time*.045f)*16.f));
        std::string shield=recharge?std::to_string((recharge + 59)/60)+"s":"OK";
        s.status("Lv "+std::to_string(rank.level)+"   HP "+std::to_string(life.health.value)+
                 "/"+std::to_string(life.health.capacity)+"   Veil "+shield+"   "+std::to_string(stage+1)+"/3");
        if(outcome<0)s.hint("Cursed! Dodge pink circles or use Veil");
        else if(finish||outcome>0)s.hint("The blossom shrines shine again!");
        else if(choosing)s.hint("Level up! Tap Pulse +1 power or Veil +2 HP");
        else if(x<stage*11+1)s.hint("Cross the bridge to the next shrine");
        else if(stage==2)s.hint("Dodge the pink cross or block with Veil");
        else s.hint("Hold Pulse near spirits. Dodge pink or use Veil");
    }
};
