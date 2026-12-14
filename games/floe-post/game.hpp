struct Game {
    int outcome=0, note=0;

    struct Point {
        int x=0, y=0;
        bool operator==(const Point& p) const {
            return x==p.x && y==p.y;
        }
    };

    struct State {
        Point pos;
        int bag=-1;
        int delivered=0;
        int moves=0;
        bool left=false;
    };

    int stage=0;
    State player{{1,5},-1,0,0,false};
    std::vector<State> history;
    Point origin{1,5};
    int glide=0, duration=0;
    int clock=0, pulse=0, message=0, messageTime=0;
    Point flash{1,5};

    int count() const {
        return stage+1;
    }

    Point start() const {
        if(stage==0) return {1,5};
        if(stage==1) return {1,7};
        return {4,7};
    }

    Point letter(int k) const {
        if(stage==0) return {5,5};
        if(stage==1) return k==0 ? Point{7,2} : Point{6,3};
        if(k==0) return {1,7};
        if(k==1) return {2,2};
        return {5,2};
    }

    Point box(int k) const {
        if(stage==0) return {2,7};
        if(stage==1) return k==0 ? Point{7,5} : Point{3,1};
        if(k==0) return {3,3};
        if(k==1) return {6,7};
        return {3,1};
    }

    std::string colorName(int k) const {
        if(k==0) return "Red";
        if(k==1) return "Gold";
        return "Plum";
    }

    std::string artName(int k,bool post) const {
        std::string key=k==0 ? "red" : (k==1 ? "gold" : "plum");
        return key+(post ? "box" : "mail");
    }

    int ink(int k) const {
        return k==0 ? 9 : (k==1 ? 11 : 15);
    }

    // The outer ring is sea. Interior channels and ridges stop a glide.
    bool sea(Point p) const {
        int x=p.x,y=p.y;
        if(x<1 || x>7 || y<1 || y>7) return true;
        if(stage==0) {
            return (x>=6 && y<=2) || (x==7 && y==3)
                || (x==1 && y==7) || (x==7 && y==7);
        }
        if(stage==1) {
            return (y==4 && (x==4 || x==5))
                || (y==7 && x==7) || (x==1 && y==1);
        }
        return (x==6 && y==2) || (x==4 && y==5)
            || (x==2 && y==6);
    }

    bool rock(Point p) const {
        if(stage==0) {
            return p==Point{6,5} || p==Point{5,1}
                || p==Point{1,2} || p==Point{4,4};
        }
        if(stage==1) {
            return p==Point{1,2} || p==Point{7,3}
                || p==Point{6,7} || p==Point{2,6};
        }
        return p==Point{1,1} || p==Point{2,3}
            || p==Point{5,4} || p==Point{7,5}
            || p==Point{5,7};
    }

    bool clear(Point p) const {
        return !sea(p) && !rock(p);
    }

    Point stop(Point p,int dx,int dy) const {
        for(int j=0;j<8;j++) {
            Point next{p.x+dx,p.y+dy};
            if(!clear(next)) break;
            p=next;
        }
        return p;
    }

    int completed() const {
        int n=0;
        for(int k=0;k<count();k++)
            if(player.delivered & (1<<k)) n++;
        return n;
    }

    void tell(int id,int ticks=100) {
        message=id;
        messageTime=ticks;
    }

    void resetBoard() {
        player=State{start(),-1,0,0,false};
        origin=player.pos;
        history.clear();
        glide=duration=pulse=message=messageTime=0;
    }

    void undo() {
        if(history.empty()) {
            tell(5,65);
            note=2;
            return;
        }
        player=history.back();
        history.pop_back();
        origin=player.pos;
        glide=duration=pulse=0;
        note=6;
        tell(4,50);
    }

    // Mail changes hands only at the resting cell.
    void arrive() {
        glide=0;
        origin=player.pos;
        for(int k=0;k<count();k++) {
            if(player.delivered & (1<<k)) continue;
            if(player.pos==box(k)) {
                if(player.bag==k) {
                    player.delivered|=1<<k;
                    player.bag=-1;
                    pulse=34;
                    flash=player.pos;
                    note=29;
                    tell(2,80);
                    if(completed()==count()) {
                        if(stage==2) {
                            outcome=1;
                            note=26;
                        } else {
                            stage++;
                            resetBoard();
                            tell(7,110);
                            note=29;
                        }
                    }
                    return;
                }
                tell(3,95);
                note=3;
                return;
            }
            if(player.pos==letter(k) && player.bag!=k) {
                if(player.bag<0) {
                    player.bag=k;
                    flash=player.pos;
                    pulse=25;
                    note=14+k*3;
                    tell(1,85);
                } else {
                    tell(6,95);
                    note=3;
                }
                return;
            }
        }
    }

    void move(int dx,int dy) {
        Point to=stop(player.pos,dx,dy);
        if(to==player.pos) {
            tell(8,50);
            note=2;
            return;
        }
        history.push_back(player);
        origin=player.pos;
        player.pos=to;
        player.left=dx-dy<0;
        player.moves++;
        int dist=std::abs(to.x-origin.x)+std::abs(to.y-origin.y);
        duration=7+dist*4;
        glide=duration;
        messageTime=0;
        note=25;
    }

    void step(const Input& i) {
        if(outcome!=0) return;
        clock=(clock+1)%36000;
        if(pulse>0) pulse--;
        if(messageTime>0) messageTime--;

        if(i.b) {
            resetBoard();
            tell(9,65);
            note=28;
            return;
        }
        if(i.a) {
            undo();
            return;
        }
        bool direction=i.dx!=0 || i.dy!=0;
        // A new direction completes the old journey before taking effect.
        if(glide>0) {
            glide--;
            if(glide==0 || direction) arrive();
            if(outcome!=0) return;
        }
        if(direction) move(i.dx,i.dy);
    }

    std::string hintText(bool touch=false) const {
        if(outcome==1) return "Six letters home. The bay is yours!";
        if(messageTime>0) {
            if(message==1) return colorName(player.bag)+" aboard! Stop at its matching post box.";
            if(message==2) return "Stamped! Find the next envelope.";
            if(message==3) return "Wrong post box. Match the stamp to your mail.";
            if(message==4) return "Glide undone. Try another direction.";
            if(message==5) return "No earlier glide on this floe.";
            if(message==6) return "Bag full. Deliver this letter first.";
            if(message==7 && stage==1) return "Two routes! Your satchel holds one letter.";
            if(message==7) return "Three stamps. Use the channels as brakes.";
            if(message==8) return "Blocked. Ice ridges and sea stop your slide.";
            if(message==9) return "Fresh ice. This route has been reset.";
        }
        if(stage==0 && player.moves==0)
            return touch ? "Tap the down-right arrow to slide to the letter." : "Right slides down-right to the red envelope.";
        if(player.bag>=0)
            return "Stop on the "+colorName(player.bag)+" box. Undo reverses a glide.";
        if(stage==0)
            return "Stop on an envelope to collect it.";
        if(stage==1 && player.moves==0)
            return touch ? "Try up-right, then down-right to pick up mail." : "Try Up, then Right. Stop to pick up mail.";
        if(stage==2 && player.moves==0)
            return touch ? "Start up-left for red. Watch the ice gaps." : "Start Left for red. Watch the gaps in the ice.";
        return "Stop on a letter. Undo a glide or reset the floe.";
    }

    void paint(Scene& s) const {
        s.board(9,9);
        for(int y=0;y<9;y++) {
            for(int x=0;x<9;x++) {
                Point p{x,y};
                if(sea(p)) {
                    bool outside=x==0 || x==8 || y==0 || y==8;
                    if(outside && ((x+y<2) || (x+y>14)
                        || (x==0 && y>=7) || (y==0 && x>=7)))
                        continue;
                    s.tile(x,y,13,1,0);
                    if((x==0 && y==4) || (x==8 && y==3))
                        s.actor(x,y,"buoy",2+((clock/30+x)%2),1,false,false);
                    if((x==3 && y==0) || (x==6 && y==8))
                        s.actor(x,y,"drift",1,1,false,false);
                    if(!outside && (clock/20+x+y)%5==0)
                        s.spark(x,y,5,3);
                    continue;
                }
                if(rock(p)) {
                    s.tile(x,y,3,6,5);
                    s.rim(x,y,2,5);
                    s.actor(x,y,"berg",5);
                    continue;
                }
                bool bank=sea({x-1,y}) || sea({x,y-1})
                    || sea({x+1,y}) || sea({x,y+1});
                int tone=bank ? 5 : 4;
                if((x==3 && y==4) || (x==4 && y==3)
                    || (x==5 && y==5)) tone=5;
                s.tile(x,y,tone,6,3);
                if(bank) s.rim(x,y,3,3);
            }
        }

        // Small shoreline markers are outside every playable lane.
        s.actor(0,2,"mast",2,1,false,false);
        s.actor(8,5,"drift",1,1,true,false);

        for(int k=0;k<count();k++) {
            Point m=letter(k),b=box(k);
            bool done=(player.delivered & (1<<k))!=0;
            bool atBox=glide==0 && player.pos==b;
            bool atMail=glide==0 && player.pos==m;
            if(!done && player.bag!=k) {
                s.rim(m.x,m.y,ink(k),4);
                if(!atMail) {
                    int bob=((clock/24+k)%2);
                    s.actor(m.x,m.y,artName(k,false),7+bob);
                    if(player.bag<0 && (clock/12+k)%4==0)
                        s.spark(m.x,m.y,7,19);
                }
            }
            s.rim(b.x,b.y,done ? 13 : ink(k),4);
            if(!atBox) {
                s.actor(b.x,b.y,done ? "receipt" : artName(k,true),4);
            }
            if(!done && player.bag==k) {
                s.spark(b.x,b.y,11,25);
                if((clock/12)%2==0) s.spark(b.x+0.22f,b.y,7,22);
            }
        }

        float px=float(player.pos.x),py=float(player.pos.y);
        int rise=0;
        if(glide>0) {
            float t=1.0f-float(glide)/float(duration);
            float q=t*(2.0f-t);
            px=float(origin.x)+(player.pos.x-origin.x)*q;
            py=float(origin.y)+(player.pos.y-origin.y)*q;
            float back=std::max(0.0f,q-0.16f);
            float wx=float(origin.x)+(player.pos.x-origin.x)*back;
            float wy=float(origin.y)+(player.pos.y-origin.y)*back;
            s.actor(wx,wy,"wake",4,1,false,false);
            rise=1;
        } else {
            s.rim(player.pos.x,player.pos.y,7,4);
        }
        if(pulse>0) {
            s.spark(flash.x-0.25f,flash.y,11,15+(34-pulse)/2);
            s.spark(flash.x+0.25f,flash.y,7,12+(34-pulse)/2);
        }
        bool stride=glide>0 && ((duration-glide)/5)%3!=2;
        s.actor(px,py,stride ? "walk" : "hero",4+rise,1,player.left,true);
        if(player.bag>=0) {
            s.spark(px,py,ink(player.bag),30+rise);
        }

        std::string title="Floe "+std::to_string(stage+1)+"/3";
        title+="  Post "+std::to_string(completed())+"/"+std::to_string(count());
        title+="  Bag ";
        title+=player.bag<0 ? "Empty" : colorName(player.bag);
        s.status(title);
        s.hint(hintText(),hintText(true));
    }
};
