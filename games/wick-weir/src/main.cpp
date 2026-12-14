#include "app.hpp"
#include <cstdio>
#include <utility>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#include "path.hpp"
#include <filesystem>
#endif
namespace ww {
App app;
using S=Screen;
static constexpr float dt=1.f/60;
#ifndef __EMSCRIPTEN__
static int replayCursor=0;
#endif
static int count(S s){
    constexpr int rows[]={4,0,5,4,2,2,1,2,0};
    return rows[int(s)];
}
void Controls::clear(){
    pad.reset();aimId=-1;drag=false;mouseAim=false;
    action={};points.clear();
}
void App::show(S s){
    if(s==S::Settings||s==S::Help)previous=screen;
    screen=s;selected=0;controls.clear();acc=0;
    if(s==S::Title||s==S::Retry||s==S::End)view.kick=0;
    if(s==S::Title){g.load({});view.follow=g.player;view.yaw=view.yawGoal=startYaw;}
    hud.fit(screen,controls.touch);
}
void App::choose(int delta){
    auto start=[&](bool resume){
        g.load(resume?storage.saved:Save{});
        view.follow=g.player;view.yaw=view.yawGoal=startYaw;
        if(!resume){storage.saved=g.save;storage.exists=true;storage.write();}
        finale=0;show(S::Play);sound(Event::Recall);
    };
    switch(screen){
    case S::Title:
        if(selected==0){if(storage.exists)show(S::Confirm);else start(false);}
        else if(selected==1){if(storage.exists)start(true);}
        else if(selected==2)show(S::Help);
        else show(S::Settings);
        break;
    case S::Pause:
        if(selected==0)show(S::Play);
        else if(selected==1)show(S::Help);
        else if(selected==2)show(S::Settings);
        else if(selected==3){g.retry();view.follow=g.player;show(S::Play);}
        else show(S::Title);
        break;
    case S::Settings:{
        auto& p=storage.prefs;
        if(selected==0)p.volume=delta?std::clamp(p.volume+delta,0,10):(p.volume+1)%11;
        else if(selected==1)p.shake=!p.shake;
        else if(selected==2)p.small=!p.small;
        else {show(previous);break;}
        storage.write();sound(Event::Foot);
        break;
    }
    case S::Retry:
        if(selected==0){g.retry();view.follow=g.player;show(S::Play);sound(Event::Recall);}
        else show(S::Title);
        break;
    case S::End:
        if(selected==0)start(false);else show(S::Title);
        break;
    case S::Confirm:
        if(selected==0)start(false);else show(S::Title);
        break;
    case S::Help:show(previous);break;
    default:break;
    }
}
void App::turn(int dir){
    if(std::abs(view.yawGoal-view.yaw)<.01f)view.yawGoal+=dir*PI*.5f;
}
Input App::aim()const{
    Input a{};
    const auto& c=controls;
    if(c.aimId>=0&&c.drag)a.aim=norm(view.local(c.aimTo-c.aimFrom));
    else if(c.mouseAim){
        V d=view.cursorWorld(c.mouse)-g.player;
        a.aim=norm(d);a.distance=std::clamp(len(d),.5f,6.f);
    }else a.aim=g.facing;
    return a;
}
void App::readControls(){
    auto& c=controls;
    if(c.blur){if(screen==S::Play)show(S::Pause);c.blur=false;return;}
    if(hud.portrait){c.clear();return;}
    bool keys[512]={};
    for(int k;(k=GetKeyPressed())>0;)if(k<512)keys[k]=true;
    if(keys[KEY_F1])view.raw=!view.raw;
    if(keys[KEY_F2])view.low=!view.low;
    if(keys[KEY_F3])view.outlines=!view.outlines;
    if(keys[KEY_F4])view.snap=!view.snap;
    if(keys[KEY_F5])view.highlights=!view.highlights;
    if(keys[KEY_F6])view.noUI=!view.noUI;
    if(keys[KEY_ESCAPE]){
        switch(screen){
        case S::Play:show(S::Pause);break;
        case S::Pause:show(S::Play);break;
        case S::Settings:case S::Help:show(previous);break;
        case S::Confirm:show(S::Title);break;
        default:break;
        }
        return;
    }
    if(int n=count(screen)){
        if(keys[KEY_UP]||keys[KEY_W])selected=(selected+n-1)%n;
        if(keys[KEY_DOWN]||keys[KEY_S])selected=(selected+1)%n;
        if(keys[KEY_ENTER]||keys[KEY_E]||keys[KEY_SPACE]){choose();return;}
        if(screen==S::Settings&&selected==0&&(keys[KEY_LEFT]||keys[KEY_RIGHT]))choose(keys[KEY_RIGHT]?1:-1);
    }
    auto toss=[&](){
        Input a=aim();c.action.lantern=true;c.action.aim=a.aim;c.action.distance=a.distance;
    };
    if(screen==S::Play){
        if(keys[KEY_R])turn(1);
        if(keys[KEY_Q])turn(-1);
        if(keys[KEY_J]){c.mouseAim=false;toss();}
        c.action.dash|=keys[KEY_SPACE];
        c.action.interact|=keys[KEY_E];
    }
    std::vector<Press> pts;pts.swap(c.points);
    for(auto e:pts){
        bool down=e.type==0,up=e.type==2;
        if(e.touch&&!c.touch){c.touch=true;hud.fit(screen,true);}
        if(!e.touch)c.mouse=e.p;
        if(count(screen)>0){
            for(int i=0;i<count(screen);i++){
                auto row=hud.rows[i];
                if(std::abs(e.p.x-row.x)<hud.halfW*.83f&&std::abs(e.p.z-row.y)<row.r){
                    if(!up)selected=i;
                    if(down){choose();return;}
                }
            }
            continue;
        }
        if(screen!=S::Play)continue;
        if(down&&hud.pause.hit(e.p)){show(S::Pause);return;}
        if(c.touch&&down&&(hud.left.hit(e.p)||hud.rightBtn.hit(e.p))){turn(hud.left.hit(e.p)?-1:1);continue;}
        if(!e.touch){
            if(!up)c.mouseAim=true;
            if(down)toss();
            continue;
        }
        c.mouseAim=false;
        if(down){
            if(hud.dash.hit(e.p))c.action.dash=true;
            else if(hud.interact.hit(e.p))c.action.interact=true;
            else if(c.aimId<0&&hud.lantern.hit(e.p)){
                c.aimId=e.id;c.drag=false;c.aimFrom=c.aimTo=e.p;
            }else if(e.p.x<hud.w*.42f&&e.p.z>hud.h*.35f){
                auto b=hud.stick;
                c.pad.begin(e.id,e.p.x,e.p.z,b.x,b.y,b.r);
            }
        }
        if(e.id==c.pad.owner){
            c.pad.drag(e.id,e.p.x,e.p.z);
            if(up)c.pad.end(e.id);
        }
        if(e.id==c.aimId){
            c.aimTo=e.p;
            c.drag=dist(c.aimTo,c.aimFrom)>12*hud.dpi;
            if(up){toss();c.aimId=-1;c.drag=false;}
        }
    }
    V key{float((IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))-(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))),
          float((IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))-(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP)))};
    if(len(key)<.01f)c.blocked=false;
    if(keys[KEY_W]||keys[KEY_A]||keys[KEY_S]||keys[KEY_D]||keys[KEY_UP]||keys[KEY_DOWN]||keys[KEY_LEFT]||keys[KEY_RIGHT])c.mouseAim=false;
    if(screen==S::Play)c.action.move=c.blocked?V{}:norm(key);
}
void App::step(){
    if(hud.portrait)return;
    if(screen==S::Title||screen==S::Play||screen==S::Finale)view.clock+=dt;
    if(screen==S::Finale){
        view.kick=std::max(0.f,view.kick-dt);
        finale+=dt;
        if(finale>6.f)show(S::End);
    }
    if(screen!=S::Play)return;
    auto& c=controls;
    float d=view.yawGoal-view.yaw;
    view.yaw+=std::clamp(d,-.069f,.069f);
    view.right={cosf(view.yaw),-sinf(view.yaw)};
    view.down={sinf(view.yaw),cosf(view.yaw)};
    Input in=c.action;
    bool usingStick=c.pad.owner>=0;
    auto motion=c.pad.sample();
    if(usingStick||motion.x||motion.y)in.move={motion.x,motion.y};
    in.move=view.local(in.move);in.turning=std::abs(d)>.0001f;
    c.action.lantern=c.action.dash=c.action.interact=false;
#ifndef __EMSCRIPTEN__
    if(replay)in=drive(g,replayCursor);
#endif
    int oldArea=g.save.area;
    auto pose=g.pose;
    g.step(in,dt);
    poseClock=pose==g.pose?poseClock+dt:0;
    if(g.save.area!=oldArea){
        view.follow=g.player;view.yaw=view.yawGoal=startYaw;
        c.aimId=-1;c.drag=false;c.mouseAim=false;c.action={};
    }
    view.follow=view.follow+(g.player-view.follow)*.119f;
    view.kick=std::max(0.f,view.kick-dt);
    notice=std::max(0.f,notice-dt);
    for(auto e:g.events){
        sound(e);
        if(e==Event::Checkpoint)notice=1.7f;
        if((e==Event::Hurt||e==Event::Gate||e==Event::Bell)&&storage.prefs.shake)view.kick=.2f;
    }
    g.events.clear();
    if(g.dirty){
        storage.saved=g.save;storage.exists=true;storage.write();g.dirty=false;
    }
    if(g.phase==Phase::Failed)show(S::Retry);
    if(g.phase==Phase::Won){show(S::Finale);view.yaw=view.yawGoal=startYaw;finale=0;}
}
void App::tickFrame(int ticks,bool draw){
    pollPlatform();
    hud.fit(screen,controls.touch);
    view.update(hud,storage.prefs.small,screen,finale);
    readControls();
    if(ticks<0){
        acc=std::min(.12f,acc+std::max(0.f,GetFrameTime()));
        ticks=int(acc/dt);acc-=ticks*dt;
    }
    for(int i=0;i<ticks;i++){step();frame++;}
    updateAudio(screen==S::Pause||hud.portrait);
    if(draw){
        hud.fit(screen,controls.touch);
        view.update(hud,storage.prefs.small,screen,finale);
        BeginDrawing();
        ClearBackground(rgb(0x10252a));
        drawWorld();
        if(!view.noUI||hud.portrait)drawUI();
        EndDrawing();
        snapshot();
    }
}
#ifndef __EMSCRIPTEN__
static int verify(const std::filesystem::path& dest,bool quick){
    namespace fs=std::filesystem;
    fs::create_directories(dest);
    auto shot=[&](const char* name){
        // Cocoa backbuffers can be one swap behind after presentation.
        app.tickFrame(0);
        auto path=dest/(std::string(name)+".png");
        Image screen=LoadImageFromScreen();ExportImage(screen,path.c_str());UnloadImage(screen);
    };
    app.testing=true;
    setSaveSandbox((dest/"test.save").string());
    app.storage={};
    app.tickFrame(1);shot("title");
    app.choose();
    app.tickFrame(1);shot("play");
    app.view.noUI=true;
    app.tickFrame(61);shot("pixel");
    app.view.raw=true;app.tickFrame(0);shot("raw");
    app.view.noUI=false;app.view.raw=false;
    app.replay=true;
    int limit=quick?260:30000;
    for(int i=0;i<limit;i+=10){
        int a=app.g.save.area;
        app.tickFrame(10);
        if(i==130)shot("gate");
        if(i==230)shot("cross");
        if(i==570)shot("ford");
        if(i==3760)shot("moths");
        if(i==4870)shot("millrace");
        if(a!=app.g.save.area){
            std::printf("Area %d reached on frame %d, gates %u\n",app.g.save.area,app.frame,app.g.save.gates);
            app.tickFrame(45);shot(app.g.save.area==1?"mill":"weir");
        }
        if(app.screen!=S::Play)break;
    }
    Storage readback;readback.read();
    bool same=readback.exists&&readback.saved.gates==app.g.save.gates&&readback.saved.area==app.g.save.area&&
        readback.saved.beacons==app.g.save.beacons&&dist(readback.saved.checkpoint,app.g.save.checkpoint)<.001f;
    bool pass=same&&(quick?(app.g.open(0)&&app.g.player.x>=7):(app.screen==S::Finale));
    if(app.screen==S::Finale){
        app.tickFrame(256);shot("lights");app.tickFrame(150);shot("ending");
        pass=pass&&app.screen==S::End;
    }
    std::printf("Native replay %s | checkpoint reload %d | frame %d | waypoint %d | area %d | player %.2f %.2f | beacons %u | phase %d\n",
        pass?"PASS":"FAIL",int(same),app.frame,replayCursor%4096,app.g.save.area,app.g.player.x,app.g.player.z,app.g.save.beacons,int(app.g.phase));
    return pass?0:1;
}
#endif
}
int main(int argc,char** argv){
    using namespace ww;
#ifndef __EMSCRIPTEN__
    bool automatic=argc>2&&(std::string(argv[1])=="--verify"||std::string(argv[1])=="--first");
    auto dest=std::filesystem::absolute(automatic?argv[2]:".");
    auto resources=std::filesystem::path(GetApplicationDirectory())/"../Resources";
    if(std::filesystem::exists(resources/"assets"))std::filesystem::current_path(resources);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_WINDOW_HIGHDPI|(automatic?FLAG_WINDOW_HIDDEN:0));
    InitWindow(automatic?640:1280,automatic?360:720,"Wick & Weir");
    SetWindowMinSize(480,270);SetTargetFPS(automatic?0:60);
#else
    (void)argc;(void)argv;
    InitWindow(640,360,"Wick & Weir");
#endif
    SetExitKey(KEY_NULL);
    app.storage.read();
    initializeGraphics();bindWeb();
#ifdef __EMSCRIPTEN__
    if(!app.testing)emscripten_set_main_loop([]{app.tickFrame();},0,1);
#else
    if(automatic){
        int code=verify(dest,std::string(argv[1])=="--first");
        releaseGraphics();CloseWindow();return code;
    }
    startAudio();
    while(!WindowShouldClose())app.tickFrame();
    releaseGraphics();if(audioReady())CloseAudioDevice();CloseWindow();
#endif
    return 0;
}
