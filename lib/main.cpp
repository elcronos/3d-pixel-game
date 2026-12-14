#include "iso/kit.hpp"
#include "autogen.hpp"
#include "game.hpp"
#include "iso/hud.hpp"
#include "iso/audio.hpp"
#include <cstdio>
#ifndef __EMSCRIPTEN__
#include <filesystem>
#endif

namespace {
using namespace iso;
struct Finger {
    int id=-1;
    bool pulse=false;
    void begin(int n){ if(id<0){id=n;pulse=true;} }
    void end(int n){ if(id==n)id=-1; }
    bool sample(){bool value=pulse||id>=0;pulse=false;return value;}
};
struct Event {int kind,id;float x,y;bool touch;};
struct Arcade {
    Game game{};
    Screen screen=Screen::Title;
    Scene scene;
    Layout layout;
    Display display;
    Controller controls;
    Thumbstick pad;
    Finger first,second;
    Audio audio;
    std::vector<Event> events;
    float elapsed=0,clock=0;
    int ticks=0;
    bool touch=false,muted=false,changed=false,test=false,observe=false;
    // Suppress only keys already held when a menu or interruption takes over.
    std::array<bool,512> blocked{};
    int tapX=0,tapY=0;
    bool tapA=false,tapB=false;

    void cancel(){
        pad.reset();first={};second={};controls={};
        events.clear();tapX=tapY=0;tapA=tapB=false;
        for(int k:{KEY_D,KEY_RIGHT,KEY_A,KEY_LEFT,KEY_W,KEY_UP,KEY_S,KEY_DOWN,KEY_E,KEY_K,KEY_J,KEY_SPACE})
            blocked[k]=IsKeyDown(k);
        elapsed=0;
    }
    void show(Screen next){
        screen=next;changed=true;cancel();
    }
    void play(bool restart=false){
        if(screen!=Screen::Pause||restart){
            game=Game{};ticks=0;clock=0;
#if ISO_WORLD_3D
            display.renderer.view.restart();
#endif
        }
        show(Screen::Play);
    }
    void pause(){ if(screen==Screen::Play)show(Screen::Pause); }
    void mute(){ muted=!muted;audio.mute(muted); }
    void size(){
#ifdef __EMSCRIPTEN__
        int w=EM_ASM_INT({return Math.max(1,Math.round(Module.canvas.clientWidth*devicePixelRatio));});
        int h=EM_ASM_INT({return Math.max(1,Math.round(Module.canvas.clientHeight*devicePixelRatio));});
        if(GetScreenWidth()!=w||GetScreenHeight()!=h)SetWindowSize(w,h);
        layout.dpi=EM_ASM_DOUBLE({return devicePixelRatio;});
        EM_ASM({
            const css=getComputedStyle(document.getElementById('safe'));
            const i=$0>>2;
            HEAPF32[i]=parseFloat(css.paddingLeft)*devicePixelRatio;
            HEAPF32[i+1]=parseFloat(css.paddingTop)*devicePixelRatio;
            HEAPF32[i+2]=parseFloat(css.paddingRight)*devicePixelRatio;
            HEAPF32[i+3]=parseFloat(css.paddingBottom)*devicePixelRatio;
        },layout.safe);
#else
        layout.dpi=GetWindowScaleDPI().x;
#endif
        layout.fit();
    }
    void input(){
        auto& l=layout;
#ifndef __EMSCRIPTEN__
        if(!IsWindowFocused()&&!test){cancel();pause();return;}
        auto p=GetMousePosition();
        if(IsMouseButtonPressed(0))events.push_back({0,0,p.x*l.dpi,p.y*l.dpi,false});
        if(IsMouseButtonReleased(0))events.push_back({2,0,p.x*l.dpi,p.y*l.dpi,false});
#endif
        bool keys[512]={};
        for(int k;(k=GetKeyPressed())>0;)if(k<512){keys[k]=true;blocked[k]=false;}
        if(l.portrait){cancel();return;}
        if(keys[KEY_M])mute();
#if ISO_WORLD_3D
        auto& camera=display.renderer.view;
        if(keys[KEY_F1])camera.raw=!camera.raw;
        if(keys[KEY_F3])camera.outlines=!camera.outlines;
        if(keys[KEY_F4])camera.snap=!camera.snap;
        if(keys[KEY_F6])camera.hideUI=!camera.hideUI;
        if(screen==Screen::Play&&(keys[KEY_Q]||keys[KEY_R]))camera.rotate(keys[KEY_Q]?-1:1);
#endif
        if(screen!=Screen::Play){
            if(keys[KEY_ENTER]||keys[KEY_SPACE]||(screen==Screen::Pause&&keys[KEY_ESCAPE])){
                audio.start();play();return;
            }
        }else if(keys[KEY_ESCAPE]){pause();return;}
        std::vector<Event> batch;
        events.swap(batch);
        for(auto e:batch){
            if(e.touch)touch=true;
            auto [kind,id,x,y,isTouch]=e;
            if(kind==0&&l.mute.hit(x,y)){mute();continue;}
            if(screen!=Screen::Play){
                if(kind==0&&l.start.hit(x,y,3)){audio.start();play();return;}
                if(kind==0&&screen==Screen::Pause&&l.restart.hit(x,y,3)){play(true);return;}
                continue;
            }
            if(kind==0){
                if(l.pause.hit(x,y)){pause();return;}
                if(!touch)continue;
#if ISO_WORLD_3D
                if(l.left.hit(x,y)||l.right.hit(x,y)){
                    camera.rotate(l.left.hit(x,y)?-1:1);
                    continue;
                }
#endif
                if(l.a.hit(x,y))first.begin(id);
                else if(l.b.hit(x,y))second.begin(id);
                else if(!ISO_DUET && x<l.w*.42f && y>l.h*.35f){
                    // Cover the outer corners of all four board buttons.
                    float radius=l.stick.r*(ISO_WORLD_3D?1.f:1.35f);
                    pad.begin(id,x,y,l.stick.x,l.stick.y,radius);
                }
            }
            if(id==pad.owner)pad.drag(id,x,y);
            if(kind==2){pad.end(id);first.end(id);second.end(id);}
        }
        if(screen!=Screen::Play)return;
        if(keys[KEY_RIGHT]||keys[KEY_D])tapX=1;
        if(keys[KEY_LEFT]||keys[KEY_A])tapX=-1;
        if(keys[KEY_UP]||keys[KEY_W])tapY=-1;
        if(keys[KEY_DOWN]||keys[KEY_S])tapY=1;
        tapA|=keys[KEY_SPACE]||keys[KEY_J];tapB|=keys[KEY_E]||keys[KEY_K];
    }
    Input sample(){
        auto held=[&](int k){
            if(!IsKeyDown(k)){blocked[k]=false;return false;}
            return !blocked[k];
        };
        int x=(held(KEY_D)||held(KEY_RIGHT))-(held(KEY_A)||held(KEY_LEFT));
        int y=(held(KEY_S)||held(KEY_DOWN))-(held(KEY_W)||held(KEY_UP));
        bool a=held(KEY_J)||held(KEY_SPACE),b=held(KEY_E)||held(KEY_K);
        if(tapX)x=tapX;
        if(tapY)y=tapY;
        auto axis=pad.sample();
#if ISO_WORLD_3D
        float length=std::max(1.f,std::hypot(float(x),float(y)));
        float mx=x/length,my=y/length;
        if(axis.x||axis.y){mx=axis.x;my=axis.y;}
#endif
        if(axis.x||axis.y){
#if ISO_WORLD_3D
            x=(axis.x>0)-(axis.x<0);y=(axis.y>0)-(axis.y<0);
            if(std::abs(axis.y)>std::abs(axis.x))x=0;
#else
            auto direction=boardDirection(axis.x,axis.y);
            x=direction.x;y=direction.y;
#endif
        }
        if(x)y=0;
        a=first.sample()||tapA||a;b=second.sample()||tapB||b;
        tapA=tapB=false;tapX=tapY=0;
#if ISO_WORLD_3D
        auto& view=display.renderer.view;
        auto result=controls.read(x,y,a,b);
        view.axes(result.dx,result.dy);view.axes(result.hx,result.hy);
        view.analog(mx,my);
        result.moveX=mx;result.moveY=my;
        return result;
#else
        return controls.read(x,y,a,b);
#endif
    }
    void step(Input in){
#if ISO_WORLD_3D
        display.renderer.view.step();
#endif
        game.note=0;
        game.step(in);
        ticks++;
        clock+=1.f/60;
        audio.play(game.note);
        if(game.outcome!=0){
            bool won=game.outcome>0;
            int cue=won?26:27;
            if(game.note!=cue)audio.play(cue);
            show(won?Screen::Won:Screen::Lost);
        }
    }
    void draw(){
        scene.clear();game.paint(scene);
        if(touch&&!scene.touchHint.empty())scene.bottom=scene.touchHint;
        display.draw(layout,scene,screen,pad,touch,controls.a,controls.b,muted,clock,ticks);
    }
    void snapshot(){
#ifdef __EMSCRIPTEN__
        if(!test&&!observe)return;
        int hx=controls.x,hy=controls.y;
#if ISO_WORLD_3D
        display.renderer.view.axes(hx,hy);
#endif
        const char* names[]={"title","play","pause","lost","won"};
        EM_ASM({
            window.arcade.state=({screen:UTF8ToString($0),portrait:!!$1,status:UTF8ToString($2),
                hint:UTF8ToString($3),ticks:$4,dx:$5,dy:$6,holdA:!!$7,holdB:!!$8,buttons:{}});
        },names[int(screen)],int(layout.portrait),scene.top.c_str(),scene.bottom.c_str(),ticks,
          hx,hy,int(controls.a),int(controls.b));
#if ISO_WORLD_3D
        auto& v=display.renderer.view;
        EM_ASM({
            Object.assign(window.arcade.state,{world:true,heading:$0,yaw:$1,focusX:$2,focusY:$3,
                raw:!!$4,outlines:!!$5,snap:!!$6,buffer:$7,hidden:!!$8});
        },v.heading,v.yaw,scene.focusX,scene.focusY,int(v.raw),int(v.outlines),int(v.snap),v.width,int(v.hideUI));
#endif
        EM_ASM({window.arcade.state.duet=!!$0;},ISO_DUET);
        Button buttons[]={layout.stick,layout.a,layout.b,layout.start,layout.pause,layout.restart,
                         layout.mute,layout.left,layout.right};
        EM_ASM({
            const names=(['stick','a','b','start','pause','restart','mute','left','right']);
            names.forEach((name,i)=>{
                var j=($0>>2)+3*i;
                window.arcade.state.buttons[name]=[HEAPF32[j]/devicePixelRatio,HEAPF32[j+1]/devicePixelRatio,HEAPF32[j+2]/devicePixelRatio];
            });
        },buttons);
#endif
    }
    void tickFrame(int n=-1){
        size();input();
        if(n<0){
            elapsed=std::clamp(elapsed+GetFrameTime(),0.f,.12f);
            n=int(elapsed*60);elapsed-=n/60.f;
        }
        if(!layout.portrait&&!changed){
            for(int i=0;i<n&&screen==Screen::Play;i++)step(sample());
            if(screen==Screen::Title)clock+=n/60.f;
        }
        changed=false;draw();snapshot();
    }
};
Arcade runtime;
}
#ifdef __EMSCRIPTEN__
extern "C" {
EMSCRIPTEN_KEEPALIVE void contact(int kind,int id,float x,float y,int touch){
    runtime.events.push_back({kind,id,x,y,touch!=0});
}
EMSCRIPTEN_KEEPALIVE void interrupt(int blur){runtime.cancel();if(blur)runtime.pause();}
EMSCRIPTEN_KEEPALIVE void unlock(){runtime.audio.start();}
EMSCRIPTEN_KEEPALIVE void tick(int n){if(runtime.test)runtime.tickFrame(std::clamp(n,0,72000));}
}
#else
int verify(const char* directory){
    auto dest=std::filesystem::absolute(directory);
    std::filesystem::create_directories(dest);
    auto capture=[&](const char* name){
        // Cocoa's front buffer still contains the previous swap on this path.
        runtime.draw();
        runtime.draw();
        Image frame=LoadImageFromScreen();
        ExportImage(frame,(dest/name).c_str());
        UnloadImage(frame);
    };
    runtime.size();capture("title.png");runtime.play();capture("play.png");
#if ISO_WORLD_3D
    auto& camera=runtime.display.renderer.view;
    camera.hideUI=true;
    capture("pixel.png");
    camera.raw=true;capture("raw.png");camera.raw=false;
    for(int n=1;n<=4;n++){
        camera.rotate(1);
        for(int j=0;j<20;j++)camera.step();
        capture(("heading-"+std::to_string(n)+".png").c_str());
    }
    camera.hideUI=false;
#endif
    bool done=iso::playback(cart::solution,[](Input in){
        runtime.step(in);
        if(runtime.ticks%10==0)runtime.draw();
        return runtime.screen!=iso::Screen::Play;
    });
    capture("end.png");
    bool won=done&&runtime.screen==iso::Screen::Won;
    runtime.play();
    if(runtime.game.outcome||runtime.ticks)won=false;
    std::printf("%s native replay %s in the app, play again checked\n",cart::title,won?"PASS":"FAIL");
    return won?0:1;
}
#endif
int main(int argc,char** argv){
#ifdef __EMSCRIPTEN__
    (void)argc;(void)argv;
    InitWindow(ISO_WORLD_3D?1280:960,ISO_WORLD_3D?720:540,cart::title);
    runtime.test=EM_ASM_INT({return new URLSearchParams(location.search).has('test');});
    runtime.observe=EM_ASM_INT({return new URLSearchParams(location.search).has('observe');});
    runtime.touch=EM_ASM_INT({return navigator.maxTouchPoints>0||matchMedia('(pointer: coarse)').matches;});
#else
    runtime.test=argc>2&&std::string(argv[1])=="--verify";
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_WINDOW_HIGHDPI|(runtime.test?FLAG_WINDOW_HIDDEN:0));
    InitWindow(960,540,cart::title);
    SetWindowMinSize(480,270);SetTargetFPS(runtime.test?0:60);
#endif
    SetExitKey(KEY_NULL);
    runtime.display.load();
#ifdef __EMSCRIPTEN__
    EM_ASM({
        window.gameReady();
        if($0)window.arcade=({tick:n=>Module._tick(n)});
        else if($1)window.arcade=({});
    },int(runtime.test),int(runtime.observe));
    if(runtime.test)runtime.tickFrame(0);
    else emscripten_set_main_loop([]{runtime.tickFrame();},0,1);
#else
    int status=0;
    if(runtime.test)status=verify(argv[2]);
    else while(!WindowShouldClose())runtime.tickFrame();
    runtime.audio.close();runtime.display.close();CloseWindow();
    return status;
#endif
}
