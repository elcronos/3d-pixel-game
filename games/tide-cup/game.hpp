// Tide Cup. Teams play across X and defend a strip along Y.
struct Game {
    using Vec=iso::motion::Vec;
    static constexpr float left=5, right=17, low=4.5f, high=11.5f;
    int outcome=0,note=0,points=0,foe=0,rally=0;
    int time=0,smash=0,slide=0,recover=0,pause=0,hit=0;
    float otter=8, crab=8, run=0, landing=8;
    Vec ball{left,8},velocity{};
    bool serving=true,pointWon=false,fast=false;

    void launch(float x,float targetY,float speed){
        float dx=x-ball.x;
        velocity={speed*(dx>0?1.f:-1.f),speed*(targetY-ball.y)/std::abs(dx)};
        landing=targetY;
        // A bank shot may hit a rail first. Predict the final intercept.
        float spare=0;
        iso::motion::reflect(landing,spare,low,high);
        fast=speed>.16f;
        hit=12;
        ++rally;
        note=fast?29:7+rally%10;
    }

    void point(bool me){
        pointWon=me;
        if(me)++points;
        else ++foe;
        pause=52;
        note=me?22:4;
        if(points==3)outcome=1;
        if(foe==3)outcome=-1;
    }

    void step(const Input& i){
        if(outcome)return;
        ++time;
        if(pause){
            if(--pause==0){
                serving=true;
                crab=otter=8;
                ball={left,otter};
                velocity={};
                slide=smash=hit=rally=recover=0;
                run=0;
                fast=false;
            }
            return;
        }
        if(hit)--hit;
        if(smash)--smash;
        if(recover)--recover;
        if(i.b && !recover && velocity.x<0){
            slide=24;
            recover=155;
            note=28;
        }
        float before=otter;
        if(slide){
            --slide;
            otter=iso::motion::approach(otter,landing,.18f);
        }else otter=std::clamp(otter+i.moveY*.094f,low,high);
        run=otter-before;
        if(serving){
            ball={left,otter};
            if(i.a){
                serving=false;
                launch(right,otter<8?9.8f:6.2f,.1f);
            }
            return;
        }
        if(i.a && velocity.x<0)smash=45;
        crab=iso::motion::approach(crab,velocity.x>0?landing:8.f,
                                     velocity.x>0?.037f+.004f*foe:.009f);
        ball=ball+velocity;
        if(iso::motion::reflect(ball.y,velocity.y,low,high))note=25;

        if(velocity.x>0 && ball.x>=right-.0002f){
            ball.x=right;
            if(!iso::motion::near(ball,{right,crab},.88f)){point(true);return;}
            // Alternate returns cross-court. Every third volley banks.
            float side=(points+foe+rally/2)%2?-1.f:1.f;
            launch(left,8+side*(rally%6==5?5.1f:2.82f),.10f+.008f*foe);
        }else if(velocity.x<0 && ball.x<=left+.0002f){
            ball.x=left;
            if(!iso::motion::near(ball,{left,otter},1.02f)){point(false);return;}
            // Hitting off center or moving on contact bends the shot.
            float aim=(ball.y-otter)*1.8f+run*15;
            if(smash){
                launch(right,(crab<8?11.42f:4.58f)+aim*.4f,.255f);
                smash=0;
            }else launch(right,8.f+(8.f-ball.y)*.7f+aim,.106f);
        }
    }

    void deck(Scene& s)const{
        for(int y=0;y<17;y++)for(int x=0;x<23;x++){
            bool dock=x>=3&&x<=19&&y>=3&&y<=13;
            if(!dock){
                s.tile(x,y,y<=5?12:9,1,-9);
                continue;
            }
            if(x<5||x>17||y<5||y>11)s.tile(x,y,8,5);
            else if(x==11)s.tile(x,y,6,5);
            else s.tile(x,y,x<11?7:11,3);
            if((x==3||x==19)&&y%3==1){
                s.prop(3,x,y,5,0,.77f);
                s.glow(x,y,5,31,.89f);
            }
        }
        for(int x:{4,18}){
            s.prop(4,x,1,x==4?10:3,-5,.95f);
            s.prop(8,x==4?2:20,4,15,-2,1.25f);
            for(int y:{5,8,11})s.actor(x==4?2:20,y,"shell",3,1,false,false);
        }
        for(int x=5;x<18;x++){
            s.prop(5,x,3,13,0,.9f);
            if(x%3==2)s.prop(11,x,13,3,0,.83f);
        }
        for(int x:{7,11,15}){
            s.prop(3,x,3,5);
            s.actor(x,3,"pennant",51,1,false,false);
        }
        for(int j=0;j<3;j++){
            s.actor(7.4f+j*.72f,3.4f,j<points?"star":"shell",14,1,false,false);
            s.actor(13.2f+j*.72f,3.4f,j<foe?"star":"shell",14,1,false,false);
        }
    }

    void paint(Scene& s)const{
        s.board(23,17);
        s.focus(11,8.5f,20);
        deck(s);
        if(!serving&&!pause&&velocity.x<0)
            s.actor(left+.75f,landing,"spot",1,1,false,false);
        s.actor(left,otter,(slide||smash||((time/6)%2&&run!=0))?"walk":"hero");
        s.actor(right,crab,"crab");
        if(smash)s.glow(left,otter,5,16,1.6f);
        float progress=std::clamp((ball.x-left)/(right-left),0.f,1.f);
        int lift=15+int(4.f*progress*(1.f-progress)*(fast?15:37));
        if(fast&&!pause)
            for(int k=1;k<=4;k++)s.spark(ball.x-k*.32f,ball.y,5,lift+6-k*2);
        // A separate ground contact keeps even a high lob easy to follow.
        float mark=ball.x+(serving?.65f:0.f);
        s.actor(mark,ball.y,"shadow",1,1,false,false);
        s.actor(mark,ball.y,"ball",lift,1,false,false);
        if(!serving)s.glow(ball.x,ball.y,5,8,.86f);
        if(hit){
            s.spark(velocity.x>0?left+.5f:right-.5f,velocity.x>0?otter:crab,6,30+12-hit);
        }
        s.status("Otter   "+std::to_string(points)+"   /   "+std::to_string(foe)+"   Crab    First to 3");
        if(outcome)s.hint(outcome>0?"Tide Cup champion!":"Crab wins. Aim for the landing ring");
        else if(pause)s.hint(pointWon?"Point for Otter!":"Point for Crab. Dive to reach wide shots");
        else if(serving)s.hint("Move along your end. Smash to serve");
        else if(velocity.x>0)s.hint(fast?"Smash!":"Track the ball. Returns are automatic");
        else if(smash)s.hint("Smash ready! Meet the ring");
        else if(ball.x<9.5f)s.hint("Smash now!");
        else s.hint(recover?"Move to the ring. Dive recharging":"Dive to the ring, then Smash near contact");
    }
};
