#pragma once
#include "game.hpp"
#include "iso/stick.hpp"
#include "raylib.h"
#include <algorithm>
#include <string>
#include <vector>

namespace ww {
constexpr float startYaw=.33f, pitch=.69f;
inline float dot(V a,V b){return a.x*b.x+a.z*b.z;}
inline Color rgb(unsigned v,int a=255){return {(unsigned char)(v>>16),(unsigned char)(v>>8),(unsigned char)v,(unsigned char)a};}
enum class Screen { Title,Play,Pause,Settings,Retry,End,Help,Confirm,Finale };
struct Settings { int volume=7; bool shake=true,small=false; };
struct Storage {
    Settings prefs;
    Save saved;
    bool exists=false,available=true;
    void read();
    void write();
};
struct Button {
    float x=0,y=0,r=0;
    bool hit(V p)const{return dist(p,{x,y})<=r;}
};
struct Layout {
    int w=0,h=0;
    float dpi=1,scale=1,l=0,t=0,right=0,bottom=0;
    float cx=0,cy=0,halfW=0,halfH=0,rowDY=0;
    bool portrait=false;
    Button stick,lantern,dash,interact,left, rightBtn,pause,rows[6];
    void fit(Screen screen, bool touch);
};
struct View {
    float yaw=startYaw, yawGoal=startYaw,span=25.f,clock=0,kick=0;
    V follow{-2,1},center{},right{},down{};
    bool raw=false,low=true,snap=true,outlines=true,highlights=true,noUI=false;
    int bw=640,bh=360;
    Rectangle box{};
    Camera3D cam{};
    V local(V a)const{return right*a.x+down*a.z;}
    V worldToDisplay(V p,float y=0)const;
    V cursorWorld(V p)const;
    void update(const Layout&,bool small,Screen screen,float finale);
};
struct Press{int type,id;V p;bool touch;};
struct Controls {
    V mouse{},aimFrom{},aimTo{},latched{};
    iso::Thumbstick pad;
    int aimId=-1;
    bool touch=false,drag=false,mouseAim=false,blur=false,blocked=false;
    Input action;
    std::vector<Press> points;
    void clear();
};
struct App {
    Game g;
    View view;
    Layout hud;
    Storage storage;
    Controls controls;
    Screen screen=Screen::Title,previous=Screen::Title;
    Font title{},body{};
    float acc=0,finale=0,notice=0,poseClock=0;
    int selected=0,frame=0,scene=-1;
    bool testing=false,replay=false,observe=false;
    Input aim()const;
    void show(Screen);
    void choose(int delta=0);
    void readControls();
    void turn(int dir);
    void step();
    void tickFrame(int ticks=-1,bool draw=true);
    void drawUI();
    void drawWorld();
};
extern App app;
void startAudio();
void updateAudio(bool quiet);
bool audioReady();
void sound(Event);
void initializeGraphics();
void releaseGraphics();
void pollPlatform();
void bindWeb();
void snapshot();
void setSaveSandbox(const std::string&);
}
