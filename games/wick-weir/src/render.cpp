#include "app.hpp"
#include "scenery.hpp"
#include "rlgl.h"
#include "raymath.h"
#include "iso/depth.hpp"
#define GLSL ISO_GLSL

namespace ww {
static Shader paint,cutout,ink;
static RenderTexture2D sceneBuffer,finished;
static Texture2D atlas;
static const char* vertex=GLSL R"(
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp, matModel;
out vec2 uv;
out vec4 tint;
out vec3 world;
void main(){
    world=(matModel*vec4(vertexPosition,1.)).xyz;
    tint=vertexColor;uv=vertexTexCoord;
    gl_Position=mvp*vec4(vertexPosition,1.);
})";
static const char* surface=GLSL R"(
in vec3 world;
in vec2 uv;
in vec4 tint;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 lamp,beacon;
uniform vec3 daylight;
uniform float welcome;
float light(vec3 d,float size){
    float f=max(0.,1.-dot(d,d)/size);
    return f*f;
}
void main(){
    vec4 c=texture(texture0,uv)*tint;
    if(c.a<.10)discard;
    float f=lamp.w*light(world-lamp.xyz,10.)+beacon.w*light(world-beacon.xyz,19.);
    f+=welcome*light(world-vec3(-3.9,0.55,-0.8),4.);
    vec3 amber=(vec3(1.0,.6,.12)-c.rgb*vec3(.38,.32,.09))*.50;
    finalColor=vec4(c.rgb*daylight+amber*floor(f*10.+.5)*.10,c.a);
})";
static const char* masked=GLSL R"(
in vec2 uv;
in vec4 tint;
out vec4 finalColor;
uniform sampler2D texture0;
void main(){
    vec4 c=texture(texture0,uv)*tint;
    if(c.a<.5)discard;
    finalColor=c;
})";
static const char* compositor=GLSL R"(
in vec2 uv;
out vec4 finalColor;
uniform sampler2D texture0,zmap;
uniform vec2 px, lines;
uniform vec4 hero;
uniform vec3 glow;
uniform float pulse;
float depth(vec2 pos){return texture(zmap,pos).r*100.;}
void main(){
    vec3 c=texture(texture0,uv).rgb;
    float d=depth(uv);
    float north=depth(uv+vec2(0.,px.y))-d;
    float west=depth(uv-vec2(px.x,0.))-d;
    float south=depth(uv-vec2(0.,px.y))-d;
    float east=depth(uv+vec2(px.x,0.))-d;
    float edge=max(max(west,east),max(north,south));
    float dark=smoothstep(.35,1.05,edge)*lines.x;
    float shine=smoothstep(.62,1.6,max(north,west))*(1.-smoothstep(.24,.6,max(east,south)))*lines.y;
    c=mix(c,c*vec3(.39,.43,.51)+vec3(.04,.04,.07),dark*.89);
    c+=shine*vec3(.185,.14,.069);
    vec2 dt=(uv-glow.xy)*vec2(1.77778,1.);
    float g=max(0.,1.-length(dt)*12.);
    c+=vec3(.35,.19,.04)*glow.z*g*g;
    vec2 v=uv-.5;
    c*=1.-.22*dot(v,v);
    c=mix(c,vec3(1.,.82,.45),pulse);
    // Only show the small locator when both the body and hat are obscured.
    vec2 mark=(uv-hero.xy)*vec2(640.,360.)-vec2(0.,31.);
    if(abs(mark.x)+abs(mark.y)<5.5 && depth(hero.xy)<hero.z-.32 &&
       depth(hero.xy+vec2(0.,.027))<hero.w-.32) {
        c=abs(mark.x)+abs(mark.y)<3.7?vec3(1.,.94,.63):vec3(.23,.14,.16);
    }
    finalColor=vec4(c,1.);
})";

