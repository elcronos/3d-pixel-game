// Gust & Gable
// A grid wind puzzle on a floating autumn orchard. A red panda aviator
// sends gusts along their facing direction to blow light sails onto
// brass wind seals. Three seals open gates and finally restart the mill.
struct Game {
    int outcome = 0, note = 0;

    // ---------------- World layout ----------------
    static constexpr int W = 24;
    static constexpr int H = 20;
    static constexpr int GustRange = 6;

    // Legend
    // ' ' open air      '.' grass        ':' stone path   '=' bridge
    // '~' creek         '^' terrace      'T' pine         'k' fruit tree
    // 'B' boulder       'b' bush         'L' lamp         'F' fence
    // 'p' pillar        'C' cottage      'W' village mill 'g' 'h' wind gates
    // '1' '2' '3' brass seals            'o' sail peg     'd' mill door
    std::vector<std::string> rows = {
        "                        ",
        "  T..WWW.k.:.....p.TT   ",
        " T..LWWW...:....3..BTT  ",
        " T...WWW.b.:........kT  ",
        " T.b..d....:....o..L.T  ",
        " T.........:......b.TT  ",
        " TFFFFFFFFFhFFFFFFFFFT  ",
        " T.k....b..:...2..k.TT  ",
        " ~~~=~~~~~~=~....L..T   ",
        " T......b..:..b...k.TT  ",
        " T.L..o....:....B..bTT  ",
        " Tk........:.....b.kTT  ",
        " TFFFFFFFFFgFFFFFFFFFT  ",
        " T..bT..L..:..1..k^^^T  ",
        " T.CCCk...L:.....^^^^^  ",
        " T.CCC.b...:..o..^^^^^  ",
        " T.CCC.....:.....^^^^^  ",
        "  TFFF.....:......b.T   ",
        "  ~~~~~~~~~=~~~~=~~~~   ",
        "   .b.T.b..:..b...bk    "
    };

    // ---------------- Puzzle state (undoable) ----------------
    struct State {
        int px = 11, py = 17;          // player cell
        int fx = 0, fy = -1;           // facing direction
        std::array<int, 3> sx = {14, 6, 16};
        std::array<int, 3> sy = {15, 10, 4};
        std::array<bool, 3> locked = {false, false, false};
        std::array<bool, 3> lit = {false, false, false};
        int cx = 13, cy = 1;           // wind crate
        int steps = 0;
    };

    State st;
    std::vector<State> history;

    // ---------------- Presentation state ----------------
    float vpx = 11.f, vpy = 17.f;
    std::array<float, 3> vsx = {14.f, 6.f, 16.f};
    std::array<float, 3> vsy = {15.f, 10.f, 4.f};
    float vcx = 13.f, vcy = 1.f;
    int anim = 0, holdT = 0, prevDX = 0, prevDY = 0;
    bool prevA = false, prevB = false;
    int gustT = 0, gustX = 0, gustY = 0, gustDX = 0, gustDY = -1, gustLen = 0;
    int splashT = 0, splashX = 0, splashY = 0;
    int msgT = 0, msgId = 0, winT = 0;

    // ---------------- Fixed puzzle anchors ----------------
    static int homeX(int k) { return k == 0 ? 14 : (k == 1 ? 6 : 16); }
    static int homeY(int k) { return k == 0 ? 15 : (k == 1 ? 10 : 4); }
    static int sealX(int k) { return 14 + k; }
    static int sealY(int k) { return k == 0 ? 13 : (k == 1 ? 7 : 2); }

