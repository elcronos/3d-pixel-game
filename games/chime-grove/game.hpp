struct Game {
    enum Phase { Preview, Play, Bloom };

    int outcome=0, note=0;

    // Garden layout. Row index is grid y, column index is grid x.
    // '.' grass, ':' sand path, '~' pond, 'T' blossom tree, 'R' mossy boulder,
    // 'a'..'f' singing flowers, ' ' open air.
    std::array<std::string,9> map{{
        ".T..:...T",
        ".a..:.b..",
        "...~~...R",
        "R..~~:...",
        "..::d::..",
        "....:..c.",
        ".e..:.~~.",
        "T...:f~.T",
        " ...:... "
    }};

    // Flower data indexed by flower id a=0 .. f=5.
    std::array<int,6> flowerX{{1,6,7,4,1,5}};
    std::array<int,6> flowerY{{1,1,5,4,6,7}};
    std::array<int,6> tone{{5,9,11,7,13,3}};

    // Three escalating phrases, each a list of flower ids in chime order.
    std::array<std::vector<int>,3> phrases{{
        std::vector<int>{3,1,2},
        std::vector<int>{4,0,3,5},
        std::vector<int>{2,1,3,0,4}
    }};
    std::array<int,3> budget{{1500,1320,1260}};

    // Conductor state. Facing decides which flower the baton points at.
    int px=4, py=6, fx=0, fy=-1;
    float rx=4.0f, ry=6.0f, rl=4.0f;

    // Song state.
    int phase=Preview, phaseT=0, phrase=0, progress=0;
    int timeLeft=1500, hearts=3, dews=2, tick=0;

    // Input memory for edge detection and gentle repeat.
    int lastDx=0, lastDy=0, holdT=0;

    // Feedback timers.
    int sourT=0, bumpT=0, waveT=0;
    std::array<int,6> bounce{};

    // ---------- map queries ----------
    char at(int x,int y) const {
        if (x<0 || y<0 || x>=9 || y>=9) return ' ';
        return map[y][x];
    }
    bool walkable(int x,int y) const {
        char c=at(x,y);
        return c=='.' || c==':';
    }
    int flowerAt(int x,int y) const {
        char c=at(x,y);
        return (c>='a' && c<='f') ? c-'a' : -1;
    }
    // Terraces rise toward the back of the valley.
    int liftAt(int x,int y) const {
        int s=x+y;
        int base = s<=5 ? 8 : (s<=10 ? 4 : 0);
        if (at(x,y)=='~') base=std::max(0,base-2);
        return base;
    }
    const std::vector<int>& song() const { return phrases[phrase]; }
    int songSize() const { return (int)song().size(); }
    int previewLen() const { return songSize()*30+24; }
    int previewIndex() const {
        if (phase!=Preview || phaseT<12) return -1;
        int k=(phaseT-12)/30;
        return k<songSize() ? k : -1;
    }

    // ---------- simulation ----------
    void step(const Input& i) {
        tick++;
        tickTimers();
        if (outcome!=0) return;
        handleMove(i);
        glide();
        if (phase==Preview) runPreview(i);
        else if (phase==Play) runPlay(i);
        else runBloom();
    }

    void tickTimers() {
        for (int& b : bounce) if (b>0) b--;
        if (sourT>0) sourT--;
        if (bumpT>0) bumpT--;
        if (waveT>0) waveT--;
    }

    void handleMove(const Input& i) {
        int mx=0, my=0;
        bool fresh=(i.dx!=0 || i.dy!=0) && (i.dx!=lastDx || i.dy!=lastDy);
        lastDx=i.dx;
        lastDy=i.dy;
        if (fresh) {
            mx=i.dx; my=i.dy; holdT=0;
        } else if (i.hx!=0 || i.hy!=0) {
            holdT++;
            if (holdT>=18 && (holdT-18)%8==0) {
                mx=i.hx;
                my=(i.hx!=0) ? 0 : i.hy;
            }
        } else {
            holdT=0;
        }
        if (mx!=0 && my!=0) my=0;
        if (mx!=0 || my!=0) tryMove(mx,my);
    }

    // Turn toward the direction, then step if the cell is open.
    void tryMove(int mx,int my) {
        fx=mx; fy=my;
        int nx=px+mx, ny=py+my;
        if (walkable(nx,ny)) {
            px=nx; py=ny;
            if (note==0) note=25;
        } else {
            bumpT=8;
        }
    }

    void glide() {
        rx+=(px-rx)*0.35f;
        ry+=(py-ry)*0.35f;
        rl+=(liftAt(px,py)-rl)*0.35f;
        if (std::fabs(px-rx)<0.02f) rx=(float)px;
        if (std::fabs(py-ry)<0.02f) ry=(float)py;
    }

    // Flowers sing the phrase one beat at a time. A starts early.
    void runPreview(const Input& i) {
        phaseT++;
        int k=previewIndex();
        if (k>=0 && phaseT==12+k*30) {
            int f=song()[k];
            note=tone[f];
            bounce[f]=16;
        }
        if (i.a) {
            phase=Play;
            chime();
            return;
        }
        if (phaseT>=previewLen()) phase=Play;
    }

    void runPlay(const Input& i) {
        if (i.a) chime();
        else if (i.b) echo();
        if (outcome!=0 || phase!=Play) return;
        timeLeft--;
        if (timeLeft<=0) fade();
    }

    void runBloom() {
        phaseT++;
        if (phaseT>=48) {
            phrase++;
            progress=0;
            timeLeft=budget[phrase];
            beginPreview();
        }
    }

    void beginPreview() { phase=Preview; phaseT=0; }

    // Baton points at the faced flower, or the only neighbouring flower.
    int facedFlower() const {
        int f=flowerAt(px+fx,py+fy);
        if (f>=0) return f;
        int found=-1, count=0;
        const int ox[4]={1,-1,0,0};
        const int oy[4]={0,0,1,-1};
        for (int d=0; d<4; d++) {
            int g=flowerAt(px+ox[d],py+oy[d]);
            if (g>=0) { found=g; count++; }
        }
        return count==1 ? found : -1;
    }

    void chime() {
        waveT=12;
        int f=facedFlower();
        if (f<0) { note=28; return; }
        bounce[f]=20;
        if (f==song()[progress]) {
            note=tone[f];
            progress++;
            if (progress>=songSize()) finishPhrase();
        } else {
            sour();
        }
    }

    void finishPhrase() {
        if (phrase==2) { outcome=1; note=26; return; }
        phase=Bloom;
        phaseT=0;
        note=29;
        dews=std::min(3,dews+1);
    }

    // Wrong flower costs a bloom and replays the phrase.
    void sour() {
        hearts--;
        sourT=40;
        progress=0;
        if (hearts<=0) { outcome=-1; note=27; return; }
        note=28;
        timeLeft=std::max(timeLeft,360);
        beginPreview();
    }

    // The song fades when time runs out.
    void fade() {
        hearts--;
        sourT=40;
        progress=0;
        if (hearts<=0) { outcome=-1; note=27; return; }
        note=28;
        timeLeft=budget[phrase];
        beginPreview();
    }

    // Spend a dewdrop to hear the phrase again and gain time.
    void echo() {
        if (dews<=0) { note=28; return; }
        dews--;
        timeLeft=std::min(budget[phrase],timeLeft+240);
        note=29;
        beginPreview();
    }

    // ---------- drawing ----------
    bool isLit(int f) const {
        if (phase==Bloom || outcome==1) {
            for (int id : song()) if (id==f) return true;
            return false;
        }
        for (int j=0; j<progress && j<songSize(); j++) if (song()[j]==f) return true;
        return false;
    }

    int grassColor(int x,int y) const {
        if (flowerAt(x,y)>=0) return 8;
        if (x==0 || y==0 || x==8 || y==8) return 5;
        return (x+y<=5) ? 7 : 6;
    }

    void paint(Scene& s) const {
        s.board(9,9);
        paintGround(s);
        paintScenery(s);
        paintFlowers(s);
        paintHero(s);
        paintHud(s);
    }

    void paintGround(Scene& s) const {
        for (int y=0; y<9; y++) {
            for (int x=0; x<9; x++) {
                char c=at(x,y);
                if (c==' ') continue;
                int lift=liftAt(x,y);
                if (c=='~') s.tile(x,y,14,1,lift);
                else if (c==':') s.tile(x,y,11,4,lift);
                else s.tile(x,y,grassColor(x,y),0,lift);
            }
        }
    }

    void paintScenery(Scene& s) const {
        for (int y=0; y<9; y++) {
            for (int x=0; x<9; x++) {
                char c=at(x,y);
                if (c=='T') s.actor((float)x,(float)y,"tree",liftAt(x,y));
                if (c=='R') s.actor((float)x,(float)y,"rock",liftAt(x,y));
            }
        }
        int bob=(tick/40)%2;
        s.actor(3.0f,3.0f,"lily",liftAt(3,3)+bob);
        s.actor(7.0f,6.0f,"lily",liftAt(7,6)+1-bob);
        float t=tick*0.012f;
        float mx=4.0f+4.2f*std::cos(t);
        float my=4.0f+4.2f*std::sin(t);
        int flutter=(int)(3.0f*std::sin(tick*0.1f));
        s.actor(mx,my,"moth",30+flutter,1,std::sin(t)>0.0f,false);
    }

    void paintFlowers(Scene& s) const {
        int cue=previewIndex();
        int cueFlower = cue>=0 ? song()[cue] : -1;
        bool tutorial = phase==Play && phrase==0 && outcome==0 && progress<songSize();
        int nextFlower = tutorial ? song()[progress] : -1;
        for (int f=0; f<6; f++) {
            int x=flowerX[f], y=flowerY[f];
            int base=liftAt(x,y);
            int b=bounce[f];
            int hop = b>10 ? (20-b)/2 : b/2;
            bool lit=isLit(f);
            bool singing = lit || f==cueFlower || b>0;
            bool droop = phase==Play && timeLeft<300 && !lit;
            int lift=base+hop-(droop ? 1 : 0);
            if (lit) s.rim(x,y,13,base);
            if (f==cueFlower) s.rim(x,y,15,base);
            if (f==nextFlower && (tick/15)%2==0) {
                s.rim(x,y,12,base);
                s.spark(x,y,15,base+20);
            }
            s.actor((float)x,(float)y,singing ? "bloom" : "flower",lift);
            if (lit && tick%30<12) s.spark((float)x,(float)y,13,lift+18);
            if (f==cueFlower) {
                s.spark(x-.35f,y+.35f,15,lift+17);
                s.spark(x+.35f,y-.35f,15,lift+17);
                s.spark((float)x,(float)y,13,lift+24);
            }
            if (b>12) s.spark((float)x,(float)y,4,lift+14);
        }
    }

    void paintHero(Scene& s) const {
        bool moving=std::fabs(rx-px)+std::fabs(ry-py)>0.08f;
        const char* name = (moving && (tick/4)%2==0) ? "walk" : "hero";
        bool flip = fx<0 || fy>0;
        int lift=(int)std::lround(rl)+(moving ? 1 : 0)+(waveT>6 ? 1 : 0);
        float shake = sourT>0 ? 0.06f*std::sin(sourT*1.7f) : 0.0f;
        if (waveT>0) s.rim(px,py,15,liftAt(px,py));
        if (phase==Play && outcome==0 && tick%30<5) s.rim(px,py,13,liftAt(px,py));
        s.actor(rx+shake,ry,name,lift,1,flip,true);
        if (waveT>0) s.spark(rx,ry,13,lift+28);
        if (sourT>20) s.spark(rx+shake,ry,3,lift+24);
    }

    void paintHud(Scene& s) const {
        s.status(statusText());
        s.hint(hintText());
    }

    std::string statusText() const {
        if (outcome==1) return "Grove in full song. Bravo!";
        if (outcome==-1) return "The grove fell silent";
        int secs=(timeLeft+59)/60;
        return "Phrase "+std::to_string(phrase+1)+" Note "+std::to_string(progress)+"/"+
               std::to_string(songSize())+" Time "+std::to_string(secs)+" Life "+std::to_string(hearts);
    }

    std::string hintText() const {
        if (outcome==1) return "Every flower sings for the maestro";
        if (outcome==-1) return "Out of blooms. Retry to conduct again";
        if (sourT>0) return "Sour note. Watch the glow again";
        if (phase==Bloom) return "Phrase blooms. Next song coming";
        if (phase==Preview) {
            if (phrase==0) return "Watch the order. Chime beside a flower.";
            return "Watch the order. Chime to begin. Dew "+std::to_string(dews);
        }
        if (phrase==0) return "Face the glowing flower, then Chime";
        if (!dews) return "Out of dew. Finish the phrase from memory.";
        if (timeLeft<300) return "Hurry. Echo replays and adds time";
        return "Echo uses 1 dew. "+std::to_string(dews)+" left. Play from memory.";
    }
};
