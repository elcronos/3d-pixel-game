// Neon Tides
// A real time two drum concert on a floating moonlit stage.
// Sun and Moon glyphs glide down two lanes toward two glowing drums.
// Strike the matching drum as each glyph lands to keep the starfish crowd lit.
struct Game {
    enum Drum { Sun = 0, Moon = 1 };
    enum Judge { NoJudge = 0, Perfect, Good, Okay, Miss, Wrong, Offbeat };
    enum NoteState { Pending = 0, Struck, Lost };

    static constexpr int kNotes = 36;       // three phrases of twelve notes
    static constexpr int kPhraseLen = 12;
    static constexpr int kTravel = 30;      // ticks for a glyph to cross one lane cell
    static constexpr int kLaneCells = 3;    // glyphs appear three cells before the drum
    static constexpr int kMaxEnergy = 10;   // one lit starfish per energy point
    static constexpr int kMissCost = 2;
    static constexpr int kStageLift = 3;
    static constexpr int kDrumLift = 4;
    static constexpr int kGlyphLift = 13;
    static constexpr int kBow = 40;         // ticks after the final beat before the encore

    int outcome = 0, note = 0;

    // Song data. S asks for the Sun drum, M asks for the Moon drum.
    iso::rhythm::Beat beat{90, 45, 13};
    std::string chart = "SMSMSMSMSMSM" "SSMMSSMMSSMM" "SMMSMSSMSMMS";
    std::array<int, kNotes> state{};

    // Performance state.
    int tick = 0;
    int next = 0;                           // first note not yet judged
    int score = 0, combo = 0, bestCombo = 0, energy = 7;
    int hits = 0, perfects = 0;
    int judge = NoJudge, judgeTick = -100, judgeDrum = Sun, judgeOffset = 0;
    int strikeTick = -100, strikeDrum = Sun;

    // ---------- song helpers ----------
    int drumOf(int i) const { return chart[i] == 'S' ? Sun : Moon; }
    int interval() const { return beat.center(1) - beat.center(0); }
    int songEnd() const { return beat.center(kNotes - 1) + kBow; }
    int sinceBeat() const {
        int iv = interval();
        int t = (tick - beat.center(0)) % iv;
        return t < 0 ? t + iv : t;
    }
    bool onBeat() const { return sinceBeat() < 6; }
    int phrase() const { return std::min(next, kNotes - 1) / kPhraseLen; }
    int pitchFor(int i) const {
        const int climb[4] = {0, 2, 1, 3};
        return 5 + 3 * (i / kPhraseLen) + climb[i % 4] + (drumOf(i) == Moon ? 2 : 0);
    }
    int targetX(int d) const { return d == Sun ? 3 : 5; }
    int targetY(int d) const { return d == Sun ? 5 : 3; }

    // ---------- simulation ----------
    void step(const Input& in) {
        ++tick;
        if (outcome != 0) return;
        keepTime();
        sweepMisses();
        if (in.a) strike(Sun);
        if (in.b) strike(Moon);
        checkEnding();
    }

    // Count-in chimes, then a soft click on every beat of the song.
    void keepTime() {
        if (tick == 1 || tick == beat.center(-1)) note = 29;
        else if (tick >= beat.center(0) && tick <= beat.center(kNotes - 1) && sinceBeat() == 0) note = 25;
    }

    // Any glyph that slid past its window becomes a miss.
    void sweepMisses() {
        while (next < kNotes && beat.missed(tick, next)) loseNote(Miss, 0);
    }

    void record(int kind, int drum, int offset) {
        judge = kind; judgeTick = tick; judgeDrum = drum; judgeOffset = offset;
    }

    void loseNote(int kind, int offset) {
        state[next] = Lost;
        combo = 0;
        energy -= kMissCost;
        record(kind, drumOf(next), offset);
        ++next;
    }

    void landNote(int offset) {
        int dist = offset < 0 ? -offset : offset;
        int kind = dist <= 4 ? Perfect : (dist <= 9 ? Good : Okay);
        int base = kind == Perfect ? 300 : (kind == Good ? 150 : 60);
        ++combo;
        bestCombo = std::max(bestCombo, combo);
        score += base * (10 + std::min(combo, 30)) / 10;
        energy = std::min(kMaxEnergy, energy + 1);
        if (kind == Perfect) ++perfects;
        ++hits;
        state[next] = Struck;
        note = pitchFor(next);
        record(kind, drumOf(next), offset);
        ++next;
    }

    void strike(int drum) {
        strikeTick = tick;
        strikeDrum = drum;
        if (next < kNotes && beat.accepts(tick, next)) {
            int offset = beat.offset(tick, next);
            if (drumOf(next) == drum) landNote(offset);
            else { loseNote(Wrong, offset); note = 28; }
        } else {
            combo = 0;
            record(Offbeat, drum, 0);
            note = 28;
        }
    }

