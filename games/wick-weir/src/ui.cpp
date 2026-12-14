#include "app.hpp"
#include <bit>
namespace ww {
using S=Screen;
static Color ivory=rgb(0xfff2c8),gold=rgb(0xffc56a),mint=rgb(0x99e3c1),wood=rgb(0x643535),deep=rgb(0x102d33),dim=rgb(0xacc3b7);
void Layout::fit(S s,bool touch){
    w=std::max(1,GetRenderWidth());h=std::max(1,GetRenderHeight());
    float width=w-l-right,height=h-t-bottom;
    portrait=h>w;
    scale=std::min(width/(touch?785:900),height/(touch?522:560));
    float u=scale;
    cx=l+width/2;cy=t+height/2;
    if(s==S::Title)cx+=std::max(0.f,std::min(.214f*width,width*.5f-218*u));
    halfW=(s==S::Help?346:s==S::End||s==S::Retry?247:198)*u;
    halfH=(s==S::Confirm?153:s==S::Retry?171:s==S::End?213:s==S::Settings?211:243)*u;
    rowDY=(s==S::Pause?68:69)*u;
    float y=cy+(s==S::Pause?-112:s==S::Settings?-76:s==S::End?72:s==S::Retry?36:s==S::Help?184:s==S::Confirm?27:-27)*u;
    for(int i=0;i<6;i++)rows[i]={cx,y+rowDY*i,rowDY*.453f};
    float k=touch?std::min(std::max(u,dpi*.91f),height/300):u;
    float r=std::min(58*k,height*.168f);
    stick={l+r*1.59f,h-bottom-1.52f*r,r};
    lantern={w-right-r*1.29f,h-bottom-r*1.28f,r*.77f};
    dash={lantern.x-r*1.53f,lantern.y+r*.36f,r*.57f};
    interact={lantern.x-r*.39f,lantern.y-r*1.48f,r*.60f};
    float a=touch?std::max(23*dpi,29*u):24*u;
    pause={w-right-1.38f*a,t+a*1.36f,a};
    rightBtn={pause.x-2.36f*a,pause.y,a};
    left={rightBtn.x-2.27f*a,pause.y,a};
}
static void label(const std::string& str,float x,float y,float size,Color color,bool title=false,float maxWidth=9999){
    Font font=title?app.title:app.body;
    float space=title?size*.005f:size*.013f;
    float width=MeasureTextEx(font,str.c_str(),size,space).x;
    float factor=width>maxWidth?maxWidth/width:1;
    DrawTextEx(font,str.c_str(),{roundf(x-width*factor*.5f),roundf(y-size*factor*.52f)},size*factor,space*factor,color);
}
static void rect(float x,float y,float w,float h,Color c,float corner=.22f){
    DrawRectangleRounded({x-w/2,y-h/2,w,h},corner,8,c);
}
static void line(V a,V b,float w,Color c){DrawLineEx({a.x,a.z},{b.x,b.z},w,c);}
static void gem(float x,float y,float r,Color c){
    DrawPoly({x,y},4,r,0,c);
}
static void lampIcon(float x,float y,float s,Color col){
    DrawRing({x,y-9*s},4*s,6*s,180,360,20,col);
    rect(x,y,16*s,19*s,col);
    rect(x,y,11*s,13*s,deep);
    rect(x,y-9*s,20*s,3*s,col);rect(x,y+10*s,20*s,3*s,col);
    gem(x,y+s,5*s,col);
}
static void decoration(float x,float y,float u){
    for(int side:{-1,1}){
        float k=side*u;
        line({x+22*k,y},{x+87*k,y},u*1.5f,gold);
        gem(x+97*k,y,4*u,gold);
        gem(x+34*k,y,4*u,ivory);
    }
    lampIcon(x,y,u*1.34f,gold);
}
static void roundel(Button b,Color c,bool held){
    auto [x,y,r]=b;
    DrawCircleV({x,y+r*.07f},r,rgb(0x142022,131));
    DrawCircleV({x,y},r,Fade(c,.86f));
    DrawCircleV({x,y},r*.94f,held?wood:rgb(0x122e33,234));
    DrawRing({x,y},r*.84f,r*.855f,0,360,42,Fade(c,.42f));
}
static void handset(App& a){
    auto& h=a.hud;auto& c=a.controls;
    auto s=h.stick;float u=h.scale;
    if(c.pad.owner>=0){s.x=c.pad.origin.x;s.y=c.pad.origin.y;}
    DrawCircleV({s.x,s.y},s.r,rgb(0x092627,122));
    DrawRing({s.x,s.y},s.r*.94f,s.r,0,360,44,Fade(ivory,.7f));
    for(int i=0;i<4;i++){
        float t=i*PI/2;
        gem(s.x+s.r*.78f*cosf(t),s.y+s.r*.78f*sinf(t),.075f*s.r,Fade(ivory,.72f));
    }
    V cap=V{s.x,s.y}+V{c.pad.axis.x,c.pad.axis.y}*(s.r*.62f);
    DrawCircleV({cap.x,cap.z},s.r*.43f,Fade(ivory,.88f));
    DrawRing({cap.x,cap.z},s.r*.32f,s.r*.34f,0,360,30,Fade(wood,.48f));
    Button l=h.lantern,d=h.dash,i=h.interact;
    bool out=a.g.lamp!=Lamp::Hand;
    roundel(l,out?mint:gold,c.aimId>=0);roundel(i,mint,c.action.interact);
    roundel(d,a.g.dashCooldown>0?dim:ivory,a.g.pose==Pose::Dash);
    lampIcon(l.x,l.y-l.r*.18f,l.r*.029f,out?mint:gold);
    label(out?"Recall":"Lantern",l.x,l.y+l.r*.42f,l.r*.405f,ivory);
    label("Interact",i.x,i.y,i.r*.45f,ivory,false,1.59f*i.r);
    label("Dash",d.x,d.y,d.r*.51f,ivory);
    if(a.g.dashCooldown>0)DrawRing({d.x,d.y},d.r*.76f,d.r*.88f,-90,270-360*a.g.dashCooldown,45,gold);
    for(int side:{-1,1}){
        Button b=side==-1?h.left:h.rightBtn;
        roundel(b,ivory,false);
        for(int k:{-1,1}){
            line({b.x+side*b.r*.23f,b.y},{b.x-side*b.r*.12f,b.y+k*b.r*.34f},4*u,ivory);
        }
    }
    if(c.drag){
        V p=c.aimFrom+norm(c.aimTo-c.aimFrom)*std::min(l.r*1.44f,dist(c.aimFrom,c.aimTo));
        line(c.aimFrom,p,3*u,gold);gem(p.x,p.z,8*u,gold);
    }
}
static void hudPlay(App& a){
    auto& h=a.hud;auto& g=a.g;float u=h.scale;
    auto& c=a.controls;
    float x=h.l+133*u,y=h.t+48*u;
    rect(x,y,231*u,69*u,rgb(0x102e32,232),.35f);
    lampIcon(x-88*u,y,1.68f*u,g.dim>0?dim:gold);
    label(g.level.name,x+18*u,y-12*u,27*u,ivory,true,167*u);
    for(int i=0;i<3;i++){
        float xx=x+(i*18-41)*u;
        gem(xx,y+14*u,7*u,i<g.health?rgb(0xff7b52):rgb(0x526366));
    }
    label(TextFormat("%d / 3 lit",std::popcount(g.save.beacons)),x+46*u,y+14*u,18*u,mint);
    if(g.collected())gem(x+98*u,y+14*u,8*u,gold);
    if(a.notice>0){
        rect(x,y+53*u,192*u,31*u,rgb(0x102e32,224),.45f);
        label(a.storage.available?"Checkpoint saved":"Session save only",x,y+53*u,20*u,ivory);
    }
    if(c.touch)handset(a);
    Button p=h.pause;
    roundel(p,ivory,false);
    for(int i:{-1,1})rect(p.x+i*.145f*p.r,p.y,p.r*.146f,p.r*.63f,ivory);
    std::string msg=g.messageTime>0?g.message:g.hint();
    float available=c.touch?std::min(450*u,2*std::min(h.cx-h.stick.x-h.stick.r-15*u,h.dash.x-h.dash.r-h.cx-15*u)):548*u;
    float font=std::max(23.f*u,std::min(14*h.dpi,28*u));
    bool compact=c.touch&&available<308*u;
    if(compact)available=std::min(h.w-h.l-h.right-20*u,472*u);
    float w=std::min(available,MeasureTextEx(a.body,msg.c_str(),font,.013f*font).x+82*u);
    float yy=compact?h.t+125*u:h.h-h.bottom-(c.touch?48:67)*u;
    rect(h.cx,yy,w,48*u,rgb(0x0f282e,237),.7f);
    V d=g.objective()-g.player;
    V arrow=norm({dot(d,a.view.right),dot(d,a.view.down)*sinf(pitch)}),r={-arrow.z,arrow.x};
    V center{h.cx-w/2+27*u,yy};
    if(len(d)>.45f){
        for(int i:{1,-1})line(center-arrow*6*u+r*(i*8*u),center+arrow*9*u,4*u,gold);
    }else gem(center.x,center.z,8*u,gold);
    label(msg,h.cx+14*u,yy,font,ivory,false,w-64*u);
    if(!c.touch&&u/h.dpi<.88f){
        rect(h.cx,h.h-21*u,676*u,37*u,rgb(0x0a2328,228),.5f);
        label("WASD   Move     J   Lantern     E   Interact     Esc   All controls",
              h.cx,h.h-21*u,23*u,ivory,false,650*u);
    }else if(!c.touch){
        rect(h.cx,h.h-21*u,775*u,31*u,rgb(0x0a2328,220),.5f);
        label("WASD / Arrows   Move       Space   Dash       E   Interact       J / Click   Throw or recall       Q R   Turn       Esc   Pause",
            h.cx,h.h-21*u,17.5f*u,ivory,false,754*u);
    }else if(g.save.area==0&&g.time<13&&g.save.gates==0){
        float width=std::min(420*u,available);
        float tip=compact?yy+51*u:yy-53*u;
        rect(h.cx,tip,width,42*u,rgb(0x0c3437,226),.6f);
        label("Left stick to move   /   Drag Lantern to aim",h.cx,tip,22*u,mint,false,width-20*u);
    }
}
void App::drawUI(){
    auto& h=hud;float u=h.scale,x=h.cx,y=h.cy;
    if(h.portrait){
        DrawRectangle(0,0,h.w,h.h,deep);
        decoration(x,y-92*u,u*1.55f);
        label("Turn your device",x,y,66*u,ivory,true);
        label("Play in landscape. Your journey is paused.",x,y+84*u,40*u,mint);
        return;
    }
    if(screen==S::Play){hudPlay(*this);return;}
    if(screen==S::Finale){
        float yy=h.h-64*u;
        rect(x,yy,438*u,61*u,Fade(deep,.90f));
        label(finale<2.1f?"The hilltop bell rings.":"One by one, the windows glow.",x,yy,29*u,ivory,true);
        return;
    }
    bool main=screen==S::Title;
    if(!main)DrawRectangle(0,0,h.w,h.h,rgb(0x051e26,123));
    float w=h.halfW*2,b=h.halfH*2,top=y-h.halfH;
    rect(x,y+5*u,w+6*u,b+6*u,rgb(0x0c2626,152),.115f);
    rect(x,y,w,b,rgb(0x102d31,247),.11f);
    DrawRectangleRoundedLinesEx({x-w/2+6*u,top+6*u,w-12*u,b-12*u},.09f,12,1.55f*u,rgb(0xc8985b));
    std::vector<std::string> labels;
    auto heading=[&](const char* str){label(str,x,top+59*u,48*u,ivory,true,w-36*u);};
    auto bodyLine=[&](const std::string& str,float row,Color c){label(str,x,y+row*u,23*u,c,false,w-50*u);};
    switch(screen){
    case S::Title:
        decoration(x,top+50*u,u);
        label("Wick & Weir",x,top+116*u,62*u,ivory,true,w-45*u);
        labels={"New Game","Continue","How to play","Settings"};
        break;
    case S::Pause:
        heading("Paused");
        labels={"Resume","How to play","Settings","Restart checkpoint","Title screen"};
        break;
    case S::Settings:
        heading("Settings");
        labels={TextFormat("Volume     %d%%",storage.prefs.volume*10),
            storage.prefs.shake?"Screen shake    On":"Screen shake    Off",
            storage.prefs.small?"Scene    320 x 180":"Scene    Auto","Back"};
        break;
    case S::Confirm:
        heading("New game?");
        bodyLine("Replace the saved checkpoint?",-35,dim);
        labels={"Start over","Cancel"};break;
    case S::Retry:
        heading("The wick went out");
        bodyLine(g.message,-44,ivory);
        bodyLine("Your lit beacons and open sluices remain.",-12,mint);
        labels={"Retry checkpoint","Title screen"};break;
    case S::Help:{
        heading("How to play");
        auto row=[&](const char* str,int i,Color c){bodyLine(str,-119+37*i,c);};
        if(controls.touch){
            row("Left stick to move. Dash through a surge.",0,ivory);
            row("Tap Lantern to throw forward. Drag to aim and release.",1,ivory);
            row("Tap again to recall. Top arrows turn the camera.",2,ivory);
            row("Use Interact at each beacon, sign and bell.",3,ivory);
        }else{
            row("WASD or arrows to move. Space to dash.",0,ivory);
            row("Click to aim and throw, or press J to throw forward.",1,ivory);
            row("Repeat to recall. Q and R turn the camera. Esc pauses.",2,ivory);
            row("Press E at each beacon, sign and bell.",3,ivory);
        }
        row("Carry the light to see stones. Land it in bronze cups.",4,gold);
        row("Lead moths away with a throw. Recall once they settle.",5,gold);
        row("Three beacons, three hidden leaves, one last bell.",6,mint);
        labels={"Back"};break;
    }
    case S::End:
        heading("The village wakes");
        bodyLine("Three beacons burn. The valley answers.",-82,mint);
        bodyLine(TextFormat("Gilded leaves    %d / 3",std::popcount(g.save.collectibles)),-35,gold);
        for(int i=0;i<3;i++){
            float xx=x+(i-1)*130*u;
            gem(xx,y+3*u,9*u,(g.save.collectibles>>i)&1?gold:rgb(0x526366));
            label(i==0?"Cottage":i==1?"Reedmill":"Bell Weir",xx,y+25*u,18*u,ivory);
        }
        labels={"Play again","Title screen"};break;
    default:break;
    }
    for(int i=0;i<int(labels.size());i++){
        auto r=h.rows[i];
        bool disabled=main&&i==1&&!storage.exists,lit=selected==i&&!disabled;
        float ww=w*.82f,hh=r.r*1.83f;
        rect(x,r.y+3*u,ww,hh,lit?rgb(0xb96d36):rgb(0x081e22),.31f);
        rect(x,r.y,ww,hh,lit?gold:disabled?rgb(0x173138):rgb(0x24494a),.31f);
        if(lit)for(int sign:{-1,1})gem(x+sign*(ww*.5f-24*u),r.y,5*u,wood);
        label(labels[i],x,r.y,27*u,lit?deep:disabled?rgb(0x849d98):ivory,true,ww-68*u);
    }
    if(main&&!storage.available)label("Session only   /   Storage unavailable",x,y+222*u,17*u,gold);
}
}
