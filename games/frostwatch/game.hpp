// Keep the hearth and the keeper alive. All meters count sixtieths.
struct Game {
    using Meter=iso::adventure::Meter;
    struct Cache {int x,y,refill=0,remaining=2;};
    static constexpr int dawn=65*60;
    static constexpr float fireRow=8.25f;
    std::array<Cache,7> stores{{{6,10},{18,10},{12,15},{6,5},{18,5},{3,15},{21,15}}};
    Meter flame{22*60,40*60}, heat{11*60,11*60}, wood{0,3};
    float x=12,y=10,dx=1,dy=0;
    int outcome=0,note=0,time=0,burn=0,notice=0;
    std::string message;
    bool walking=false;

    bool storm() const {return (time>=15*60 && time<23*60)||(time>=42*60 && time<50*60);}
    bool nearFire() const {return std::hypot(x-12,y-fireRow)<2.8f;}
    static bool canal(int a) {return a==8 || a==16;}
    static bool ice(int a,int b){return canal(a) && b!=10 && b!=5 && b!=15;}
    static int lift(int a,int b){return canal(a)?(ice(a,b)?-3:3):0;}
    // The same snowbanks shelter clusters of trees and block movement.
    static bool grove(int a,int b){
        return (b==7 && (a==6||a==10||a==14||a==18))
            || (b==13 && (a==5||a==9||a==15||a==19))
            || (b==12 && (a==3||a==21));
    }
    static bool blocked(float a,float b){
        if(grove(int(a+.5f),int(b+.5f)))return true;
        if(canal(int(a+.5f)))for(int crossing:{5,10,15})
            if(std::abs(std::abs(b-crossing)-.48f)<.08f)return true;
        if(a<2.6f || a>21.4f || b<3.7f || b>15.3f)return true;
        if(std::abs(a-12)<1.5f && std::abs(b-5)<1.5f)return true;
        if(std::abs(a-12)<.58f && std::abs(b-fireRow)<.58f)return true;
        return false;
    }
    static std::string seconds(int ticks){return std::to_string((ticks+59)/60);}
    void say(const char* text,int ticks=92){message=text;notice=ticks;}
    void step(const Input& in){
        if(outcome)return;
        ++time;
        if(burn)--burn;
        if(notice)--notice;
        if(time>dawn){if(time==dawn+120)outcome=1;return;}
        walking=in.moveX || in.moveY;
        if(walking){
            dx=in.moveX;dy=in.moveY;
            if(!blocked(x+dx/15,y))x+=dx/15;
            if(!blocked(x,y+dy/15))y+=dy/15;
            if(time%15==0)note=25;
        }
        for(auto& c:stores){
            if(c.refill>0){if(!--c.refill)c.remaining=2;continue;}
            if(std::hypot(x-c.x,y-c.y)<.84f && wood.value<wood.capacity){
                int n=wood.gain(c.remaining);
                c.remaining-=n;
                if(!c.remaining)c.refill=60*28;
                say(n==2?"+2 wood! Return to fire and tap Feed twice":"+1 wood. Feed near the fire");
                note=13;
            }
        }
        if(in.a){
            if(!nearFire())say("Feed beside the fire in the center");
            else if(flame.value>34*60)say("Hearth is full. Save that log");
            else if(!wood.spend(1))say("Walk to a glowing log pile for wood");
            else {flame.gain(9*60);burn=62;note=17;say("Fire fed. Keep some wood in reserve");}
        }else if(in.b){
            if(heat.value>8*60)say("You are warm. Save your logs");
            else if(!wood.spend(1))say("No wood! Return to the fire");
            else {heat.gain(8*60);note=12;say("Pocket stove! You feel warmer");}
        }
        int cost=storm()?2:1;
        flame.drain(cost);
        if(nearFire())heat.gain(6);
        else heat.drain(cost+(ice(int(x+.5f),int(y+.5f))?1:0));
        if(flame.empty() || heat.empty()){outcome=-1;return;}
        if(time==dawn){note=23;walking=false;}
    }
    std::string hint() const {
        if(flame.empty())return "Fire out! Feed near camp before it goes dark";
        if(heat.empty())return "Too cold! Use Warm or return to camp";
        if(time>=dawn)return "Dawn! The ships found their way home";
        if(heat.value<3*60 && !nearFire())return "Freezing! Tap Warm or return to the fire";
        if(flame.value<6*60 && !wood.empty())return "Fire dying! Tap Feed beside it now";
        if(notice)return message;
        if(storm())return "Squall! Double drain. Stay near the fire";
        if(time>=dawn-9*60 && flame.value>dawn-time)return "Almost dawn. Stay warm by the fire";
        if(nearFire()&&!wood.empty())return "Feed adds 9s. Each feed uses one log";
        if(!wood.empty())return "Return to camp. Warm burns a log on the go";
        return "Walk to bright log piles. Feed at the fire";
    }
    void landscape(Scene& s) const {
        for(int a=0;a<25;++a)for(int b=0;b<19;++b){
            int h=lift(a,b);
            bool path=b==10 || a==12;
            bool border=a<3||a>21||b<4||b>15;
            if(canal(a))s.tile(a,b,ice(a,b)?14:10,ice(a,b)?6:5,h);
            else if(a==12 && b==8)s.tile(a,b,9,2,h);
            else s.tile(a,b,border?3:path?5:4,path?4:0,h);
            if(canal(a))continue;
            int r=(7*a+11*b)%9;
            if(grove(a,b)){
                s.prop(0,a,b,r%2?11:12,0,1.05f+.07f*(r%5),r%4);
                s.prop(1,a+.28f,b+.25f,4,0,.45f);
                s.prop(1,a-.28f,b+.28f,4,0,.36f);
            }
            if(border){
                if(r<4 && (b<4||a<3||a>21||b==18))
                    s.prop(0,a,b,r%2?11:12,h,b==18?.74f:1+r*.15f);
                else if(r==5)s.prop(1,a,b,4,h,.85f);
                else if(r==6)s.prop(9,a,b,13,h,.7f);
            }
        }
        s.prop(4,12,5,8,0,1.12f);
        s.prop(0,11,4,11,0,1.38f);
        // Warm windows, without overlapping the roof geometry.
        for(int a:{11,13})s.glow(a,6,7,33,1.4f);
        // Offset bridge rails stay on the banks beside each timber crossing.
        for(int a:{8,16})for(int b:{5,10,15})for(int d:{-1,1})
            s.prop(5,a,b+.48f*d,10,3,.8f);
        for(int a:{9,15}){
            s.prop(3,a,3,6);
            s.glow(a,3,7,44,1.15f);
        }
    }
    void paint(Scene& s) const {
        s.board(25,19);s.focus(x,y,16.2f);
        landscape(s);
        for(auto c:stores){
            if(c.refill){
                s.rim(c.x,c.y,3);
                if(c.refill<240)s.spark(c.x,c.y,6,10);
                continue;
            }
            s.rim(c.x,c.y,7);
            s.actor(c.x,c.y,"logs");
            s.spark(c.x,c.y,6,23+int(2*std::cos(.07f*time)));
        }
        for(int j=0;j<10;++j){
            float a=.62831853f*j;
            s.prop(1,12+.49f*std::cos(a),fireRow+.49f*std::sin(a),j%2?1:2,0,.38f);
        }
        s.actor(12,fireRow,"fire",6,flame.value>600?2:1,time/8%2,false);
        s.glow(12,fireRow,8,13,burn?2.2f:1.45f);
        for(int j=0;j<8;++j)
            s.spark(12+.35f*std::sin(.062f*time+j),fireRow,7,13+(time+j*13)%52);
        int snow=storm()?72:24;
        for(int j=0;j<snow && time<dawn;++j){
            float sx=std::fmod(j*3.9f+.014f*time+(storm()?time*.029f:0),16.f);
            float sy=std::fmod(j*7.2f,13.f);
            float a=x-8+sx,b=y-6+sy;
            s.actor(a,b,"flurry",80-(time/2+j*13)%80,1,false,false);
        }
        int h=lift(int(x+.5f),int(y+.5f));
        s.facingActor(x,y,walking&&time/6%2?"walk":"hero",dx,dy,h);
        if(heat.value<4*60)s.actor(x,y,"cold",h+39);
        if(time>=dawn){
            s.actor(12,8,"sun",42+(time-dawn)/3,2,false,false);
            s.glow(12,8,6,15,4);
        }
        s.status("Dawn "+seconds(std::max(0,dawn-time))+"  Fire "+seconds(flame.value)+
                 "  Heat "+seconds(heat.value)+"  Wood "+std::to_string(wood.value));
        s.hint(hint());
    }
};