static void f1(Shader s,const char* name,float v){SetShaderValue(s,GetShaderLocation(s,name),&v,SHADER_UNIFORM_FLOAT);}
static void f2(Shader s,const char* name,Vector2 v){SetShaderValue(s,GetShaderLocation(s,name),&v,SHADER_UNIFORM_VEC2);}
static void f3(Shader s,const char* name,Vector3 v){SetShaderValue(s,GetShaderLocation(s,name),&v,SHADER_UNIFORM_VEC3);}
static void f4(Shader s,const char* name,Vector4 v){SetShaderValue(s,GetShaderLocation(s,name),&v,SHADER_UNIFORM_VEC4);}
void initializeGraphics(){
    paint=LoadShaderFromMemory(vertex,surface);
    ink=LoadShaderFromMemory(vertex,compositor);
    cutout=LoadShaderFromMemory(vertex,masked);
    if(paint.id==rlGetShaderIdDefault()||ink.id==rlGetShaderIdDefault()||cutout.id==rlGetShaderIdDefault())
        TraceLog(LOG_FATAL,"Could not create Wick & Weir shaders");
    atlas=LoadTexture("assets/actors.png");
    app.title=LoadFontEx("assets/fonts/BreeSerif.ttf",128,nullptr,95);
    app.body=LoadFontEx("assets/fonts/Lato.ttf",64,nullptr,95);
    SetTextureFilter(app.title.texture,TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(app.body.texture,TEXTURE_FILTER_BILINEAR);
    rlSetClipPlanes(.1,100.1);
}
void releaseGraphics(){
    unloadScene();
    if(sceneBuffer.id)UnloadRenderTexture(sceneBuffer);
    if(finished.id)UnloadRenderTexture(finished);
    UnloadShader(paint);UnloadShader(cutout);UnloadShader(ink);
    UnloadTexture(atlas);UnloadFont(app.body);UnloadFont(app.title);
}
static void ensureBuffer(int w,int h){
    if(sceneBuffer.texture.width==w && sceneBuffer.texture.height==h)return;
    if(sceneBuffer.id)UnloadRenderTexture(sceneBuffer);
    if(finished.id)UnloadRenderTexture(finished);
    finished={};
    sceneBuffer={};
    sceneBuffer=iso::depthTarget(w,h);
}
V View::worldToDisplay(V p,float y)const{
    float scale=box.width/span;
    return {box.x+box.width*.5f+dot(p-center,right)*scale,
            box.y+box.height*.5f+(dot(p-center,down)*sinf(pitch)-y*cosf(pitch))*scale};
}
V View::cursorWorld(V p)const{
    V d=p-V{box.x+box.width*.5f,box.y+box.height*.5f};
    return center+(right*d.x+down*(d.z/sinf(pitch)))*(span/box.width);
}
void View::update(const Layout& h,bool small,Screen s,float end){
    bool half=small||h.w<640||h.h<360;
    bw=half?320:640;bh=half?180:360;
    int zoom=std::min(h.w/bw,h.h/bh);
    int w=bw*zoom,y=bh*zoom;
    if(!zoom){w=16*std::max(1,std::min(h.w/16,h.h/9));y=w*9/16;}
    box={float((h.w-w)/2),float((h.h-y)/2),float(w),float(y)};
    if(raw||!low){bw=w;bh=y;}
    right={cosf(yaw),-sinf(yaw)};down={sinf(yaw),cosf(yaw)};
    span=s==Screen::Title?24.5f:25.f;
    // Frame the chimney and first cup together while approaching the brook.
    float porch=app.g.save.area==0?std::clamp(1.f-dist(follow,{-2,1})*.17f,0.f,1.f):0.f;
    center=follow-down*(1.32f+porch*1.34f)+right*(.34f+porch*.85f);
    if(s==Screen::Title)center={1.15f,-3.25f};
    if(s==Screen::Finale||s==Screen::End){
        span+=std::min(end,6.f)*1.5f; center=follow-down*(2.f+end*.18f)+right*std::min(end*.72f,2.45f);
    }
    float px=span/bw,sy=sinf(pitch);
    // The aim and eye move as one along the camera basis. Leave physics continuous.
    if(snap&&!raw){
        float r=dot(center,right),u=dot(center,down)*sy;
        center=center+right*(std::round(r/px)*px-r)+down*((std::round(u/px)*px-u)/sy);
    }
    if(kick>0)center=center+right*(px*roundf(sinf(clock*95)*kick*15))+down*(px*roundf(cosf(clock*81)*kick*13)/sy);
    V eye=center+down*(40*cosf(pitch));
    cam={{eye.x,40*sy,eye.z},{center.x,0,center.z},{0,1,0},span*9/16,CAMERA_ORTHOGRAPHIC};
}
static Vector3 at(V p,float y=0){return {p.x,y,p.z};}
static void disk(V p,float y,float a,float b,float h,int color,int sides=10){
    DrawCylinder(at(p,y),b,a,h,sides,rgb(color));
}
static void ring(V p,float y,float r,float size,Color c,int n=34,int skip=0){
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r,c.g,c.b,c.a);
    for(int i=0;i<n;i++){
        if(skip&&i%skip==0)continue;
        float a=i*2*PI/n,b=(i+1)*2*PI/n;
        V x{cosf(a),sinf(a)},z{cosf(b),sinf(b)};
        for(V q:{p+x*r,p+z*r,p+x*(r+size),p+x*(r+size),p+z*r,p+z*(r+size)})rlVertex3f(q.x,y,q.z);
    }
    rlEnd();
}
static void shadow(V p,float radius){
    for(int i=0;i<3;i++){
        float r=radius*(1.f-i*.18f);
        DrawCylinder(at(p,.026f+.003f*i),r,r,.003f,14,rgb(0x2b263b,50+15*i));
    }
}
static void spark(V p,float y,float s,Color c){
    DrawCube(at(p,y),.05f,s,.05f,c);
    DrawCube(at(p,y),s*.82f,.05f,s*.82f,c);
}
enum class SpritePlane { Facing, Upright };
static void sprite(const View& v,V p,float y,int col,int row,float w,Color c=WHITE,bool flip=false,
                   SpritePlane plane=SpritePlane::Facing){
    float u0=(48*col+.08f)/atlas.width,u1=(48*(col+1)-.08f)/atlas.width;
    float t0=(48*row+.08f)/atlas.height,t1=(48*(row+1)-.08f)/atlas.height;
    if(flip)std::swap(u0,u1);
    // Keep the lamplighter vertically above their feet near walls. Compensate
    // for orthographic foreshortening so the projected sprite stays identical.
    const bool upright=plane==SpritePlane::Upright;
    const float lean=upright?0.f:sinf(pitch),rise=upright?1.f/cosf(pitch):cosf(pitch);
    auto vert=[&](float x,float h,float u,float t){
        V pos=p+v.right*x-v.down*(h*lean);
        rlTexCoord2f(u,t);rlVertex3f(pos.x,y+h*rise,pos.z);
    };
    rlSetTexture(atlas.id);
    rlBegin(RL_QUADS);
    rlColor4ub(c.r,c.g,c.b,c.a);
    vert(-w/2,w,u0,t0);vert(-w/2,0,u0,t1);vert(w/2,0,u1,t1);vert(w/2,w,u1,t0);
    rlEnd();rlSetTexture(0);
}
static void furniture(const Game& g,const View& v){
    float t=v.clock;
    for(int i=0;i<int(g.level.gates.size());i++){
        auto gate=g.level.gates[i]; V p=gate.socket;
        if(dist(p,g.player)>20)continue;
        bool lit=g.open(i);
        int gem=g.guarded(i)?0xfb6859:lit?0x79ffca:0xffce58;
        shadow(p,.84f);
        disk(p,.01f,.73f,.67f,.17f,0x564151,8);
        disk(p,.18f,.66f,.61f,.10f,0xe19a4b,8);
        disk(p,.28f,.56f,.35f,.28f,0x9a5344,8);
        disk(p,.54f,.34f,.6f,.24f,0xc56f34,8);
        disk(p,.78f,.64f,.62f,.12f,0xf7bc5b,8);
        disk(p,.90f,.56f,.54f,.03f,0x683943,8);
        ring(p,.94f,.39f,.082f,rgb(gem),24);
        for(int j=0;j<4;j++){
            float a=PI*j*.5f;
            V s=p+V{cosf(a),sinf(a)}*.54f;
            disk(s,.83f,.115f,.1f,.32f,0x8b5341,6);
            disk(s,1.14f,.116f,.04f,.17f,gem,6);
        }
        ring(p,.025f,.85f,.072f,rgb(gem),32,4);
        if(!lit){
            disk(p,1.83f+sinf(t*3)*.07f,0,.16f,.23f,gem,4);
            disk(p,2.06f+sinf(t*3)*.07f,.16f,0,.23f,0xfff3af,4);
        }
    }
    V b=g.level.beacon;
    if(dist(g.player,b)<22){
        shadow(b,1.25f);
        for(int i=0;i<3;i++)disk(b,i*.19f,1.12f-i*.14f,1.08f-i*.14f,.19f,i%2?0xa28477:0xffd998,8);
        disk(b,.57f,.65f,.43f,1.05f,0x685574,8);
        disk(b,.61f,.64f,.62f,.13f,0xd69a57,8);
        disk(b,1.3f,.68f,.84f,.45f,0xae6346);
        disk(b,1.73f,.86f,.87f,.15f,0xffc260);
        for(int i=0;i<6;i++){
            V q=b+V{cosf(i*PI/3),sinf(i*PI/3)}*.71f;
            disk(q,1.86f,.11f,0,.58f,0xffbc50,6);
        }
        if(g.lit()){
            for(int i=0;i<7;i++){
                float a=i*2*PI/7;
                V q=b+V{cosf(a),sinf(a)}*.27f;
                disk(q,1.88f,.32f,0,1.12f+.34f*sinf(6*t+i),i%2?0xff762a:0xffbb2e,6);
            }
            disk(b,1.9f,.42f,0,1.85f+.18f*sinf(t*8),0xfff49c);
            for(int i=0;i<11;i++)spark(b+V{sinf(i*8+t),cosf(i*8+t)}*.5f,2+fmodf(t+i*.72f,3.1f),.12f,rgb(0xffe678));
        }else spark(b,2.48f+.16f*sinf(t*3),.74f,rgb(0xffef91));
    }
    V e=g.level.exit;
    if(dist(g.player,e)<22){
        shadow(e,.58f);
        if(g.save.area==2){
            disk(e,0,.85f,.66f,.36f,0x574352);
            disk(e,.36f,.16f,.12f,.74f,0x933b2e);
            disk(e,1.1f,.41f,.33f,.22f,0xffc55b);
            disk(e,1.32f,.24f,.21f,.5f,0xb4352b);
            disk(e,1.82f,.29f,.23f,.16f,0xffd376);
            disk(e,1.98f,.068f,.068f,1.38f,0xffd699);
        }else{
            DrawCube(at(e,.86f),.22f,1.7f,.22f,rgb(0x703b33));
            DrawCube(at(e,1.42f),1.52f,.69f,.3f,rgb(0x8c5237));
            DrawCube(at(e,1.43f),1.36f,.48f,.32f,rgb(0xffdc90));
            for(float z:{-.2f,.2f})DrawCube(at(e+V{0,z},1.43f),.36f,.3f,.1f,rgb(0xaf5131));
        }
        if(g.lit())spark(e,3.f+.1f*sinf(t*3),.5f,rgb(0xfffcab));
    }
    V p=g.level.collectible;
    if(!g.collected()&&dist(g.player,p)<21){
        shadow(p,.45f);
        float y=.8f+.12f*sinf(3*t);
        for(int i=0;i<8;i++){
            V q=p+v.right*((i-3.5f)*.08f);
            float w=.07f*std::min(i+1,8-i);
            DrawCube(at(q,y+i*.08f),w*2,.17f,.19f,rgb(i%2?0xffdf43:0xffac24));
            DrawCube(at(q+v.down*.13f,y+i*.08f),.1f,.09f,.14f,rgb(0xfff8b3));
        }
        ring(p,.04f,.67f,.07f,rgb(0xffda56),16,2);
        spark(p-v.right*.42f,y+.9f,.25f,WHITE);
    }
}
static void actors(const Game& g,const View& v,const Input& aim,bool preview){
    float t=v.clock;
    if(preview&&g.lamp==Lamp::Hand){
        Landing land=g.preview(aim);
        bool socket=land.socket>=0;
        Color c=rgb(g.guarded(land.socket)?0xff6758:socket?0x91ffe1:0xfff1a9);
        float h=socket?1.38f:.075f;
        float radius=socket?.68f:.49f;
        ring(land.pos,h-.011f,radius-.065f,.235f,rgb(0x483042),32,4);
        ring(land.pos,h,radius,.125f,c,32,4);
        if(socket){
            for(int j=0;j<4;j++){
                float a=j*PI*.5f+t*.78f;
                V q=land.pos+V{cosf(a),sinf(a)}*(radius+.2f);
                disk(q,h,.108f,.018f,.22f,g.guarded(land.socket)?0xff7356:0x83ffcc,4);
            }
        }
        for(int j=1;j<11;j++){
            float a=j/11.f;
            V p=g.player+(land.pos-g.player)*a;
            float s=(j+int(t*9))%4==0?.163f:.105f;
            float y=1+(h-1)*a+sinf(a*PI)*1.65f;
            DrawCube(at(p,y-.064f),s+.034f,s,s+.034f,rgb(0x653944));
            DrawCube(at(p,y),s,s,s,c);
        }
    }
    shadow(g.player,.49f);
    if(g.lamp==Lamp::Ground){shadow(g.light,.29f);ring(g.light,.06f,.55f+.13f*sinf(t*6),.06f,rgb(0xffd05b));}
    for(auto& m:g.swarms){
        if(dist(m.pos,g.player)>18)continue;
        if(m.mood==Mood::Turn){
            ring(m.pos,.1f,1.1f,.066f,rgb(0xff8166),20,4);
            spark(m.pos+m.dir*.86f,2.15f,.4f,rgb(0xffe590));
            V side={-m.dir.z,m.dir.x};
            for(int j=1;j<6;j++){
                V p=m.pos+m.dir*(1.8f-j*.11f);
                for(float k:{-1.f,1.f})DrawCube(at(p+side*(k*j*.10f),1.22f),.19f,.18f,.19f,rgb(0xff9b58));
            }
        }
    }
    auto& a=g.creature;
    if(g.level.hasCreature){
        if(a.windup>0||a.splash>0){
            ring(a.target,.08f,2.26f,.10f,rgb(0xff5547));
            ring(a.target,.10f,.15f+2.08f*std::min(1.f,a.windup),.065f,rgb(0xffe996),24,4);
            if(a.splash>0)for(int i=0;i<9;i++)spark(a.target+V{cosf(i*7.f),sinf(i*7.f)}*1.48f,1.02f,.53f,rgb(0xc4ffed));
        }
        ring(a.pos,-.26f,.88f,.08f,rgb(0x88d7ce));
    }
    if(g.lamp==Lamp::Recall||g.lamp==Lamp::Flying){
        V d=norm(g.light-g.player)*(g.lamp==Lamp::Recall?1.f:-1.f);
        for(int i=1;i<5;i++)spark(g.light+d*(i*.20f),g.lightY+.16f-.027f*i,.28f-i*.04f,
            g.lamp==Lamp::Recall?rgb(0x97ffed):rgb(0xffc145));
    }
    BeginShaderMode(cutout);
    const int k=int(t*10);
    for(auto& m:g.swarms){
        if(dist(m.pos,g.player)>18)continue;
        for(int j=0;j<6;j++){
            float angle=j*2.4f+t*(m.mood==Mood::Turn?1.f:m.mood==Mood::Feed?.76f:3.2f);
            V p=m.pos+V{cosf(angle),sinf(angle)}*(.55f+.26f*sinf(j*5));
            if(m.mood==Mood::Turn)p=p+m.dir*(.85f-m.timer)*.63f;
            float hover=m.mood==Mood::Feed?.32f:.82f;
            sprite(v,p,hover+.29f*sinf(t*5+j),4+(k+j)%4,8,1.65f,
                m.mood==Mood::Turn?rgb(0xffc897):m.mood==Mood::Feed?rgb(0xffdda1):WHITE,dot(m.dir,v.right)<0);
        }
    }
    if(g.level.hasCreature)sprite(v,a.pos,-.22f,(a.windup>0?12:a.splash>0?16:8)+k%4,8,2.65f);
    if(g.lamp!=Lamp::Hand)
        sprite(v,g.light,g.lamp==Lamp::Ground?.04f:g.lamp==Lamp::Socket?.95f:g.lightY,k%4,8,2.28f,g.dim>0?rgb(0x9482b0):WHITE);
    float angle=atan2f(dot(g.facing,v.right),dot(g.facing,v.down));
    int dir=(int(roundf(angle*4/PI))+8)%8;
    int col=(k/6)%2,step=std::min(2,int(app.poseClock*11));
    if(g.pose==Pose::Walk)col=2+k%6;
    if(g.pose==Pose::Dash)col=11+step;
    if(g.pose==Pose::Recall)col=14+step;
    if(g.pose==Pose::Throw)col=8+step;
    if(g.lamp==Lamp::Hand)col+=17;
    Color tint=g.dim>0?rgb(0xb59cda):g.health<3&&g.invulnerable>0&&k%2?rgb(0xff9884):WHITE;
    sprite(v,g.player,.04f,col,dir,2.f,tint,false,SpritePlane::Upright);
    EndShaderMode();
}
void App::drawWorld(){
    auto& v=view;
    bool home=(screen==Screen::Finale||screen==Screen::End);
    if(scene!=g.save.area){scene=g.save.area;buildScene(g.level);}
    ensureBuffer(v.bw,v.bh);
    BeginTextureMode(sceneBuffer);
    ClearBackground(rgb(0x328998));
    BeginMode3D(v.cam);
    float lightPower=g.dim>0?.12f:1.f+.08f*sinf(v.clock*6);
    V lamp=g.light;
    if(g.lamp==Lamp::Hand)lamp=lamp+v.right*(dot(g.facing,v.right)<-.2f?-.43f:.43f);
    f4(paint,"lamp",{lamp.x,.56f,lamp.z,lightPower});
    f4(paint,"beacon",{g.level.beacon.x,1,g.level.beacon.z,g.lit()?1.35f:0.f});
    f1(paint,"welcome",g.save.area==0?1.f:0.f);
    float twilight=g.save.area*.12f;
    if(home)twilight=std::max(0.f,.5f-finale*.12f);
    f3(paint,"daylight",{1-twilight,1-twilight*.81f,1-twilight*.18f});
    drawScene(g,paint,home?finale:v.clock);
    furniture(g,v);
    actors(g,v,aim(),screen==Screen::Play&&!v.noUI);
    for(int i=0;i<(v.bw==320?16:36);i++){
        float a=v.clock*.45f+i*3.45f;
        V p{fmodf(3276+i*11.7f+v.center.x,26.f),fmodf(3276+i*7.2f+v.center.z,26.f)};
        p=v.center+V{13-p.x+.45f*sinf(a),13-p.z+.52f*cosf(a)};
        float s=.032f+.034f*(1+cosf(3*a));
        DrawCube(at(p,1.5f+sinf(a)),s,s,s,rgb(0xfff1a3));
    }
    if(home){
        for(int i=0;i<22;i++){
            float t=finale-i*.21f;
            if(t<=0)continue;
            V p=g.player+V{cosf(i*7.3f)*(2+i*.52f),sinf(i*7.3f)*(2+i*.52f)};
            spark(p,t*.8f+.52f,.46f,rgb(0xffea79));
        }
    }
    EndMode3D();
    EndTextureMode();
    Rectangle src{0,0,float(v.bw),-float(v.bh)};
    Texture2D presented=sceneBuffer.texture;
    if(!v.raw){
        if(!finished.id)finished=LoadRenderTexture(v.bw,v.bh);
        BeginTextureMode(finished);
        BeginShaderMode(ink);
        SetShaderValueTexture(ink,GetShaderLocation(ink,"zmap"),sceneBuffer.depth);
        f2(ink,"px",{1.f/v.bw,1.f/v.bh});
        f2(ink,"lines",{float(v.outlines),float(v.highlights)});
        auto uv=[&](V p,float height){V q=v.worldToDisplay(p,height);return V{(q.x-v.box.x)/v.box.width,1-(q.z-v.box.y)/v.box.height};};
        constexpr float bodyY=.85f;
        V hp=uv(g.player,bodyY),lp=uv(lamp,g.lamp==Lamp::Hand?.43f:g.lightY+.16f);
        // The upright hat is closer to the camera than the body. Compare each
        // occlusion sample to its own depth so the sprite cannot hide itself.
        float bodyDepth=39.9f-dot(g.player-v.center,v.down)*cosf(pitch)-bodyY*sinf(pitch);
        float hatDepth=bodyDepth-.027f*(v.span*9.f/16.f)*tanf(pitch);
        f4(ink,"hero",{hp.x,hp.z,bodyDepth,hatDepth});
        f3(ink,"glow",{lp.x,lp.z,lightPower});
        f1(ink,"pulse",home?std::max(0.f,.78f-finale*1.55f):std::min(.82f,g.transition*1.3f));
        DrawTextureRec(sceneBuffer.texture,src,{0,0},WHITE);
        EndShaderMode();EndTextureMode();presented=finished.texture;
    }
    // Everything after this point is in device pixels, independent of scene resolution.
    rlMatrixMode(RL_PROJECTION);rlLoadIdentity();rlOrtho(0,hud.w,hud.h,0,0,1);
    rlMatrixMode(RL_MODELVIEW);rlLoadIdentity();
    DrawTexturePro(presented,src,v.box,{0,0},0,WHITE);
}
}
