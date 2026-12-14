#pragma once
#include "scene.hpp"
#include "stick.hpp"
#include "typeface.hpp"
#include "rlgl.h"
#if ISO_WORLD_3D
#include "world.hpp"
#endif

namespace iso {
enum class Screen { Title,Play,Pause,Lost,Won };
struct Button {
    float x=0,y=0,r=0;
    bool hit(float a,float b,float stretch=1) const {
        return std::hypot((x-a)/stretch,y-b)<=r;
    }
};
struct Layout {
    int w=960,h=540;
    float dpi=1,scale=1,cx=0,cy=0,top=0,base=0;
    float safe[4]={};
    Button stick,a,b,start,pause,restart,mute,left,right;
    bool portrait=false;
    void fit() {
        w=GetRenderWidth();h=GetRenderHeight();portrait=h>w;
        float l=safe[0],r=w-safe[2];
        top=safe[1];base=h-safe[3];
        float width=r-l,height=base-top;
        cx=(l+r)*.5f;cy=(top+base)*.5f;
        scale=std::min(width/480,height/270);
        float d=std::min(34*scale,54*dpi);
        float key=std::max(16*scale,std::min(23*dpi,height/12));
        stick={l+d*1.58f,base-d*1.65f,d};
        a={r-d*1.30f,base-d*1.45f,d*.79f};
        b={r-d*1.97f,base-d*2.83f,d*.67f};
        if(ISO_DUET){
            a={stick.x,stick.y,d}; b={r-d*1.58f,stick.y,d};
        }
        pause={r-key*1.33f,top+key*1.3f,key};
        mute={l+key*1.33f,pause.y,key};
        left={mute.x+key*2.27f,pause.y,key};
        right={pause.x-key*2.27f,pause.y,key};
        start={cx,base-key*1.65f,key*1.12f};
        restart={cx,start.y-key*2.62f,start.r};
    }
};
struct Display {
    Font type{};
#if ISO_WORLD_3D
    World renderer;
#else
    RenderTexture2D world{};
#endif
    Color ink={22,29,52,255},paper={255,248,219,255},accent=rgb(cart::accent);
    void load(){
#if ISO_WORLD_3D
        renderer.load();
#else
        world=LoadRenderTexture(480,270);
        SetTextureFilter(world.texture,TEXTURE_FILTER_POINT);
#endif
        type=LoadFontFromMemory(".ttf",bree,sizeof(bree),92,nullptr,0);
        SetTextureFilter(type.texture,TEXTURE_FILTER_BILINEAR);
    }
    void close(){
        UnloadFont(type);
#if ISO_WORLD_3D
        renderer.close();
#else
        UnloadRenderTexture(world);
#endif
    }
    void text(const std::string& s,float x,float y,float size,float width,Color c){
        float m=MeasureTextEx(type,s.c_str(),size,0).x;
        if(m>width&&width>0)size*=width/m;
        m=MeasureTextEx(type,s.c_str(),size,0).x;
        DrawTextEx(type,s.c_str(),{std::round(x-m/2),std::round(y-size*.55f)},size,0,c);
    }
    void panel(float x,float y,float w,float h,Color c){
        DrawRectangleRounded({x-w/2,y-h/2+h*.08f,w,h},.48f,8,Fade(ink,.56f));
        DrawRectangleRounded({x-w/2,y-h/2,w,h},.48f,8,c);
    }
    void pill(Button key,const std::string& name,bool active){
        panel(key.x,key.y,key.r*6,key.r*2,active?accent:ink);
        text(name,key.x,key.y,1.4f*key.r,5.3f*key.r,active?ink:paper);
    }
    void roundel(Button b,const std::string& name,bool pressed){
        DrawCircleV({b.x,b.y},b.r+1,Fade(ink,.9f));
        DrawRing({b.x,b.y},b.r*.90f,b.r,0,360,50,pressed?paper:accent);
        text(name,b.x,b.y,b.r*.85f,b.r*1.62f,pressed?accent:paper);
    }
    // Fixed boards use four screen-aligned exits. Each arrow is a tap
    // target and the same region stays active during a continuous drag.
    void diamondPad(Button p,const Thumbstick& pad){
        auto selected=boardDirection(pad.axis.x,pad.axis.y);
        DrawCircleV({p.x,p.y},p.r*1.14f,Fade(ink,.47f));
        for(int sx:{-1,1})for(int sy:{-1,1}){
            auto direction=boardDirection(sx,sy);
            bool on=direction.x==selected.x&&direction.y==selected.y;
            float r=p.r*.485f;
            Vector2 c{p.x+p.r*.53f*sx,p.y+p.r*.51f*sy};
            DrawCircleV(c,r,on?accent:Fade(ink,.92f));
            DrawRing(c,r*.91f,r,0,360,32,on?paper:accent);
            auto pt=[&](float x,float y){return Vector2{c.x+sx*x*r,c.y+sy*y*r};};
            Color color=on?ink:paper;
            DrawLineEx(pt(-.39f,-.28f),pt(.4f,.29f),r*.18f,color);
            DrawLineEx(pt(.41f,.36f),pt(.36f,-.24f),r*.18f,color);
            DrawLineEx(pt(.45f,.3f),pt(-.19f,.41f),r*.18f,color);
        }
    }
    void draw(const Layout& l,Scene& s,Screen screen,const Thumbstick& pad,
              bool touch,bool holdA,bool holdB,bool muted,float seconds,[[maybe_unused]] int ticks){
        BeginDrawing();
        ClearBackground(ink);
#if ISO_WORLD_3D
        Texture2D image=renderer.render(s,seconds,l.w,l.h,ticks);
#else
        BeginTextureMode(world);
        ClearBackground(rgb(cart::sky));
        drawScene(s,seconds);
        EndTextureMode();
        Texture2D image=world.texture;
#endif
        rlMatrixMode(RL_PROJECTION);rlLoadIdentity();rlOrtho(0,l.w,l.h,0,0,1);
        rlMatrixMode(RL_MODELVIEW);rlLoadIdentity();
        float iw=image.width,ih=image.height;
        float factor=std::min(l.w/iw,l.h/ih);
        if(factor>=1)factor=std::floor(factor);
        Rectangle out{std::floor((l.w-iw*factor)*.5f),std::floor((l.h-ih*factor)*.5f),iw*factor,ih*factor};
        DrawTexturePro(image,{0,0,iw,-ih},out,{0,0},0,WHITE);
#if ISO_WORLD_3D
        if(renderer.view.hideUI&&!l.portrait){EndDrawing();return;}
#endif
        float u=l.scale,x=l.cx;
        if(l.portrait){
            DrawRectangle(0,0,l.w,l.h,Fade(ink,.86f));
            text("Turn sideways to play",x,l.cy,32*u,l.w*.91f,paper);
            EndDrawing();return;
        }
        roundel(l.mute,muted?"Muted":"Sound",muted);
        if(screen==Screen::Play){
            roundel(l.pause,"II",false);
            float topWidth=std::min(306*u,l.w-l.pause.r*6.f);
#if ISO_WORLD_3D
            // Leave the corner landmarks visible on wide displays.
            topWidth=std::min(topWidth,MeasureTextEx(type,s.top.c_str(),15*u,0).x+32*u);
            if(touch){
                roundel(l.left,"<",false);roundel(l.right,">",false);
                topWidth=std::min(topWidth,2*std::min(l.cx-l.left.x,l.right.x-l.cx)-2.45f*l.left.r);
            }
#endif
            panel(x,l.pause.y,topWidth,25*u,ink);
            text(s.top,x,l.pause.y,15*u,topWidth-14*u,accent);
            float width=touch?std::min(312*u,2*std::min(x-l.stick.x-l.stick.r,l.a.x-l.a.r-x)-12*u):426*u;
#if ISO_WORLD_3D
            width=std::min(width,MeasureTextEx(type,s.bottom.c_str(),13*u,0).x+28*u);
#endif
            if(touch&&ISO_DUET)width=std::min(300*u,l.b.x-l.a.x-2.3f*l.a.r);
            panel(x,l.base-18*u,width,23*u,ink);
            text(s.bottom,x,l.base-18*u,13*u,width-12*u,paper);
            if(touch){
                auto p=l.stick;
                if(pad.owner>=0){p.x=pad.origin.x;p.y=pad.origin.y;}
#if ISO_WORLD_3D
                DrawCircleV({p.x,p.y},p.r,Fade(ink,.72f));
                DrawRing({p.x,p.y},p.r*.93f,p.r,0,360,40,paper);
                for(int i=0;i<4;i++){
                    float angle=i*PI/2;
                    DrawCircleV({p.x+p.r*.76f*cosf(angle),p.y+p.r*.76f*sinf(angle)},p.r*.085f,accent);
                }
                DrawCircleV({p.x+pad.axis.x*p.r*.60f,p.y+pad.axis.y*p.r*.60f},p.r*.38f,paper);
#else
                if(!ISO_DUET)diamondPad(p,pad);
#endif
                roundel(l.b,cart::b,holdB);roundel(l.a,cart::a,holdA);
            }else{
                float y=l.base-46*u;
                panel(x,y,318*u,18*u,Fade(ink,.86f));
                const char* directions=ISO_DUET?"Space ":ISO_WORLD_3D?"Arrows  /  Q R Turn  /  Space ":"Arrows   /   Space  ";
                text(std::string(directions)+cart::a+"   /   E  "+cart::b+"   /   Esc  Pause",x,y,11*u,305*u,paper);
            }
        }else{
            bool title=screen==Screen::Title,paused=screen==Screen::Pause,won=screen==Screen::Won;
            if(!title)DrawRectangle(0,0,l.w,l.h,Fade(ink,.37f));
            float y=l.top+35*u;
            panel(x,y,342*u,58*u,ink);
            text(title?cart::title:paused?"Paused":won?"Well played!":"Try again",x,y-9*u,30*u,320*u,accent);
            std::string msg=title?cart::tagline:paused?std::string("Space   ")+cart::a+"     /     E   "+cart::b:s.bottom;
            if(touch&&paused)msg=std::string(ISO_DUET?"Tap to the beat    /    ":ISO_WORLD_3D?"Move with the stick    /    ":"Tap or hold an arrow    /    ")+cart::a+"     /     "+cart::b;
            text(msg,x,y+15*u,13*u,321*u,paper);
            if(paused)pill(l.restart,"Restart",false);
            pill(l.start,title?"Play":paused?"Resume":won?"Play again":"Retry",true);
        }
        EndDrawing();
    }
};
}