    void checkEnding() {
        if (energy <= 0) { energy = 0; outcome = -1; note = 27; }
        else if (next >= kNotes && tick >= songEnd()) { outcome = 1; note = 26; }
    }

    // ---------- stage layout ----------
    bool corner(int x, int y) const { return (x == 0 || x == 8) && (y == 0 || y == 8); }
    bool water(int x, int y) const { return x == 0 || y == 0 || x == 8 || y == 8; }
    bool sunLane(int x, int y) const { return y == 5 && x <= 2; }
    bool moonLane(int x, int y) const { return x == 5 && y <= 2; }
    bool dais(int x, int y) const {
        int dx = x - 4, dy = y - 4;
        return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) <= 2;
    }

    // ---------- drawing ----------
    void paint(Scene& s) const {
        s.board(9, 9);
        paintStage(s);
        paintLights(s);
        paintScenery(s);
        paintCrowd(s);
        paintDrums(s);
        paintGlyphs(s);
        paintFeedback(s);
        paintOtter(s);
        s.status(statusText());
        s.hint(hintText());
    }

    void paintStage(Scene& s) const {
        int bump = onBeat() ? 1 : 0;
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 9; ++x) {
                if (corner(x, y)) continue;
                if (sunLane(x, y)) s.tile(x, y, 7, 3, x == 0 ? 1 : kStageLift);
                else if (moonLane(x, y)) s.tile(x, y, 11, 3, y == 0 ? 1 : kStageLift);
                else if (x == 3 && y == 5) s.tile(x, y, 8, 2, kDrumLift);
                else if (x == 5 && y == 3) s.tile(x, y, 10, 2, kDrumLift);
                else if (water(x, y)) s.tile(x, y, 2, 1, 0);
                else if (x == 4 && y == 4) s.tile(x, y, 13, 6, kStageLift + bump);
                else s.tile(x, y, dais(x, y) ? 1 : 12, 5, kStageLift);
            }
        }
    }

    // Chasing edge lights that flash gold on the beat, plus drifting foam.
    void paintLights(Scene& s) const {
        int chase = tick / 6;
        int glow = onBeat() ? 9 : 15;
        for (int y = 1; y <= 7; ++y) {
            for (int x = 1; x <= 7; ++x) {
                bool edge = x == 1 || y == 1 || x == 7 || y == 7;
                if (!edge || sunLane(x, y) || moonLane(x, y)) continue;
                if ((x + y + chase) % 3 == 0) s.rim(x, y, glow, kStageLift);
            }
        }
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 9; ++x) {
                if (!water(x, y) || corner(x, y) || sunLane(x, y) || moonLane(x, y)) continue;
                if ((x * 5 + y * 3 + tick / 15) % 9 == 0) s.spark(float(x), float(y), 5, 2);
            }
        }
    }

    void paintScenery(Scene& s) const {
        int bounce = onBeat() ? 1 : 0;
        const int sx[4] = {1, 3, 7, 3};
        const int sy[4] = {3, 1, 3, 7};
        for (int i = 0; i < 4; ++i)
            s.actor(float(sx[i]), float(sy[i]), "speaker", kStageLift + bounce, 1, i % 2 == 1);
        int bob = (tick / 20) % 2;
        s.actor(1.0f, 8.0f, "buoy", bob);
        s.actor(8.0f, 1.0f, "buoy", 1 - bob, 1, true);
    }

    // Ten starfish float at the front. Lit starfish show the crowd energy.
    void paintCrowd(Scene& s) const {
        const int cx[10] = {3, 4, 5, 6, 7, 8, 8, 8, 8, 8};
        const int cy[10] = {8, 8, 8, 8, 8, 7, 6, 5, 4, 3};
        for (int i = 0; i < 10; ++i) {
            bool lit = i < energy || outcome == 1;
            int hop = 0;
            if (outcome == 1) hop = ((tick / 10 + i) % 2) * 3;
            else if (lit && onBeat()) hop = 2;
            s.actor(float(cx[i]), float(cy[i]), lit ? "star" : "stardim", hop, 1, i % 2 == 0);
        }
    }

    void paintDrums(Scene& s) const {
        for (int d = Sun; d <= Moon; ++d) {
            bool pressed = strikeDrum == d && tick - strikeTick < 6;
            s.actor(float(targetX(d)), float(targetY(d)), d == Sun ? "sundrum" : "moondrum",
                    kDrumLift - (pressed ? 1 : 0));
        }
    }

    // Pending glyphs slide along their lane and reach the drum exactly on the beat.
    void paintGlyphs(Scene& s) const {
        if (outcome != 0) return;
        for (int i = next; i < kNotes; ++i) {
            float d = float(beat.center(i) - tick) / kTravel;
            if (d > kLaneCells) break;
            int drum = drumOf(i);
            float x = drum == Sun ? 3.0f - d : 5.0f;
            float y = drum == Sun ? 5.0f : 3.0f - d;
            s.actor(x, y, drum == Sun ? "sun" : "moon", kGlyphLift);
            if (i == next) s.spark(x, y, drum == Sun ? 9 : 10, kGlyphLift + 14);
        }
    }

    void paintFeedback(Scene& s) const {
        int age = tick - judgeTick;
        bool fresh = judge != NoJudge && age <= 20;
        // Next note cue glows on its drum unless fresh feedback is showing there.
        if (outcome == 0 && next < kNotes) {
            int d = drumOf(next);
            if (!(fresh && judgeDrum == d))
                s.rim(targetX(d), targetY(d), onBeat() ? 5 : (d == Sun ? 8 : 10), kDrumLift);
        }
        if (outcome == 1) {
            for (int k = 0; k < 4; ++k)
                s.spark(4.0f + ((k + tick / 8) % 3 - 1) * 0.6f, 4.0f + (k % 2 ? 0.5f : -0.5f),
                        k % 2 ? 9 : 10, 24 + (tick + k * 7) % 16);
        }
        if (!fresh) return;
        int tx = targetX(judgeDrum), ty = targetY(judgeDrum);
        float fx = float(tx), fy = float(ty);
        int rise = 16 + age;
        if (judge == Perfect) {
            s.rim(tx, ty, 9, kDrumLift);
            s.spark(fx - 0.3f, fy, 9, rise);
            s.spark(fx + 0.3f, fy, 5, rise + 2);
            s.spark(fx, fy - 0.3f, 15, rise + 4);
        } else if (judge == Good) {
            s.rim(tx, ty, 5, kDrumLift);
            s.spark(fx - 0.2f, fy, 5, rise);
            s.spark(fx + 0.2f, fy, 4, rise + 2);
        } else if (judge == Okay) {
            s.rim(tx, ty, 13, kDrumLift);
            s.spark(fx, fy, 13, rise);
        } else if (judge == Miss || judge == Wrong) {
            s.rim(tx, ty, 7, kDrumLift);
            s.actor(fx, fy, "splash", kDrumLift + 2);
        } else if (judge == Offbeat) {
            s.spark(fx, fy, 13, 14);
        }
    }

    // The otter bobs to the beat, swings toward the struck drum and cheers at the end.
    void paintOtter(Scene& s) const {
        int lift = kStageLift + (onBeat() ? 1 : 0);
        if (outcome == 1) {
            bool swing = (tick / 12) % 2 == 0;
            s.actor(4.0f, 4.0f, "walk", lift + (swing ? 3 : 0), 1, swing);
        } else if (outcome == -1) {
            s.actor(4.0f, 4.0f, "hero", kStageLift);
        } else if (tick - strikeTick < 8) {
            s.actor(4.0f, 4.0f, "walk", lift, 1, strikeDrum == Moon);
        } else {
            s.actor(4.0f, 4.0f, "hero", lift);
        }
    }

    // ---------- text ----------
    std::string pad(int v, int width) const {
        std::string t = std::to_string(v);
        while (int(t.size()) < width) t = "0" + t;
        return t;
    }

    std::string judgeWord() const {
        bool early = judgeOffset < 0;
        switch (judge) {
            case Perfect: return "PERFECT";
            case Good: return early ? "GOOD early" : "GOOD late";
            case Okay: return early ? "OK early" : "OK late";
            case Miss: return "MISS";
            case Wrong: return "WRONG DRUM";
            case Offbeat: return "OFFBEAT";
            default: return "";
        }
    }

    std::string statusText() const {
        if (outcome == 1) return "ENCORE! Score " + pad(score, 6) + " Best x" + std::to_string(bestCombo);
        if (outcome == -1) return "Crowd drifted off  Score " + pad(score, 6);
        const char* names[3] = {"Sway", "Pairs", "Waves"};
        if (tick < beat.center(0)) {
            std::string count = tick < beat.center(-1) ? "2" : "1";
            return "Count in " + count + "   Phrase 1 Sway";
        }
        int p = phrase();
        return "Phrase " + std::to_string(p + 1) + "/3 " + names[p] + " " + pad(score, 6) +
               " x" + std::to_string(combo);
    }

    std::string hintText() const {
        if (outcome == 1) return "Perfect " + std::to_string(perfects) + "/36  The starfish want more";
        if (outcome == -1) return "Too many misses. Watch the glowing drum";
        if (tick < beat.center(0)) return "Sun is the left drum. Moon is the right drum";
        std::string word;
        if (judge != NoJudge && tick - judgeTick <= 30) word = judgeWord();
        else if (energy <= 3) word = "Crowd fading";
        else if (combo >= 8) word = "Combo burning";
        else word = "Keep the beat";
        if (next >= kNotes) return word + "  Hold for the bow";
        return word + (drumOf(next) == Sun ? "  Next Sun on the left" : "  Next Moon on the right");
    }
};
