// Every movement or Wait resolves the currently painted rose cells.
// No world time elapses while the player thinks or turns the camera.
struct Game {
    static constexpr int W=29, H=13;
    struct Cell {int x,y;};
    static constexpr Cell stars[]={{7,4},{13,8},{23,3}};
    static constexpr Cell rocks[]={{5,5},{2,4},{6,8},{11,4},{12,7},{15,8},{20,3},{22,5},{25,7}};
    static constexpr Cell boat{26,6};
    int outcome=0, note=0, x=3, y=7, fx=1, fy=0;
    int turn=0, anim=0, lives=3, collected=0, cloak=0, mercy=0;
    int repeat=0, sparkle=0, feedback=0;
    float px=3, py=7;
    bool charged=true;
    std::string message;

    bool bridge(int i) const {return i==9||i==18;}
    bool roof(int i,int j) const {
        if(i<1||i>26||j<2||j>9)return false;
        return !bridge(i)||j==6;
    }
    bool stone(int i,int j) const {
        for(auto r:rocks)if(r.x==i&&r.y==j)return true;
        return false;
    }
    bool closed(int i)const{return bridge(i)&&collected<i/9;}
    bool blocked(int i,int j)const{return !roof(i,j)||stone(i,j)||closed(i);}
    int lift(int i)const{return bridge(i)?4:2;}

