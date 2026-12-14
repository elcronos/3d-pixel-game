#include "app.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#include <filesystem>
#include <fstream>
#endif

namespace ww {
static std::string saveSandbox;
void setSaveSandbox(const std::string& path){saveSandbox=path;}
#ifndef __EMSCRIPTEN__
static std::filesystem::path file(){
    if(!saveSandbox.empty()) return saveSandbox;
    const char* home=std::getenv("HOME");
    return std::filesystem::path(home?home:".")/"Library/Application Support/Wick and Weir/v1.save";
}
#endif
// The entire checkpoint and preferences are committed together. Reads finish
// before any menu is drawn. Storage errors leave session progress available.
void Storage::read(){
    std::string data;
#ifdef __EMSCRIPTEN__
    char* s=(char*)EM_ASM_PTR({
        try { return stringToNewUTF8(localStorage.getItem('wick.weir.v1')||""); }
        catch(e){return 0;}
    });
    if(!s){available=false;return;}
    data=s;std::free(s);
#else
    std::ifstream stream(file());
    std::getline(stream,data);
#endif
    int has=0,shake=1,small=0,volume=7;
    Save candidate{};
    if(std::sscanf(data.c_str(),"WW1 %d %d %d %d %d %u %u %u %f %f %d",
            &volume,&shake,&small,&has,&candidate.area,&candidate.gates,&candidate.beacons,
            &candidate.collectibles,&candidate.checkpoint.x,&candidate.checkpoint.z,&candidate.seconds)!=11)return;
    if(candidate.area<0||candidate.area>2||candidate.beacons>7||candidate.collectibles>7||
       !std::isfinite(candidate.checkpoint.x)||!std::isfinite(candidate.checkpoint.z)||
       candidate.seconds<0||candidate.seconds>10000000)return;
    saved=candidate;exists=has==1;prefs={std::clamp(volume,0,10),shake!=0,small!=0};
}
void Storage::write(){
    char buf[224];
    std::snprintf(buf,sizeof(buf),"WW1 %d %d %d %d %d %u %u %u %.9g %.9g %d",
        prefs.volume,int(prefs.shake),int(prefs.small),int(exists),saved.area,saved.gates,
        saved.beacons,saved.collectibles,saved.checkpoint.x,saved.checkpoint.z,saved.seconds);
#ifdef __EMSCRIPTEN__
    available=EM_ASM_INT({
        try {localStorage.setItem('wick.weir.v1',UTF8ToString($0));return 1;} catch(e){return 0;}
    },buf);
#else
    std::error_code ec;
    auto path=file();
    std::filesystem::create_directories(path.parent_path(),ec);
    auto next=path.string()+".new";
    std::ofstream out(next,std::ios::trunc);
    out<<buf<<'\n';out.close();
    if(!out){available=false;return;}
    std::filesystem::rename(next,path,ec);available=!ec;
#endif
}
static Sound samples[14];
static Music score,river;
static bool audio=false,attempted=false;
bool audioReady(){return audio;}
void startAudio(){
    if(attempted)return;
    attempted=true;InitAudioDevice();
    if(!IsAudioDeviceReady())return;
    const char* names[]={"step","splash","throw","recall","land","gate","bell","dash","collect","beacon","smother","warn","hit","checkpoint"};
    for(int i=0;i<14;i++){
        samples[i]=LoadSound(TextFormat("assets/audio/%s.wav",names[i]));
        SetSoundVolume(samples[i],i<2?.62f:.83f);
    }
    score=LoadMusicStream("assets/audio/music.wav");river=LoadMusicStream("assets/audio/water.wav");
    score.looping=river.looping=true;
    SetMasterVolume(app.storage.prefs.volume*.1f);
    SetMusicVolume(score,.35f);SetMusicVolume(river,.2f);
    PlayMusicStream(score);PlayMusicStream(river);
    audio=true;
}
void updateAudio(bool quiet){
    if(!audio)return;
    UpdateMusicStream(score);UpdateMusicStream(river);
    SetMasterVolume(app.storage.prefs.volume*.1f*(quiet?.45f:1.f));
}
void sound(Event e){
    if(audio)PlaySound(samples[int(e)]);
}

#ifdef __EMSCRIPTEN__
extern "C" {
EMSCRIPTEN_KEEPALIVE void wwPointer(int type,int id,float x,float y,int touch){
    app.controls.points.push_back({type,id,{x,y},touch!=0});
}
EMSCRIPTEN_KEEPALIVE void wwInterrupt(int blur){
    app.controls.clear();app.controls.blur=blur;app.controls.blocked=true;
}
EMSCRIPTEN_KEEPALIVE void wwAudio(){startAudio();}
EMSCRIPTEN_KEEPALIVE void wwTick(int n){if(app.testing)app.tickFrame(std::clamp(n,0,300));}
}
void bindWeb(){
    app.testing=EM_ASM_INT({return location.search.includes('test=1');});
    app.observe=EM_ASM_INT({return new URLSearchParams(location.search).has('observe');});
    app.controls.touch=EM_ASM_INT({return matchMedia('(pointer: coarse)').matches||navigator.maxTouchPoints>0;});
    EM_ASM({
        window.wickBind();
        if($0)window.__GAME__=({state:null,tick:n=>Module._wwTick(n)});
        else if($1)window.__GAME__=({state:null});
    },int(app.testing),int(app.observe));
}
void pollPlatform(){
    int w=EM_ASM_INT({return Math.max(1,Math.round(Module.canvas.clientWidth*devicePixelRatio));});
    int h=EM_ASM_INT({return Math.max(1,Math.round(Module.canvas.clientHeight*devicePixelRatio));});
    if(GetScreenWidth()!=w||GetScreenHeight()!=h){
        if((w>h)!=(GetScreenWidth()>GetScreenHeight()))app.controls.clear();
        SetWindowSize(w,h);
    }
    app.hud.dpi=EM_ASM_DOUBLE({return devicePixelRatio;});
    float* safe=&app.hud.l;
    EM_ASM({
        var css=getComputedStyle(document.getElementById('safe'));
        var p=$0>>2;
        HEAPF32[p]=parseFloat(css.paddingLeft)*devicePixelRatio;
        HEAPF32[p+1]=parseFloat(css.paddingTop)*devicePixelRatio;
        HEAPF32[p+2]=parseFloat(css.paddingRight)*devicePixelRatio;
        HEAPF32[p+3]=parseFloat(css.paddingBottom)*devicePixelRatio;
    },safe);
}
void snapshot(){
    if(!app.testing&&!app.observe)return;
    auto& a=app; auto& g=a.g;auto& h=a.hud;auto& v=a.view;auto& c=a.controls;
    auto p=g.preview(a.aim()).pos;
    EM_ASM({
        window.__GAME__.state=({
            screen:$0,x:$1,z:$2,area:$3,lamp:$4,gates:$5,beacons:$6,collectibles:$7,
            transition:$8,health:$9,yaw:$10,moveX:$11,moveZ:$12,previewX:$13,previewZ:$14
        });
    },int(a.screen),g.player.x,g.player.z,g.save.area,int(g.lamp),g.save.gates,g.save.beacons,g.save.collectibles,
    g.transition,g.health,v.yaw,c.pad.owner>=0?c.pad.axis.x:c.action.move.x,c.pad.owner>=0?c.pad.axis.y:c.action.move.z,p.x,p.z);
    EM_ASM({
        Object.assign(window.__GAME__.state,{
            lightX:$0,lightZ:$1,aiming:!!$2,portrait:!!$3,touch:!!$4,audio:!!$5,
            volume:$6,shake:!!$7,canContinue:!!$8,bufferW:$9,bufferH:$10,frame:$11,dim:$12,buttons:{}
        });
    },g.light.x,g.light.z,int(c.aimId>=0),int(h.portrait),int(c.touch),int(audio),
    a.storage.prefs.volume,int(a.storage.prefs.shake),int(a.storage.exists),v.bw,v.bh,a.frame,g.dim);
    const Button bs[]={h.stick,h.lantern,h.dash,h.interact,h.left,h.rightBtn,h.pause,h.rows[0],h.rows[1],h.rows[2],h.rows[3],h.rows[4],h.rows[5]};
    EM_ASM({
        var names=(['stick','lantern','dash','interact','left','right','pause','row0','row1','row2','row3','row4','row5']);
        names.forEach((k,i)=>{
            var j=($0>>2)+i*3;
            window.__GAME__.state.buttons[k]=[HEAPF32[j]/devicePixelRatio,HEAPF32[j+1]/devicePixelRatio,HEAPF32[j+2]/devicePixelRatio];
        });
    },bs);
}
#else
void snapshot(){}
void bindWeb(){}
void pollPlatform(){
    auto& c=app.controls;
    app.hud.dpi=GetWindowScaleDPI().x;
    if(app.testing)return;
    if(!IsWindowFocused()){c.clear();c.blur=true;c.blocked=true;return;}
    auto m=GetMousePosition();
    V p{m.x*app.hud.dpi,m.y*app.hud.dpi};
    if(dist(p,c.mouse)>.1f)c.points.push_back({1,0,p,false});
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))c.points.push_back({0,0,p,false});
    if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT))c.points.push_back({2,0,p,false});
}
#endif
}
