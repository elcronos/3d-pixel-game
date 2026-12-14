#pragma once
#include "scene.hpp"
#include "orbit.hpp"
#include "meshes.hpp"
#include "world_shaders.hpp"

namespace iso {
struct World {
    Orbit view;
    Shader solid{},masked{},ink{};
    RenderTexture2D scene{},finished{};
    std::vector<Texture2D> textures;
    Color palette[16]{};
    Color swatch(int index)const{return palette[std::clamp(index,0,15)];}
    int lastTick=-1;
    Vector3 foot{};
    float bodyHeight=0;

    static Shader program(const char* fragment){
        Shader s=LoadShaderFromMemory(shaders::vertex,fragment);
        if(!s.id||s.id==rlGetShaderIdDefault())TraceLog(LOG_FATAL,"Cannot initialize the world pixel shaders");
        return s;
    }
    void load(){
        rlSetClipPlanes(.1,100.1);
        solid=program(shaders::lighting);
        masked=program(shaders::cutout);
        ink=program(shaders::ink);
        for(int i=0;i<16;i++)palette[i]=rgb(cart::palette[i]);
        // One transparent texture per indexed pose. No atlas bleed at edges.
        for(const auto& f:cart::frames){
            std::vector<Color> pixels(f.width*f.height);
            for(int i=0;i<int(pixels.size());i++){
                char k=f.pixels[i];
                if(k!='.')pixels[i]=palette[k<='9'?k-'0':k-'A'+10];
            }
            Image im{pixels.data(),f.width,f.height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            auto t=LoadTextureFromImage(im);
            SetTextureFilter(t,TEXTURE_FILTER_POINT);
            textures.push_back(t);
        }
    }
    void dropTargets(){
        if(scene.id)UnloadRenderTexture(scene);
        if(finished.id)UnloadRenderTexture(finished);
        scene={};finished={};
    }
    void close(){
        dropTargets();
        for(auto t:textures)UnloadTexture(t);
        UnloadShader(ink);UnloadShader(masked);UnloadShader(solid);
    }
    void targets(){
        if(scene.texture.width==view.width&&scene.texture.height==view.height)return;
        dropTargets();
        scene=depthTarget(view.width,view.height);
        finished=LoadRenderTexture(view.width,view.height);
        SetTextureFilter(finished.texture,TEXTURE_FILTER_POINT);
    }
    bool visible(float x,float z,float margin)const{
        Vector3 pos=view.project(x,0,z);
        return std::abs(pos.x-.5f)<.5f+margin/view.span &&
               std::abs(pos.y-.5f)<.5f+margin*1.8f/view.span;
    }
    static void shadow(float x,float y,float z,float r){
        // Two soft-edged, low-sided ellipses on the supporting surface.
        DrawCylinder({x+r*.08f,y+.012f,z-r*.05f},r*1.15f,r*1.15f,.002f,12,{33,26,62,45});
        DrawCylinder({x,y+.016f,z},r*.78f,r*.78f,.002f,12,{34,24,56,55});
    }
    void landscape(const Scene& s,float time){
        auto lights=std::array<Vector4,6>{};
        auto colors=std::array<Vector3,6>{};
        int n=0;
        for(const auto& p:s.items){
            if(p.kind!=Scene::Glow||!visible(p.x,p.y,p.size+std::abs(p.lift/32.f)))continue;
            Color color=swatch(p.index);
            lights[n]={p.x,p.lift/32.f,p.y,1/(p.size*p.size)};
            colors[n]={color.r/255.f,color.g/255.f,color.b/255.f};
            if(++n==6)break;
        }
        BeginShaderMode(solid);
        SetShaderValue(solid,GetShaderLocation(solid,"count"),&n,SHADER_UNIFORM_INT);
        if(n){
            SetShaderValueV(solid,GetShaderLocation(solid,"lights[0]"),lights.data(),SHADER_UNIFORM_VEC4,n);
            SetShaderValueV(solid,GetShaderLocation(solid,"colors[0]"),colors.data(),SHADER_UNIFORM_VEC3,n);
        }
        rlDisableBackfaceCulling();
        for(const auto& p:s.items){
            if(p.kind!=Scene::Ground||!visible(p.x,p.y,1.2f+std::abs(p.lift)/32.f))continue;
            int x=int(p.x),z=int(p.y),seed=x*139+z*57;
            float h=p.lift/32.f;
            geo::tile(x,z,h,swatch(p.index),p.pattern,seed);
            if(p.pattern==1&&(int(3*time)+seed)%9<2)
                DrawCube({p.x+.15f,h+.025f,p.y-.14f},.32f,.01f,.054f,{241,252,214,200});
        }
        for(const auto& p:s.items){
            if(p.kind!=Scene::Prop||!visible(p.x,p.y,5*p.size+std::abs(p.lift)/32.f))continue;
            float h=p.lift/32.f;
            float radius=(p.pattern==4||p.pattern==6)?1.18f:p.pattern==3?.26f:p.pattern==5?.22f:.49f;
            shadow(p.x,h,p.y,radius*p.size);
            geo::prop(p.pattern,p.x,p.y,h,swatch(p.index),p.size,p.turns,
                      int(p.x*139+p.y*57),time);
        }
        for(const auto& p:s.items){
            if(!visible(p.x,p.y,3.f+std::abs(p.lift/32.f)))continue;
            float h=p.lift/32.f;
            if(p.kind==Scene::Actor&&p.shadow)shadow(p.x,h,p.y,p.scale*.29f);
            if(p.kind==Scene::Border){
                for(int i:{-1,1}){
                    DrawCube({p.x+i*.465f,h+.031f,p.y},.05f,.015f,.98f,swatch(p.index));
                    DrawCube({p.x,h+.031f,p.y+i*.465f},.98f,.015f,.05f,swatch(p.index));
                }
            }
            if(p.kind==Scene::Spark){
                float d=.08f+.045f*cosf(time*6+p.x);
                DrawCube({p.x,h,p.y},d*.5f,d*2.3f,d*.5f,swatch(p.index));
                DrawCube({p.x,h,p.y},d*1.65f,d*.65f,d*1.65f,swatch(p.index));
            }
        }
        EndShaderMode();
    }
    void actors(const Scene& s){
        BeginShaderMode(masked);
        // All four corners are on the view plane through the feet. The depth
        // buffer, including cutout pixels, decides visibility from every angle.
        for(const auto& p:s.items){
            if(p.kind!=Scene::Actor||!visible(p.x,p.y,4.f+std::abs(p.lift/32.f)))continue;
            size_t i=0;
            while(i<textures.size()&&p.name!=cart::frames[i].name)++i;
            if(i==textures.size())continue;
            Texture2D t=textures[i];
            float width=t.width*p.scale/24.f,h=t.height*p.scale/24.f;
            float base=p.lift/32.f+.032f;
            if(p.name=="hero"||p.name=="walk"){
                foot=view.project(p.x,base,p.y);
                bodyHeight=h*16/(view.span*9);
            }
            const bool flip=view.facesLeft(p);
            auto corner=[&](float u,float v){
                float side=(u-.5f)*width,up=(1-v)*h;
                float depth=up*sinf(view.elevation);
                rlTexCoord2f(flip?1-u:u,v);
                rlVertex3f(p.x+view.rx*side+view.rz*depth,base+up*cosf(view.elevation),
                           p.y+view.rz*side-view.rx*depth);
            };
            rlSetTexture(t.id);
            rlBegin(RL_QUADS);
            rlColor4ub(255,255,255,255);
            corner(0,1);corner(1,1);corner(1,0);corner(0,0);
            rlEnd();
            rlSetTexture(0);
        }
        EndShaderMode();
        rlEnableBackfaceCulling();
    }
    Texture2D render(const Scene& s,float seconds,int w,int h,int ticks){
        view.aim(s,w,h,std::max(0,ticks-lastTick));
        lastTick=ticks;
        targets();
        BeginTextureMode(scene);
        ClearBackground(rgb(cart::sky));
        // Keep the far valley behind all geometry. It has no gameplay depth.
        int W=view.width,H=view.height;
        Color sky=rgb(cart::sky),haze=rgb(cart::horizon);
        for(int i=0;i<28;i++)
            DrawRectangle(0,i*H/28,W,H/28+1,paint::toward(sky,haze,(i+1)/28.f));
        for(int i=0;i<14;i++){
            int b=std::max(1,W/320);
            int x=int(std::fmod(i*113.f+seconds*1.3f+480.f+sinf(view.yaw)*25.f,480.f)-80)*W/400;
            int y=(i*49%180)*H/180;
            DrawRectangle(x,y,38*b,3*b,Fade(WHITE,.17f));
            DrawRectangle(x+6*b,y-2*b,23*b,2*b,Fade(WHITE,.19f));
        }
        BeginMode3D(view.camera);
        landscape(s,seconds);
        actors(s);
        EndMode3D();
        EndTextureMode();
        if(view.raw)return scene.texture;

        BeginTextureMode(finished);
        BeginShaderMode(ink);
        SetShaderValueTexture(ink,GetShaderLocation(ink,"zmap"),scene.depth);
        Vector2 px{1.f/W,1.f/H};
        float lines=view.outlines?1.f:0.f;
        SetShaderValue(ink,GetShaderLocation(ink,"px"),&px,SHADER_UNIFORM_VEC2);
        SetShaderValue(ink,GetShaderLocation(ink,"lines"),&lines,SHADER_UNIFORM_FLOAT);
        SetShaderValue(ink,GetShaderLocation(ink,"foot"),&foot,SHADER_UNIFORM_VEC3);
        SetShaderValue(ink,GetShaderLocation(ink,"size"),&bodyHeight,SHADER_UNIFORM_FLOAT);
        DrawTextureRec(scene.texture,{0,0,float(W),float(-H)},{0,0},WHITE);
        EndShaderMode();
        EndTextureMode();
        return finished.texture;
    }
};
}
