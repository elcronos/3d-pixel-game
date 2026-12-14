// c++ -std=c++20 -O2 -Ilib tests/orchard.cpp -o build/orchard && build/orchard
#include "iso/kit.hpp"
#include "../games/gust-and-gable/game.hpp"
#include <cstdio>
#include <cstdlib>

static void require(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "Gust & Gable failed: %s\n", message);
        std::exit(1);
    }
}

static void anchors(const Game& g) {
    require(g.rows.size() == Game::H, "map height");
    for (const auto& row : g.rows) require(row.size() == Game::W, "map width");
    auto count = [&](char marker) {
        int n = 0;
        for (const auto& row : g.rows) n += std::count(row.begin(), row.end(), marker);
        return n;
    };
    require(count('o') == 3, "exactly three sail pegs");
    for (int i = 0; i < 3; ++i) {
        int x = Game::homeX(i), y = Game::homeY(i);
        require(g.cell(x,y)=='o' && g.objectAt(x,y)==i, "sail on its own peg");
        require(count('1'+i)==1 && g.cell(Game::sealX(i),Game::sealY(i))=='1'+i,
                "one seal per anchor");
    }
    for (char c : {'g','h','d'}) require(count(c)==1, "unique gate or mill door");
    for (int y : {6,12}) {
        for (int x=0; x<Game::W; ++x)
            require(!g.walkable(x,y), "no shortcut through a closed gate row");
        require(!g.windPasses(11,y), "closed gate blocks a gust");
    }
}

// Use the same held-to-edge translator and neutral frames as a campaign replay.
static void play(Game& g, const char* commands) {
    iso::playback(commands, [&](Input in) {
        g.step(in);
        auto& s = g.st;
        require(g.walkable(s.px,s.py), "player on clear floor");
        require(g.objectAt(s.cx,s.cy)==3, "crate never overlaps a sail");
        for (int i=0; i<3; ++i) {
            require(g.objectAt(s.sx[i],s.sy[i])==i, "sail positions distinct");
            require(g.isFloor(g.cell(s.sx[i],s.sy[i])), "no sail left over a hazard");
            if (s.locked[i]) {
                int k = g.cell(s.sx[i],s.sy[i]) - '1';
                require(k>=0 && k<3 && s.lit[k], "locked sail on lit seal");
            }
        }
        return false;
    });
}

static void gustAndUndo(Game& g) {
    const auto before = g.st;
    const auto depth = g.history.size();
    play(g, "AB");
    const auto& after = g.st;
    require(g.history.size()==depth && after.steps==before.steps &&
            after.px==before.px && after.py==before.py && after.fx==before.fx && after.fy==before.fy &&
            after.sx==before.sx && after.sy==before.sy && after.locked==before.locked &&
            after.lit==before.lit && after.cx==before.cx && after.cy==before.cy,
            "Undo restores position, crate, sails and seals");
    require(!g.gustT && !g.splashT, "Undo clears the gust and splash effects");
}

int main() {
    Game g{};
    anchors(g);
    Game creek = g;
    play(creek,"RRRRUUULD A");
    require(creek.splashT>0 && creek.cell(creek.splashX,creek.splashY)=='~' &&
            creek.st.sx[0]==Game::homeX(0) && creek.st.sy[0]==Game::homeY(0),
            "creek returns the sail to its peg");
    play(creek,"B");
    require(!creek.gustT && !creek.splashT, "Undo clears a creek splash");

    // Blow east to relocate the sail, then south over the footbridge into air.
    Game edge = g;
    play(edge,"UURRRA URRRD");
    require(edge.st.sx[0]==16 && edge.st.sy[0]==15, "terrace stops eastern drift");
    gustAndUndo(edge);
    play(edge,"A");
    require(edge.splashT>0 && edge.cell(edge.splashX,edge.splashY)==' ' &&
            edge.st.sx[0]==Game::homeX(0) && edge.st.sy[0]==Game::homeY(0),
            "island edge returns a displaced sail home");

    play(g,"B RRRU");
    gustAndUndo(g);
    require(!g.gateOpen('g') && !g.st.locked[0], "Undo closes the first gate");
    play(g,"A");
    require(g.litCount()==1 && g.walkable(11,12) && !g.walkable(11,6), "only gate one opens");
    const auto depth = g.history.size();
    play(g,"A");
    require(depth==g.history.size() && g.st.locked[0], "locked sail ignores gust");

    play(g,"LLLUUUUU LLLLLLURA");
    require(g.st.sx[1]==15 && !g.st.locked[1], "boulder stops sail two");
    play(g,"DRRRRRRRRRRUA");
    require(g.litCount()==2 && g.walkable(11,6), "second gate opens");
    Game early = g;
    play(early,"LLLLUUUUUUULLLLL .90");
    require(early.cell(early.st.px,early.st.py)=='d' && !early.winT && !early.outcome,
            "mill requires three seals");
    Game air = g;
    play(air,"LLLLUUUUUURRRRRUA");
    require(air.splashT>0 && air.cell(air.splashX,air.splashY)==' ' &&
            air.st.sy[2]==Game::homeY(2) && !air.allLit(), "third sail needs a stop");

    play(g,"LLLLUUUUUUUUUUR");
    gustAndUndo(g);
    play(g,"A");
    require(g.st.cx==16 && g.st.cy==1 && g.cell(17,1)=='p', "wind crate meets pillar");
    play(g,"LDDDDRRRRRUA");
    require(g.allLit() && !g.outcome && !g.winT, "crate catches sail, mill awaits entry");
    play(g,"LLLLLLLLLL");
    Game simultaneous = g;
    play(g,"U .90");
    require(g.outcome==1 && g.cell(g.st.px,g.st.py)=='d', "mill wins after celebration");
    Controller controls;
    simultaneous.step(controls.read(0,-1,false,true));
    play(simultaneous,".90");
    require(simultaneous.outcome==1 && simultaneous.cell(simultaneous.st.px,simultaneous.st.py)=='d',
            "mill entry takes priority over simultaneous Undo");
    std::puts("PASS Gust & Gable anchors, gates, Undo, hazards, wind crate and mill ending");
}
