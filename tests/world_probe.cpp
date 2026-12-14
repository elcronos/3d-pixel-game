// Compare color buffers with and without one sprite, keeping every other
// triangle identical. This exercises actual GPU depth, independent of HUD.
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#endif
#include "iso/world.hpp"
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

int main(int argc,char** argv){
    if(argc!=2)return 2;
#ifdef __APPLE__
    // Some virtual Macs cannot satisfy GLFW's accelerated core profile.
    // Probe before raylib can issue GL calls against a failed window.
    const CGLPixelFormatAttribute attrs[]{
        kCGLPFAAccelerated,kCGLPFADoubleBuffer,
        kCGLPFAOpenGLProfile,static_cast<CGLPixelFormatAttribute>(kCGLOGLPVersion_3_2_Core),
        static_cast<CGLPixelFormatAttribute>(0)
    };
    CGLPixelFormatObj format=nullptr;
    GLint count=0;
    CGLError error=CGLChoosePixelFormat(attrs,&format,&count);
    bool found=format&&count>0;
    if(format)CGLReleasePixelFormat(format);
    if(error==kCGLBadPixelFormat||(error==kCGLNoError&&!found)){
        std::fprintf(stderr,"SKIP world_probe: no accelerated macOS OpenGL 3.2 core pixel format available.\n");
        return 77;
    }
    if(error!=kCGLNoError){
        std::fprintf(stderr,"FAIL world_probe: CGLChoosePixelFormat returned %d.\n",int(error));
        return 1;
    }
#endif
    std::filesystem::path dest=argv[1];
    std::filesystem::create_directories(dest);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(640,360,"Depth and camera test");
    iso::World renderer;
    renderer.load();
    renderer.view.raw=true;
    Scene scene;
    scene.board(15,15);
    scene.focus(7,7,13);
    for(int z=0;z<15;z++)for(int x=0;x<15;x++)scene.tile(x,z,6);
    scene.prop(0,7,7,5,0,2.f);
    auto frame=[&](const char* name){
        BeginDrawing();
        Texture2D texture=renderer.render(scene,0,640,360,0);
        EndDrawing();
        Image image=LoadImageFromTexture(texture);
        ImageFlipVertical(&image);
        if(name)ExportImage(image,(dest/name).c_str());
        Color* colors=LoadImageColors(image);
        std::vector<Color> result(colors,colors+image.width*image.height);
        UnloadImageColors(colors);UnloadImage(image);
        return result;
    };
    auto reference=frame("tree.png");
    auto difference=[&](float offset,const char* name){
        scene.actor(7-renderer.view.rz*offset,7+renderer.view.rx*offset,"hero",0,1,false,false);
        auto withActor=frame(name);
        scene.items.pop_back();
        int n=0;
        for(size_t i=0;i<reference.size();i++)
            if(ColorToInt(reference[i])!=ColorToInt(withActor[i]))n++;
        return n;
    };
    int front=difference(2.45f,"front.png"),back=difference(-1.8f,"behind.png");
    renderer.view.raw=false;
    auto stable=frame("finished.png");
    renderer.view.fx+=.001f;
    auto shifted=frame(nullptr);
    int drift=0;
    for(size_t i=0;i<stable.size();i++)
        if(ColorToInt(stable[i])!=ColorToInt(shifted[i]))drift++;
    // The closest permitted zoom and highest terrace must still frame the feet.
    scene.clear();
    scene.focus(7,7,8);
    scene.tile(7,7,6,0,128);
    scene.actor(7,7,"hero",128);
    frame("terrace.png");
    bool centered=std::abs(renderer.foot.y-.44f)<.025f;
    std::printf("Terrace foot y %.4f\n",renderer.foot.y);
    iso::Orbit orbit;
    bool facing=true;
    for(int turn=0;turn<4;++turn){
        orbit.aim(scene,640,360,1);
        float x=1,z=0;
        orbit.axes(x,z);
        scene.facingActor(7,7,"hero",x,z);
        facing &= !orbit.facesLeft(scene.items.back());
        scene.facingActor(7,7,"hero",-x,-z);
        facing &= orbit.facesLeft(scene.items.back());
        orbit.rotate(1);
        for(int i=0;i<20;++i)orbit.step();
    }
    std::printf("Projected facing at four headings %s\n",facing?"PASS":"FAIL");
    bool passed=front>40&&back<front*.15f&&drift==0&&centered&&facing;
    std::printf("%s hero pixels changed in front %d, behind %d, subpixel pan %d\n",
                passed?"PASS":"FAIL",front,back,drift);
    renderer.close();
    CloseWindow();
    return passed?0:1;
}