    // The oracle array is a shared, side-effect-free snapshot. Collision
    // and rendering see the very same ray, including gaps behind stones.
    struct Oracle {
        std::array<bool,W*H> marked{};
        std::array<Cell,4> owls{};
        bool lit(int i,int j) const {return marked[j*W+i];}
    };
    Oracle forecast()const{
        Oracle view;
        using iso::strategy::shuttle;
        view.owls[0]={shuttle(turn,4,7),1};
        view.owls[1]={18,shuttle(turn,3,8)};
        view.owls[2]={shuttle(turn,20,25,1),1};
        view.owls[3]={27,shuttle(turn,3,8,1)};
        for(int k=0;k<4;k++){
            auto bird=view.owls[k];
            iso::strategy::ray(bird.x,bird.y,k%2?-1:0,k%2?0:1,8,
                [&](int i,int j){return !roof(i,j)||stone(i,j);},
                [&](int i,int j){view.marked[j*W+i]=true;});
        }
        return view;
    }
    void say(const std::string& text){feedback=110;message=text;}
    void action(int dx,int dy){
        int nx=x+dx,ny=y+dy;
        if(dx||dy){fx=dx;fy=dy;}
        if(blocked(nx,ny)){
            if(closed(nx))say("Free the gold star to unlock this bridge");
            return;
        }
        x=nx;y=ny;
        bool caught=forecast().lit(x,y)&&!cloak&&!mercy;
        ++turn;
        if(cloak>0)--cloak;
        if(mercy>0)--mercy;
        note=(dx||dy)?25:4;
        if(caught){
            note=27;mercy=2;
            if(--lives==0){outcome=-1;return;}
            say("Moonlight! Two steps of grace");
        }
        if(collected<3&&x==stars[collected].x&&y==stars[collected].y){
            collected++;charged=true;sparkle=30;note=12+collected*3;
            say(collected==3?"Skiff ready! Follow the gold crescent":"Star freed! Cross the lit bridge");
        }
        if(x==boat.x&&y==boat.y){
            if(collected==3){outcome=1;note=26;}
            else say("Rescue the last star to sail home");
        }
    }
    void step(const Input& i){
        if(outcome)return;
        ++anim;
        if(feedback>0)--feedback;
        if(sparkle>0)--sparkle;
        if(i.a){
            if(charged&&!cloak){charged=false;cloak=4;note=10;feedback=0;}
            else say(cloak?"Cloak already active":"Find a gold star to recharge Cloak");
        }
        if(i.b){action(0,0);repeat=18;}
        else if(i.dx||i.dy){action(i.dx,i.dy);repeat=18;}
        else if(i.hx||i.hy){
            if(--repeat<=0){action(i.hx,i.hy);repeat=12;}
        }else repeat=0;
        px+=std::clamp(x-px,-.125f,.125f);
        py+=std::clamp(y-py,-.125f,.125f);
        if(outcome>0){px=x;py=y;}
    }
    std::string hint()const{
        if(outcome<0)return "Caught in moonlight. Cloak shields four turns";
        if(outcome>0)return "Three stars shine again above the sleeping city";
        if(feedback)return message;
        if(cloak)return "Cloak covers "+std::to_string(cloak)+" more moves or waits";
        if(!turn)return "Rose tiles catch you. Cloak to cross safely";
        if(collected==3)return "Board the gold crescent to fly home";
        if(collected>0&&x<collected*9+1)return "Take the glowing bridge to the next garden";
        if(x>=19)return "Two owls! Use Wait behind a moonstone";
        if(x>=10)return "Slip between rose rows to the gold star";
        return "Walk to the star. Wait shifts the moonlight";
    }
    void gardens(Scene& s)const{
        // A tree-lined cornice silhouettes the stepped skyline.
        for(int i=1;i<=26;i++){
            if(bridge(i)){
                for(int j:{5,7}){
                    s.tile(i,j,1,2,0);
                    s.prop(3,i,j,closed(i)?7:10,0,.9f);
                }
                continue;
            }
            s.tile(i,1,12,1,-8);
            s.tile(i,10,12,1,-8);
            s.tile(i,0,1,7,4);
            if(i%4==1)s.prop(0,i,0,12,4,1.3f);
            else if(i%4==2)s.prop(9,i,0,15,4,.9f);
            else s.prop(5,i,0,3,4);
            if(i%3==1){
                s.tile(i,11,2,2,0);
                s.prop(9,i,11,13,0,.75f);
            }
        }
        for(int j=2;j<=9;j++){
            s.tile(0,j,1,2,2);
            s.prop(j%3?5:0,0,j,j%3?3:12,2,1.f,1);
            s.tile(27,j,12,1,-8);
        }
        for(int i:{2,7,12,16,21,25}){
            s.prop(4,i,-1.45f,2,2,1.05f);
            s.prop(10,i,11,1,-12,.8f);
        }
        for(int i:{9,18}){
            if(closed(i))s.prop(5,i,6,6,4,1,1);
            else {s.rim(i,6,10,4);s.glow(i,6,11,14,1.4f);}
        }
    }
    void paint(Scene& s)const{
        s.board(W,H);
        s.focus(px,py,15.5f);
        auto view=forecast();
        for(int j=2;j<=9;j++)for(int i=1;i<=26;i++){
            if(!roof(i,j))continue;
            bool rose=view.lit(i,j);
            bool border=j==2||j==9||i%9==1||i%9==8;
            int tint=rose?6:bridge(i)?9:j==6?3:border?1:2;
            s.tile(i,j,tint,bridge(i)?5:border?7:2,lift(i));
            if(rose)s.rim(i,j,7,lift(i));
        }
        gardens(s);
        for(auto r:rocks){
            s.prop(9,r.x,r.y,15,2,1.1f);
            s.glow(r.x,r.y,15,15,1.f);
        }
        for(auto p:view.owls){
            int bob=int(3*std::sin(anim*.07f+p.x));
            s.actor(p.x,p.y,(anim/14)%2?"owl":"wings",15+bob,1,false,false);
            s.spark(p.x,p.y,7,5);
        }
        for(int k=collected;k<3;k++){
            auto p=stars[k];
            s.rim(p.x,p.y,11,2);
            s.actor(p.x,p.y,"star",10+int(3*std::sin(anim*.06f)),1,false,false);
            s.spark(p.x+.34f,p.y,5,30);
            s.glow(p.x,p.y,11,14,1.3f);
        }
        s.actor(boat.x,boat.y,"moon",4);
        s.rim(boat.x,boat.y,10,2);
        bool walk=(px!=x||py!=y)&&(anim/5)%2;
        s.facingActor(px,py,walk?"walk":"hero",fx,fy,lift(int(std::round(px))));
        if(cloak||mercy){
            int c=cloak?14:8;
            s.rim(x,y,c,lift(x));
            for(int k:{-1,1})s.spark(px+k*.44f,py,c,25+k*int(8*std::sin(anim*.09f)));
        }
        if(sparkle)for(int k:{-1,1})s.spark(px+k*.42f,py,10,62-sparkle);
        std::string state=cloak?std::to_string(cloak):charged?"ready":"-";
        s.status("Stars "+std::to_string(collected)+"/3  Life "+std::to_string(lives)+"  Cloak "+state);
        s.hint(hint());
    }
};
