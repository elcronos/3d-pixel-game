#include "raylib.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif
void probe(){
    BeginDrawing();
    ClearBackground(DARKGREEN);
    BeginMode3D(Camera3D{{4,5,7},{0,0,0},{0,1,0},8,CAMERA_ORTHOGRAPHIC});
    DrawCube({0,0,0},3,2,1,GOLD);
    EndMode3D();
    DrawText("Wick & Weir    /    render check",30,40,24,RAYWHITE);
    EndDrawing();
}
int main(){
    InitWindow(640,360,"Wick & Weir");
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(probe,0,1);
#else
    for(int n=0;n<8;n++)probe();
    TakeScreenshot("probe.png");
    CloseWindow();
#endif
}