    static float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }

    // ---------------- Map queries ----------------
    char cell(int x, int y) const {
        if (x < 0 || y < 0 || x >= W || y >= H) return ' ';
        return rows[y][x];
    }

    // Three gentle terraces rise toward the mill in the north.
    static int baseLift(int y) {
        if (y >= 13) return 0;
        if (y == 12) return 3;
        if (y >= 7) return 6;
        if (y == 6) return 9;
        return 12;
    }

    int groundLift(int x, int y) const {
        char c = cell(x, y);
        int b = baseLift(y);
        switch (c) {
            case '~': return b - 8;
            case '=': return b + 4;
            case '^': return 28;
            case ':': case 'g': case 'h': case 'd': case 'W':
            case '1': case '2': case '3': return b + 2;
            default: return b;
        }
    }

    // Smooth ground height for interpolated positions.
    int liftAt(float x, float y) const {
        int x0 = int(std::floor(x)), y0 = int(std::floor(y));
        float tx = x - float(x0), ty = y - float(y0);
        float top = float(groundLift(x0, y0)) * (1.f - tx) + float(groundLift(x0 + 1, y0)) * tx;
        float bot = float(groundLift(x0, y0 + 1)) * (1.f - tx) + float(groundLift(x0 + 1, y0 + 1)) * tx;
        return int(std::lround(top * (1.f - ty) + bot * ty));
    }

    bool gateOpen(char c) const { return (c == 'g' && st.lit[0]) || (c == 'h' && st.lit[1]); }

    // Ground that a sliding object can rest on.
    bool isFloor(char c) const {
        return c == '.' || c == ':' || c == '=' || c == 'd' || c == 'o' ||
               c == '1' || c == '2' || c == '3' || gateOpen(c);
    }

    int objectAt(int x, int y) const {
        for (int k = 0; k < 3; ++k)
            if (st.sx[k] == x && st.sy[k] == y) return k;
        if (st.cx == x && st.cy == y) return 3;
        return -1;
    }

    bool walkable(int x, int y) const {
        char c = cell(x, y);
        return isFloor(c) && c != 'o' && objectAt(x, y) < 0;
    }

    bool windPasses(int x, int y) const {
        char c = cell(x, y);
        return isFloor(c) || c == '~' || c == ' ';
    }

    bool allLit() const { return st.lit[0] && st.lit[1] && st.lit[2]; }
    int litCount() const { return int(st.lit[0]) + int(st.lit[1]) + int(st.lit[2]); }
    void say(int id, int t) { msgId = id; msgT = t; }

    // ---------------- Actions ----------------
    void tryMove(int dx, int dy) {
        State before = st;
        st.fx = dx;
        st.fy = dy;
        int nx = st.px + dx, ny = st.py + dy;
        if (!walkable(nx, ny)) return;      // blocked moves only turn
        history.push_back(before);
        st.px = nx;
        st.py = ny;
        ++st.steps;
        note = 25;
        if (cell(nx, ny) == 'd') {
            if (allLit()) { winT = 1; note = 26; }
            else say(8, 120);
        }
    }

    // Slide object o along the facing direction until something stops it.
    bool slide(int o) {
        bool sail = o < 3;
        if (sail && st.locked[o]) { say(4, 90); return false; }
        int x = sail ? st.sx[o] : st.cx;
        int y = sail ? st.sy[o] : st.cy;
        const int ox = x, oy = y;
        bool swept = false;
        for (int n = 0; n < W + H; ++n) {
            int nx = x + st.fx, ny = y + st.fy;
            char c = cell(nx, ny);
            if (sail && (c == ' ' || c == '~')) { swept = true; splashX = nx; splashY = ny; break; }
            if (!isFloor(c) || (!sail && c == 'o')) break;
            if ((nx == st.px && ny == st.py) || objectAt(nx, ny) >= 0) break;
            x = nx;
            y = ny;
        }
        if (swept) {
            // Water or open air carries a sail back to its peg.
            int there = objectAt(homeX(o), homeY(o));
            if (there < 0 || there == o) { x = homeX(o); y = homeY(o); }
            else swept = false;
        }
        if (x == ox && y == oy && !swept) { say(7, 90); return false; }

        history.push_back(st);
        if (sail) { st.sx[o] = x; st.sy[o] = y; }
        else { st.cx = x; st.cy = y; }
        note = 28;

        if (swept) {
            vsx[o] = float(x);
            vsy[o] = float(y);
            splashT = 45;
            note = 27;
            say(cell(splashX, splashY) == '~' ? 1 : 2, 160);
            return true;
        }
        if (sail) {
            char c = cell(x, y);
            if (c >= '1' && c <= '3') {
                int k = c - '1';
                st.locked[o] = true;
                st.lit[k] = true;
                note = 14 + 3 * k;          // rising pentatonic per seal
                say(allLit() ? 9 : 6, 200);
            }
        }
        return true;
    }

    void gust() {
        gustT = 26;
        gustX = st.px; gustY = st.py;
        gustDX = st.fx; gustDY = st.fy;
        gustLen = 0;
        note = 28;
        int x = st.px, y = st.py;
        for (int d = 1; d <= GustRange; ++d) {
            x += st.fx;
            y += st.fy;
            int o = objectAt(x, y);
            if (o >= 0) { gustLen = d; slide(o); return; }
            if (!windPasses(x, y)) break;
            gustLen = d;
        }
        say(3, 100);
    }

    void undo() {
        if (history.empty()) { say(5, 80); return; }
        st = history.back();
        history.pop_back();
        note = 5;
        msgT = gustT = splashT = 0;
    }

    // ---------------- Animation ----------------
    static float approach(float v, float t) {
        float d = t - v;
        if (std::fabs(d) < 0.02f) return t;
        float m = clampf(d * 0.28f, -0.5f, 0.5f);
        if (std::fabs(m) < 0.06f) m = d > 0.f ? std::min(0.06f, d) : std::max(-0.06f, d);
        return v + m;
    }

    void ease() {
        vpx = approach(vpx, float(st.px));
        vpy = approach(vpy, float(st.py));
        for (int k = 0; k < 3; ++k) {
            vsx[k] = approach(vsx[k], float(st.sx[k]));
            vsy[k] = approach(vsy[k], float(st.sy[k]));
        }
        vcx = approach(vcx, float(st.cx));
        vcy = approach(vcy, float(st.cy));
    }

    // ---------------- Simulation ----------------
    void step(const Input& i) {
        note = 0;
        ++anim;
        ease();
        if (gustT > 0) --gustT;
        if (splashT > 0) --splashT;
        if (msgT > 0) --msgT;
        if (outcome != 0) return;
        if (winT > 0) { if (++winT >= 70) outcome = 1; return; }

        bool fresh = (i.dx != 0 || i.dy != 0) && (i.dx != prevDX || i.dy != prevDY);
        prevDX = i.dx;
        prevDY = i.dy;
        if (fresh) { tryMove(i.dx, i.dy); holdT = 0; }
        else if (i.hx != 0 || i.hy != 0) {
            ++holdT;                         // gentle repeat while held
            if (holdT >= 16 && (holdT - 16) % 9 == 0) tryMove(i.hx, i.hy);
        } else holdT = 0;

        if (winT > 0) return;  // Arrival commits the ending even on simultaneous Undo.
        if (i.a && !prevA) gust();
        if (i.b && !prevB) undo();
        prevA = i.a;
        prevB = i.b;
    }

    // ---------------- Drawing ----------------
    int grassColor(int x, int y) const {
        // Meadow, shaded creek and harvest field in broad connected shapes.
        if (y >= 13) {
            if (y == 19 || (x < 6 && y < 15)) return 9;
            if ((x < 8 && y >= 16) || (x >= 18 && y >= 17)) return 11;
            return 10;
        }
        if (y >= 7) return y <= 9 || x < 5 || x > 17 ? 9 : 10;
        return x < 10 || y == 5 ? 10 : 11;
    }

    void paintCellProp(Scene& s, int x, int y, char c, int g) const {
        int h = (x * 31 + y * 17) % 7;
        float fx = float(x), fy = float(y);
        switch (c) {
            case 'T': s.prop(0, fx, fy, h % 2 ? 9 : 7, g, 1.0f + 0.12f * float(h % 3), h % 4); break;
            case 'k': s.prop(8, fx, fy, h % 2 ? 3 : 4, g, 0.95f, h % 4); break;
            case 'B': s.prop(1, fx, fy, 12, g, 0.9f, h % 4); break;
            case 'b': s.prop(11, fx, fy, h % 3 == 0 ? 3 : (h % 3 == 1 ? 4 : 5), g, 0.7f, h % 4); break;
            case 'L': s.prop(3, fx, fy, 15, g); s.glow(fx, fy, 4, g + 44, 0.85f); break;
            case 'F': s.prop(5, fx, fy, 2, g); break;
            case 'p': s.prop(10, fx, fy, 12, g, 1.0f, h % 4); break;
            case 'g': case 'h':
                if (gateOpen(c)) { s.prop(5, fx - 0.42f, fy, 15, g, 0.6f, 1); s.rim(x, y, 5, g); }
                else s.prop(5, fx, fy, 15, g);
                break;
            default: break;
        }
    }

    void paintGround(Scene& s) const {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                char c = cell(x, y);
                if (c == ' ') continue;
                int g = groundLift(x, y);
                switch (c) {
                    case '~': s.tile(x, y, 13, 1, g); break;
                    case ':': case 'g': case 'h': s.tile(x, y, 12, 2, g); break;
                    case '=': s.tile(x, y, 2, 5, g); break;
                    case '^': s.tile(x, y, 11, 0, g); break;
                    case 'd': case 'W': s.tile(x, y, 12, 7, g); break;
                    case '1': case '2': case '3': s.tile(x, y, st.lit[c - '1'] ? 5 : 15, 3, g); break;
                    default: s.tile(x, y, grassColor(x, y), 0, g); break;
                }
                paintCellProp(s, x, y, c, g);
            }
    }

    void paintLandmarks(Scene& s) const {
        s.prop(4, 4.f, 15.f, 3, 0, 1.0f, 0);            // red roofed cottage
        s.prop(6, 18.8f, 15.f, 3, 28, 0.85f, 0);        // orchard pump mill
        s.prop(0, 21.f, 14.f, 9, 28, 1.15f, 1);
        s.prop(0, 21.f, 16.f, 7, 28, 1.0f, 2);
        s.prop(0, 19.f, 13.f, 9, 28, 0.9f, 3);
        s.prop(11, 17.f, 16.f, 3, 28, 0.7f, 0);
        if (allLit()) {
            s.prop(6, 6.f, 2.f, 6, 14, 1.15f, 0);       // village mill turning again
            s.glow(6.f, 2.5f, 5, 60, 2.0f);
        } else {
            s.prop(10, 6.f, 2.f, 12, 14, 2.0f, 1);      // stalled mill stump
            s.prop(2, 7.f, 3.f, 2, 14, 0.6f, 1);
            s.prop(2, 5.f, 3.f, 2, 14, 0.5f, 0);
        }
        s.rim(6, 4, allLit() ? 5 : 12, groundLift(6, 4));
    }

    void paintSeals(Scene& s) const {
        int next = litCount();
        for (int k = 0; k < 3; ++k) {
            int x = sealX(k), y = sealY(k), g = groundLift(x, y);
            if (st.lit[k]) {
                s.rim(x, y, 5, g);
                s.actor(float(x), float(y), "seal_lit", g + 28, 1, false, false);
                s.glow(float(x), float(y), 5, g + 20, 1.3f);
            } else {
                s.rim(x, y, 6, g);
                s.actor(float(x), float(y), "seal", g + 4, 1, false, false);
                if (k == next) s.glow(float(x), float(y), 6, g + 14, 0.5f + 0.15f * std::sin(float(anim) * 0.08f));
            }
        }
    }

    void paintPieces(Scene& s) const {
        for (int k = 0; k < 3; ++k) {
            int hx = homeX(k), hy = homeY(k), hg = groundLift(hx, hy);
            s.rim(hx, hy, 2, hg);
            if (st.sx[k] != hx || st.sy[k] != hy)
                s.actor(float(hx), float(hy), "peg", hg, 1, false, true);
            int sg = liftAt(vsx[k], vsy[k]);
            s.actor(vsx[k], vsy[k], "sail", sg, 1, false, true);
            if (st.locked[k] && (anim / 20 + k) % 3 == 0)
                s.spark(vsx[k], vsy[k] - 0.2f, 6, sg + 22);
        }
        s.prop(2, vcx, vcy, 11, liftAt(vcx, vcy), 0.75f, 0);
        s.rim(st.cx, st.cy, 14, groundLift(st.cx, st.cy));
    }

    void paintHero(Scene& s) const {
        bool moving = std::fabs(vpx - float(st.px)) + std::fabs(vpy - float(st.py)) > 0.03f;
        std::string pose = (moving && (anim / 6) % 2 == 0) ? "walk" : "hero";
        s.facingActor(vpx, vpy, pose, st.fx, st.fy, liftAt(vpx, vpy));
        int ax = st.px + st.fx, ay = st.py + st.fy;
        if (!moving && cell(ax, ay) != ' ') s.rim(ax, ay, 14, groundLift(ax, ay));
    }

    void paintEffects(Scene& s) const {
        if (gustT > 0) {
            float t = float(26 - gustT) / 26.f;
            float reach = float(std::max(1, gustLen));
            for (int j = 0; j < 3; ++j) {
                float d = 0.45f + (t * 1.1f - float(j) * 0.22f) * reach;
                if (d < 0.3f || d > reach + 0.3f) continue;
                float gx = clampf(float(gustX) + float(gustDX) * d, 0.f, float(W - 1));
                float gy = clampf(float(gustY) + float(gustDY) * d, 0.f, float(H - 1));
                s.facingActor(gx, gy, "gust", gustDX, gustDY, liftAt(gx, gy) + 10, 1, false);
            }
        }
        if (splashT > 0) {
            float x = clampf(float(splashX), 0.f, float(W - 1));
            float y = clampf(float(splashY), 0.f, float(H - 1));
            int g = groundLift(int(x), int(y)) + 6;
            s.spark(x, y, 14, g);
            if (splashT % 10 < 5) s.spark(x + 0.3f, y - 0.25f, 6, g + 10);
        }
        for (int j = 0; j < 4; ++j) {
            float t = float(anim) * 0.012f + float(j) * 2.9f;
            float lx = clampf(vpx - 6.f + std::fmod(t * 3.f, 12.f), 0.f, float(W - 1));
            float ly = clampf(vpy - 5.f + float(j) * 2.6f + 0.6f * std::sin(t * 2.f), 0.f, float(H - 1));
            s.actor(lx, ly, "leaf", 40 + int(12.f * std::sin(t * 3.f + float(j))), 1, (anim / 15 + j) % 2 == 0, false);
        }
        if (allLit()) {
            float a = float(anim) * 0.07f;
            s.spark(6.f + std::cos(a) * 1.3f, 2.f + std::sin(a) * 0.8f, 5, 64);
            s.glow(6.f, 4.f, 6, groundLift(6, 4) + 14, 0.9f + 0.2f * std::sin(float(anim) * 0.1f));
        }
        if (winT > 0)
            s.spark(vpx + std::sin(float(anim) * 0.3f) * 0.5f, vpy - 0.3f, 5, liftAt(vpx, vpy) + 30);
    }

    std::string hintText() const {
        if (winT > 0) return "The orchard sails on the wind again";
        if (msgT > 0) {
            switch (msgId) {
                case 1: return "Splash! The creek carried the sail home";
                case 2: return "Whoosh! It sailed off the edge and drifted home";
                case 3: return "Nothing caught the wind. Face a sail";
                case 4: return "That sail is sealed fast";
                case 5: return "Nothing to Undo yet";
                case 6: return "Seal glows! A gate swings open north";
                case 7: return "The wind pushed but nothing could move";
                case 8: return "The mill door waits for three seals";
                case 9: return "Three seals glow. The mill wakes!";
                default: break;
            }
        }
        if (allLit()) return "The mill turns! Walk to its glowing door";
        if (!st.lit[0]) return "Face the sail, then Gust it onto the brass seal";
        if (!st.lit[1]) return "Gust east to the rock, then north to seal two";
        return "Gust the crate east to give the sail a stop";
    }

    void paint(Scene& s) const {
        s.board(W, H);
        s.focus(vpx, vpy, 19.25f);
        paintGround(s);
        paintLandmarks(s);
        paintSeals(s);
        paintPieces(s);
        paintHero(s);
        paintEffects(s);
        s.status("Seals " + std::to_string(litCount()) + "/3   Steps " + std::to_string(st.steps));
        s.hint(hintText());
    }
};
