#pragma once
// Shared by the village and generated worlds. A sampleable depth texture
// lets the compositor distinguish silhouettes from ordinary paint changes.
#include "raylib.h"
#include "rlgl.h"
#ifdef __EMSCRIPTEN__
#include <GLES3/gl3.h>
#define ISO_GLSL "#version 300 es\nprecision highp float;\nprecision highp sampler2D;\n"
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#define ISO_GLSL "#version 330\n"
#endif

namespace iso {
inline RenderTexture2D depthTarget(int w,int h){
    RenderTexture2D sceneBuffer{};
    sceneBuffer.id=rlLoadFramebuffer();
    sceneBuffer.texture={rlLoadTexture(nullptr,w,h,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,1),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    // Request an explicitly sized depth format on WebGL 2 as well as OpenGL.
    unsigned depth=0;
    glGenTextures(1,&depth);
    glBindTexture(GL_TEXTURE_2D,depth);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,0);
    sceneBuffer.depth={depth,w,h,1,19};
    rlFramebufferAttach(sceneBuffer.id,sceneBuffer.texture.id,RL_ATTACHMENT_COLOR_CHANNEL0,RL_ATTACHMENT_TEXTURE2D,0);
    rlFramebufferAttach(sceneBuffer.id,depth,RL_ATTACHMENT_DEPTH,RL_ATTACHMENT_TEXTURE2D,0);
    if(!rlFramebufferComplete(sceneBuffer.id))TraceLog(LOG_FATAL,"Incomplete scene framebuffer");
    rlDisableFramebuffer();
    SetTextureFilter(sceneBuffer.texture,TEXTURE_FILTER_POINT);
    return sceneBuffer;
}
}
