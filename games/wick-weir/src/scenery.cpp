#include "scenery.hpp"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#include "raymath.h"
#pragma clang diagnostic pop
#include "rlgl.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace ww {
namespace {
using P=Vector3;
enum TileArt { Ivory, Lawn, Road, Canal, Granite, Stonework, Plaster, Grain, Timber, Pantile, Needles, Daisy, Cattail, Blade, Holly, Lichen };
constexpr float water=-.32f;
constexpr P X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr int cream=0xffedc3, oak=0xa87367, bark=0x815856, soot=0x543940, gold=0xffc665;
static Color hex(unsigned c){return {(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c,255};}
static Color multiply(Color c,Color shade){
    return {(unsigned char)(c.r*shade.r/255),(unsigned char)(c.g*shade.g/255),(unsigned char)(c.b*shade.b/255),255};
}
static unsigned hash(int x,int z,int s=0){
    unsigned a=unsigned(x)*1597334677u+unsigned(z)*3812015801u+unsigned(s)*2246822519u;
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
static float variety(int x,int z,int s=0){return (hash(x,z,s)&65535)/65535.f;}
static P dir(float a){return {sinf(a),0,cosf(a)};}
static bool land(Tile t){return t==Tile::Path||t==Tile::Grass;}

// Geometry lives in a single texture atlas. The four baked light values are
// intentionally discrete so edges read as facets after point sampling.
struct Brush {
    Brush* relight=nullptr;
    std::vector<P> xyz,nrm;
    std::vector<Vector2> uv;
    std::vector<Color> colors;
    void add(P p,P n,Color tint,float u,float v){
        xyz.push_back(p);nrm.push_back(n);uv.push_back({u,v});colors.push_back(tint);
    }
    Mesh upload(){
        Mesh mesh{};
        if(xyz.empty()) return mesh;
        mesh.vertexCount=int(xyz.size());
        mesh.triangleCount=mesh.vertexCount/3;
        mesh.vertices=&xyz[0].x; mesh.normals=&nrm[0].x;
        mesh.texcoords=&uv[0].x; mesh.colors=&colors[0].r;
        UploadMesh(&mesh,false);
        // UploadMesh copied the arrays to device storage. Only retain VAO/VBO handles.
        mesh.vertices=mesh.normals=mesh.texcoords=nullptr; mesh.colors=nullptr;
        xyz.clear();nrm.clear();uv.clear();colors.clear();
        return mesh;
    }
    void face(P a,P b,P c,P d,int mat,int paint=0xffffff,float u=0,float v=0,bool unlit=false,float offset=0){
        P n=Vector3Normalize(Vector3CrossProduct(d-a,(a==b?c:b)-a));
        const float lum=Vector3DotProduct(n,{-.51f,.79f,.33f});
        Color tint=multiply(hex(paint),hex(unlit||lum>.56f?0xffffff:lum>.2f?0xf7ead6:lum>-.18f?0xd6c4bc:0x958eaa));
        const float stride=1.f/144;
        float l=(mat%4*36+2)*stride,t=(mat/4*36+2+offset*32)*stride;
        float r=l+32*stride*(u>0?u:std::min(Vector3Distance(a,b)*.5f,1.f));
        float q=t+32*stride*(v>0?v:std::min(Vector3Distance(a,d)*.5f,1.f));
        add(a,n,tint,l,t);add(d,n,tint,l,q);add(c,n,tint,r,q);
        if(a==b||c==d)return;
        add(c,n,tint,r,q);add(b,n,tint,r,t);add(a,n,tint,l,t);
    }
    void solid(P p,P x,P y,P z,int mat,int tint=0xffffff,bool lit=true){
        x=x*.5f;y=y*.5f;z=z*.5f;
        for(float sign:{1.f,-1.f}){
            P a=x*sign,b=z*sign;
            face(p-a+y+b,p+a+y+b,p+a-y+b,p-a-y+b,mat,tint,0,0,!lit);
            face(p+a+y+b,p+a+y-b,p+a-y-b,p+a-y+b,mat,tint,0,0,!lit);
            P h=y*sign;
            face(p-x+h-b,p+x+h-b,p+x+h+b,p-x+h+b,mat,tint,0,0,!lit);
        }
    }
    void box(P p,float w,float h,float d,int mat,int tint=0xffffff,bool lit=true){
        solid(p,X*w,Y*h,Z*d,mat,tint,lit);
    }
    void rail(P a,P b,float width,float depth,int mat=Grain,int hue=0xffffff){
        P v=b-a;
        P n=Vector3Normalize(Vector3CrossProduct(v, std::abs(v.z)>.98f*Vector3Length(v)?X:Z));
        solid((a+b)*.5f,v,n*width,Vector3Normalize(Vector3CrossProduct(v,n))*depth,mat,hue);
    }
    void plant(P p,int mat,float w,float h,int tint=0xffffff){
        P edge=dir(p.x*3+p.z)*(.5f*w);
        for(int i=0;i<2;i++){
            face(p-edge+Y*h,p+edge+Y*h,p+edge,p-edge,mat,tint,1,1,true);
            edge={edge.z,0,-edge.x};
        }
    }
    void rock(P p,float w,float h,float d,int tint,bool moss=false){
        float a=p.x*3.1f+p.z*4;
        P size{.5f*w,0,.5f*d};
        for(int i=0;i<6;i++){
            float b=a+PI/3;
            P v=dir(a)*size,u=dir(b)*size;
            P va=p+v*.67f+Y*h,ua=p+u*.67f+Y*h;
            P vb=p+v+Y*h*.53f,ub=p+u+Y*h*.53f;
            face(va,ua,ub,vb,Granite,tint);
            face(vb,ub,p+u*.84f,p+v*.84f,Granite,tint);
            P top=p+Y*h*1.06f;
            face(top,top,ua,va,moss?Lichen:Granite,moss?0xc0bc79:tint);
            a=b;
        }
    }
    void pine(P p,float w,float h,int seed,int area){
        float r=w*.5f;
        box(p+Y*(h*.22f),r*.37f,h*.44f,r*.39f,Timber,bark);
        for(int i=0;i<5;i++){
            P v=dir(seed+1.2566f*i);
            rail(p+v*r*.36f,p+Y*.55f,.14f,.16f,Grain,bark);
        }
        int palette[]={0x397158,0x52915c,0x7ab65a,0xabd563};
        int blue[]={0x2c5966,0x3a7978,0x56a38b,0x9cb984};
        int larch[]={0x97554c,0xd66f46,0xffad45,0xffec60};
        for(int k=0;k<4;k++){
            float a=.42f*k+seed;
            float R=r*(1-k*.18f);
            P center=p+Y*(h*(.174f+.174f*k));
            P top=p+Y*(h*(.52f+.16f*k));
            int tint=(seed%3==0?blue:palette)[k];
            if(area==2&&seed%3==1)tint=larch[k];
            auto tip=[&](int i){
                return center+dir(a+PI*i*.125f)*(R*(i%2==0?1.f:.76f))+
                    Y*(.12f*sinf(seed+1.573f*(i%16))-(i%2==0?.05f*h:0));
            };
            for(int i=0;i<16;i++){
                P b=tip(i),c=tip(i+1);
                P edge=(b+top)*.5f,edge2=(c+top)*.5f;
                P mid=center+Y*(.2f*h);
                edge=mid+(edge-mid)*.64f;edge2=mid+(edge2-mid)*.64f;
                face(edge,edge2,c,b,Needles,tint,.29f,.58f,false,.4f);
                face(top,top,edge2,edge,Needles,k==3?tint:(seed%3==0?blue:palette)[0],.29f,.48f);
                face(center,center,b,c,Needles,0x244c4d,.36f,.45f);
            }
        }
    }
    void fence(P p,float w,float d,float h){
        P axis=w>d?X:Z, normal=w>d?Z:X*-1.f;
        float length=std::max(w,d);
        int n=std::max(1,int(std::round(length/1.45f)));
        P start=p-axis*(length*.5f);
        for(int i=0;i<=n;i++){
            P base=start+axis*(length*i/n);
            float top=h+.045f*sinf(base.x+base.z*4);
            box(base+Y*top*.5f,.18f,top,.18f,Timber,0xb59877);
            box(base+Y*top,.21f,.07f,.21f,Ivory,0xffd892);
            box(base+Y*(top-.1f),.2f,.08f,.2f,Ivory,bark);
        }
        for(float y:{.29f,.68f}){
            P c=p+Y*(y*h)+normal*.104f;
            solid(c,axis*length,Y*.15f,normal*.088f,Grain,0xe8c49d);
            solid(c+Y*.077f,axis*length,Y*.021f,normal*.086f,Ivory,0xffcc84);
            for(int i=0;i<=n;i++)box(c+normal*.048f+axis*(length*(i/float(n)-.5f)),.048f,.048f,.048f,Ivory,soot);
        }
    }
    void window(P p,P u,P v,float width=.84f,float height=.96f){
        auto frame=[&](P c,float w,float h,float d,int color,bool shaded=true){
            solid(c,u*w,Y*h,v*d,Ivory,color,shaded);
        };
        frame(p,width+.18f,height+.18f,.13f,soot);
        frame(p+v*.083f,width,height,.06f,relight?0x274552:0xffce63,false);
        frame(p+v*.124f+Y*height*.21f,width-.1f,height*.4f,.025f,relight?0x487079:0xffefa1,false);
        if(relight){
            relight->solid(p+v*.123f,u*width,Y*height,v*.02f,Ivory,0xffbd36,false);
            relight->solid(p+v*.142f+Y*height*.21f,u*(width-.1f),Y*(height*.4f),v*.015f,Ivory,0xfff6ae,false);
        }
        frame(p+v*.15f,.063f,height+.1f,.058f,bark);
        frame(p+v*.15f,width+.12f,.067f,.058f,bark);
        frame(p+v*.1f-Y*(height*.5f+.11f),width+.38f,.14f,.35f,oak);
        for(float s:{-1.f,1.f}){
            P flap=p+u*(width*.5f+.22f)*s+v*.07f;
            frame(flap,.245f,height+.08f,.08f,0x397673);
            for(float y:{-.33f,0.f,.33f})frame(flap+Y*height*y+v*.05f,.25f,.066f,.054f,0x519782);
        }
    }
    // Ridge aligned with u, roof falls along v. The overlapping courses flatten
    // out at the bottom like the flared skirts of the surrounding fir trees.
    void roof(P peak,P u,P v,float length,float run,float drop,int courses,int tint=0xffffff){
        const int panels=int(std::ceil(length/2));
        for(float s:{-1.f,1.f}){
            P across=u*s,out=v*s;
            auto pitch=[=](float a){return peak+out*(run*a)-Y*(drop*(1.38f*a-.38f*a*a));};
            for(int k=0;k<courses;k++){
                float a=k/float(courses),b=(k+1.f)/courses;
                P top=pitch(a),bot=pitch(b)+Y*.052f+out*.055f;
                float span=length+.18f*b;
                P edge=across*(span*.5f);
                for(int i=0;i<panels;i++){
                    P left=across*span*(i/float(panels)-.5f);
                    P right=left+across*(span/panels);
                    face(top+left,top+right,bot+right,bot+left,Pantile,tint,
                        std::min(1.f,span/panels*.5f),.25f,false,.25f*(k%4));
                }
                face(bot-edge,bot+edge,bot+edge-Y*.094f,bot-edge-Y*.094f,Ivory,0x883835);
                for(float end:{1.f,-1.f}){
                    P side=edge*end;
                    rail(top+side-Y*.062f,bot+side-Y*.062f,.155f,.13f,Grain,0xf9ad79);
                }
            }
            P eave=pitch(1)-Y*.089f;
            solid(eave,across*length,Y*.17f,out*.21f,Grain,oak);
            solid(eave+out*.105f+Y*.045f,across*length,Y*.045f,out*.035f,Ivory,0xffb862);
            face(peak+across*(length*.5f),peak+across*(length*.5f),
                 eave+across*(length*.5f)-out*run*2,eave+across*(length*.5f),Plaster,cream,1,1);
        }
        solid(peak,u*(length+.24f),Y*.18f,v*.22f,Ivory,0xe96938);
        solid(peak+Y*.10f,u*(length+.26f),Y*.04f,v*.115f,Ivory,0xffb657);
        for(float s:{-1.f,1.f}){
            P cap=peak+u*length*.5f*s;
            solid(cap+Y*.074f,u*.22f,Y*.32f,v*.295f,Ivory,0xb74632);
            box(cap+Y*.265f,.1f,.12f,.12f,Ivory,gold);
        }
    }
    void lamp(P b){
        box(b+Y*.08f,.34f,.16f,.34f,Ivory,soot);
        box(b+Y*.36f,.26f,.42f,.26f,Ivory,relight?0x487079:0xfff6b6,false);
        if(relight)relight->box(b+Y*.36f,.275f,.425f,.275f,Ivory,0xfff9ac,false);
        box(b+Y*.6f,.38f,.095f,.38f,Ivory,oak);
        box(b+Y*.68f,.24f,.09f,.24f,Ivory,gold);
        for(int i=0;i<4;i++) box(b+Y*.36f+dir(PI*.25f+i*PI*.5f)*.178f,.035f,.44f,.035f,Ivory,soot);
        for(float f:{-.082f,.082f})box(b+Y*.79f+X*f,.03f,.16f,.03f,Ivory,bark);
        box(b+Y*.87f,.19f,.036f,.03f,Ivory,bark);
    }
    void house(P p,float w,float d,float h,bool mill){
        float wall=mill?3.28f:2.55f;
        h=std::max(h,wall+1.7f);
        float rx=w*.5f,rz=d*.5f;
        box(p+Y*(wall*.5f),w,wall,d,Plaster);
        box(p+Y*.24f,w+.15f,.49f,d+.15f,Stonework);
        box(p+Y*.54f,w+.21f,.14f,d+.21f,Grain,oak);
        box(p+Y*(wall-.095f),w+.22f,.23f,d+.22f,Grain,oak);
        for(float s:{1.f,-1.f}){
            for(float k:{1.f,-1.f}){
                P base=p+X*rx*s+Z*rz*k;
                box(base+Y*wall*.5f,.21f,wall,.21f,Timber,bark);
                rail(base+Y*(wall-.95f),base-X*s*.82f+Y*(wall-.18f),.135f,.135f,Grain,oak);
                rail(base+Y*(wall-.95f),base-Z*k*.78f+Y*(wall-.18f),.135f,.135f,Grain,oak);
                box(p+X*(rx*.29f)*s+Z*rz*k+Y*wall*.5f,.14f,wall,.15f,Timber,bark);
                window(p+X*(rx*.60f)*s+Z*rz*k+Y*1.48f,X*k,Z*k);
            }
            if(!mill||s<0)window(p+X*rx*s+Y*1.48f,Z*(-s),X*s,1.08f);
        }
        roof(p+Y*h,X,Z,w+.74f,rz+.57f,h-wall+.20f,int((h-wall+rz)*1.62f));
        for(float s:{1.f,-1.f}){
            P gable=p+X*(rx+.39f)*s;
            P tip=gable+Y*(h-.14f);
            rail(gable+Y*(wall-.15f),tip,.135f,.135f,Timber,bark);
            for(float k:{1.f,-1.f})rail(gable+Y*(wall-.15f)+Z*(rz*k),tip,.125f,.125f,Grain,oak);
            window(gable+Y*(wall+.55f),Z*(-s),X*s,.55f,.65f);
        }
        P door=p+Z*(rz+.12f);
        box(door+Y*1.04f,1.34f,2.08f,.15f,Timber,bark);
        box(door+Z*.095f+Y*1.02f,1.06f,1.96f,.088f,Timber,0xec925b);
        for(float h:{.33f,.93f,1.82f})box(door+Z*.15f+Y*h,1.15f,.107f,.077f,Grain,bark);
        box(door+Z*.18f+X*.34f+Y*.77f,.135f,.135f,.127f,Ivory,gold);
        solid(door+Z*.16f+Y*1.39f,(X+Y)*.31f,(Y-X)*.31f,Z*.051f,Ivory,soot);
        solid(door+Z*.195f+Y*1.39f,(X+Y)*.23f,(Y-X)*.23f,Z*.056f,Ivory,gold,false);
        box(door+Z*.157f+Y*.075f,2.33f,.15f,.68f,Stonework);
        box(door+Z*.55f+Y*.035f,2.68f,.074f,.38f,Granite,cream);
        P dormer=door+Y*(wall+1.13f);
        box(dormer-Y*1.03f+Z*.44f,1.7f,.31f,1.07f,Grain,oak);
        roof(dormer+Z*.09f,Z,X*-1.f,1.76f,1.135f,1.16f,4);
        P dFront=dormer+Z*.98f-Y*.76f;
        box(dFront,1.66f,.85f,.075f,Timber,oak);
        window(dFront+Z*.044f,X,Z,.48f,.45f);
        for(float s:{1.f,-1.f}){
            P pot=p+X*(rx*.61f)*s+Z*(rz+.24f);
            box(pot+Y*.67f,1.12f,.27f,.35f,Timber,0xb6826c);
            box(pot+Y*.80f,1.24f,.081f,.4f,Grain,0xd3a275);
            for(int i=-1;i<=1;i++)plant(pot+Y*.76f+X*(i*.37f)+Z*.08f,Daisy,.48f,.38f,i?0xffa661:0xffffff);
            plant(pot+X*s*.74f,Holly,1.18f,.86f);
        }
        lamp(door-X*.9f+Y*.147f);
        P chimney=p-X*(rx*.64f)-Z*(rz*.28f)+Y*h;
        box(chimney-Y*.46f,.69f,2.67f,.7f,Stonework,0xf8cfae);
        box(chimney+Y*.66f,.82f,.19f,.82f,Grain,oak);
        box(chimney+Y*.85f,.87f,.19f,.87f,Stonework);
        box(chimney+Y*.96f,.59f,.05f,.59f,Ivory,soot);
    }
    void floor(int x,int z,float y,float a,float b,float deltaU,float deltaV){
        auto v=[&](float i,float j){add({x+i-.5f,y,z+j-.5f},Y,WHITE,a+i*deltaU,b+j*deltaV);};
        v(0,0);v(0,1);v(1,1);v(1,1);v(1,0);v(0,0);
    }
    void bank(P p,P v,float r,bool reedbed){
        P across={v.z,0,-v.x};
        P c=p+v*.5f;
        P a=c-across*.5f,b=c+across*.5f;
        face(a,b,b+Y*water,a+Y*water,Granite,0xb39f79);
        float drop=.065f+r*.04f;
        face(a+v*.02f,b+v*.02f,b+v*.02f-Y*drop,a+v*.02f-Y*drop,Lichen,0xfbee91);
        face(a+Y*.003f,b+Y*.003f,b+v*.021f,a+v*.021f,Ivory,0xe4d26a);
        if(r<.4f)plant(c-v*.08f,Blade,.51f,.27f);
        if(reedbed&&r>.25f){
            plant(c+v*.34f+Y*water,Cattail,.77f,.65f+r*.94f);
            plant(c+v*.13f+across*.4f+Y*water,Cattail,.63f,.58f+r*.79f);
        }
        if(r>.63f){
            plant(c+v*.13f+Y*water,Cattail,.51f+r*.27f,.33f+r*.73f);
            rock(c+v*.33f+Y*(water-.08f)+across*.31f,.29f,.23f,.32f,0xb5bdaa);
        }
    }
    void bridge(P p,bool horizontal,bool sluice,bool left,bool right,float r){
        P axis=horizontal?X:Z,side=horizontal?Z:X;
        solid(p-Y*.155f,axis*.98f,Y*.25f,side*.99f,Timber,bark);
        for(float k:{-.25f,.25f}){
            P s=p+axis*k;
            solid(s-Y*.027f,side*(.98f+r*.019f),Y*.076f,axis*.476f,Grain,
                sluice?(r>.6f?0xffefb8:0xffdead):0xe9cbad);
            for(float t:{-.37f,.37f})solid(s+side*t+Y*.017f,side*.054f,Y*.022f,axis*.055f,Ivory,bark);
        }
        for(float sign:{-1.f,1.f}){
            if(sign<0?!left:!right) continue;
            P edge=p+side*.44f*sign;
            solid(edge,axis,Y*.13f,side*.11f,Ivory,sluice?gold:oak);
            if(int(std::abs(p.x+p.z))%2==0){
                box(edge,.145f,.56f,.145f,Timber,oak);
                box(edge+Y*.29f,.16f,.08f,.16f,Ivory,gold);
            }
        }
    }
    // Four sail frames turn around a horizontal shaft at the gable.
    void sails(){
        for(int i=0;i<4;i++){
            float a=i*PI*.5f;
            P u{cosf(a),sinf(a),0},v{-sinf(a),cosf(a),0};
            solid(u*1.61f,u*3.26f,v*.14f,Z*.15f,Grain,oak);
            P t=u*.8f+v*.03f,tip=u*3.12f;
            face(t,tip,tip+v*.71f,t+v*.39f,Plaster,0xfff5d2,.96f,.6f,true);
            P stripe=tip+Z*.012f;
            face(stripe-u*.37f,stripe-u*.18f,stripe+v*.69f-u*.18f,stripe+v*.66f-u*.37f,Ivory,0xe66a42,1,1,true);
            rail(t+v*.39f,tip+v*.71f,.048f,.045f,Grain,oak);
            for(int j=0;j<=5;j++){
                float off=.8f+j*.46f;
                solid(u*off+v*(.215f+.03f*j)+Z*.025f,u*.055f,v*(.49f+.066f*j),Z*.06f,Grain,0xd9ab87);
            }
        }
        box(Z*.13f,.55f,.55f,.22f,Ivory,soot);
        solid(Z*.29f,(X+Y)*.29f,(Y-X)*.29f,Z*.16f,Ivory,gold);
        box(Z*.41f,.19f,.19f,.12f,Ivory,0xffdf9d);
    }
    void bell(){
        // Turned bronze profile and projecting lip, pivoting at the lintel.
        const float height[]={0,-.24f,-.33f,-.5f,-.67f,-1.36f,-1.48f,-1.69f,-1.83f,-1.87f};
        const float radius[]={.11f,.13f,.4f,.55f,.59f,.75f,.81f,1.f,1.05f,.93f};
        const int finish[]={soot,gold,0xe49e39,0xffd972,0xe18a2f,gold,0xc37131,0xffca51,oak};
        for(int i=0;i<14;i++){
            P a=dir(2*PI*i/14),b=dir(2*PI*(i+1)/14);
            for(int j=0;j<9;j++){
                P top=Y*height[j],base=Y*height[j+1];
                face(top+a*radius[j],top+b*radius[j],base+b*radius[j+1],base+a*radius[j+1],Ivory,finish[j]);
            }
            face(Y*(-1.84f),Y*(-1.84f),Y*(-1.87f)+a*.93f,Y*(-1.87f)+b*.93f,Ivory,soot);
        }
        box(Y*(-1.95f),.13f,.5f,.13f,Ivory,bark);
        solid(Y*(-2.13f),(X+Y)*.21f,(Y-X)*.21f,Z*.25f,Ivory,gold);
    }
    void tower(P p,float w,float d,float h){
        float rx=w*.5f-.23f,rz=d*.5f-.22f;
        box(p+Y*.42f,w,.86f,d,Stonework);
        box(p+Y*.94f,w+.14f,.22f,d+.14f,Granite,cream);
        box(p+Y*1.08f,w+.23f,.1f,d+.26f,Ivory,0xd79961);
        for(float a:{1.f,-1.f})for(float b:{1.f,-1.f}){
            P foot=p+X*(a*rx)+Z*(b*rz);
            box(foot+Y*1.37f,.7f,.7f,.71f,Stonework);
            box(foot+Y*1.76f,.79f,.15f,.81f,Granite);
            box(foot+Y*3.15f,.41f,2.82f,.4f,Timber,bark);
            for(float height:{1.96f,4.08f})box(foot+Y*height,.54f,.16f,.53f,Ivory,gold);
            rail(foot+Y*3.55f,foot+Y*4.6f-X*a*1.07f,.17f,.2f,Grain,oak);
            rail(foot+Y*3.55f,foot+Y*4.6f-Z*b*1.04f,.17f,.2f,Grain,oak);
            lamp(foot+Y*1.85f+Z*b*.42f);
            plant(foot+X*a*.37f+Z*b*.31f,Holly,1.46f,1.19f);
        }
        box(p+Y*4.56f,w+.21f,.29f,d+.3f,Grain,oak);
        box(p+Y*4.76f,w+.43f,.1f,d+.53f,Ivory,gold);
        box(p+Y*4.88f,w+.71f,.19f,d+.8f,Grain,bark);
        // A stepped leaded copper spire, with a gilt cap and weather vane.
        for(int i=0;i<4;i++){
            P v=dir(PI*.5f*i),u=dir(PI*.5f*(i+1));
            float span=(i%2?d:w)*.5f+.49f,run=(i%2?w:d)*.5f+.49f;
            auto ridge=[&](float s,float t){
                return p+(v*run+u*(s*span))*(.05f+.95f*t)+Y*(h-(h-4.98f)*(1.55f*t-.55f*t*t));
            };
            for(int j=0;j<5;j++){
                float a=float(j)*.2f,b=a+.2f;
                P left=ridge(-1,b)+Y*.04f,right=ridge(1,b)+Y*.04f;
                for(int k=0;k<3;k++){
                    float l=k*2.f/3-1,r=l+2.f/3;
                    face(ridge(l,a),ridge(r,a),ridge(r,b)+Y*.04f,ridge(l,b)+Y*.04f,Granite,
                         j%2?0x3f8384:0x589c87,.75f,.36f);
                }
                face(left,right,right-Y*.07f,left-Y*.07f,Ivory,j==4?gold:0x204e61);
                rail(ridge(-1,a),left,.086f,.094f,Ivory,0xffc459);
            }
        }
        box(p+Y*(h+.34f),.09f,.83f,.09f,Ivory,gold);
        box(p+Y*h,.46f,.23f,.45f,Ivory,0xffbb39);
        P vane=p+Y*(h+.65f);
        face(vane,vane+X*.9f-Y*.06f,vane+X*.55f-Y*.31f,vane-Y*.31f,Ivory,0xe54c33,1,1,true);
        box(vane+Y*.15f,.17f,.17f,.17f,Ivory,gold);
    }
    void festival(P a,P b,std::array<Brush,8>& glow,int start,int finish){
        int count=std::max(2,int(Vector3Distance(a,b)/1.24f));
        auto line=[&](float t){return a+(b-a)*t-Y*(3.55f*t*(1-t));};
        for(int i=1;i<=count;i++){
            float t=float(i)/count;
            P top=line(t),bottom=top-Y*.4f;
            rail(line(t-1.f/count),top,.042f,.044f,Ivory,soot);
            if(i==count)continue;
            box(top-Y*.08f,.051f,.18f,.051f,Ivory,bark);
            box(top-Y*.18f,.28f,.08f,.29f,Ivory,bark);
            box(bottom,.32f,.38f,.32f,Ivory,0x695253);
            box(bottom-Y*.23f,.22f,.083f,.22f,Ivory,gold);
            auto& light=glow[int(start+(finish-start)*t)];
            light.box(bottom,.34f,.4f,.34f,Ivory,i%2?0xffb33c:0xff8d2d,false);
            light.box(bottom,.355f,.275f,.355f,Ivory,0xffef89,false);
            light.box(bottom,.365f,.135f,.365f,Ivory,0xffffe0,false);
        }
    }
    void capstan(P c,bool shortcut){
        box(c+Y*.04f,.32f,.9f,.32f,Timber,0xa7867c);
        for(float h:{-.18f,.34f})box(c+Y*h,.36f,.11f,.36f,Ivory,0xa9754f);
        box(c+Y*.54f,.37f,.15f,.37f,Ivory,gold);
        box(c+Y*.66f,.22f,.095f,.22f,Ivory,0xffdf8b);
        if(shortcut){
            box(c+Y*1.05f,.061f,.96f,.061f,Ivory,bark);
            P t=c+Y*1.47f;
            face(t,t+X*.54f-Y*.1f,t+X*.54f-Y*.31f,t-Y*.33f,Ivory,0x2ac6ab,1,1,true);
            box(c+Y*1.61f,.12f,.12f,.12f,Ivory,gold);
        }
    }
    void glint(P p,float width,float depth,int color){
        P u=X*width*.5f,v=Z*depth*.5f;
        face(p-u-v,p+u-v,p+u+v,p-u+v,Ivory,color,1,1,true);
    }
};
// Per-level light map: stamp the 32-pixel base materials into a seamless sheet.
// Rasterise the evergreen canopies and contact shadows once at load time.
struct Ground {
    static constexpr int density=10;
    int x0=200,z0=200,x1=-200,z1=-200,width=0,height=0;
    std::vector<unsigned char> shades;
    void shade(V p,float w,float d,int value,bool rect=false){
        int sx=int((p.x-x0+.5f)*density),sz=int((p.z-z0+.5f)*density);
        int rx=std::max(1,int(w*density*.5f)),rz=std::max(1,int(d*density*.5f));
        for(int y=std::max(sz-rz,0);y<std::min(height,sz+rz+1);y++)
        for(int x=std::max(sx-rx,0);x<std::min(width,sx+rx+1);x++){
            if(!rect&&(x-sx)*(x-sx)*rz*rz+(y-sz)*(y-sz)*rx*rx>rx*rx*rz*rz)continue;
            auto& c=shades[y*width+x]; c=std::max(c,(unsigned char)value);
        }
    }
    void project(const Prop& q){
        const V sun{.72f,-.46f};
        if(q.type==PropType::Tree){
            shade(q.pos,q.w*1.26f,q.d*1.1f,1);
            shade(q.pos,q.w*.68f,q.d*.6f,2);
            shade(q.pos,q.w*.4f,q.d*.4f,3);
            for(int i=0;i<10;i++){
                float a=i*.1f;
                V p=q.pos+sun*(q.h*a);
                shade(p,q.w*(1.08f-a),q.d*(1.08f-a),2);
                for(int j=0;j<10;j++){
                    P v=dir(.6283f*j+i*1.12f)*q.w*(.54f-.48f*a);
                    float s=(.25f-.18f*a)*q.w;
                    shade(p+V{v.x,v.z},s,s,2);
                }
            }
            return;
        }
        bool block=q.type!=PropType::Rock;
        shade(q.pos,q.w+.45f,q.d+.4f,1,block);
        for(int i=0;i<=10;i++)shade(q.pos+sun*(i*.084f*q.h),q.w,q.d,2,block);
        shade(q.pos,q.w+.15f,q.d+.15f,3,block);
    }
    Texture2D bake(const Level& l,Image atlas,int area){
        for(int z=l.minZ;z<l.minZ+l.height;z++)for(int x=l.minX;x<l.minX+l.width;x++){
            if(l.at(x,z).type==Tile::Water)continue;
            x0=std::min(x0,x-22);z0=std::min(z0,z-22);x1=std::max(x1,x+23);z1=std::max(z1,z+23);
        }
        width=(x1-x0)*density; height=(z1-z0)*density;
        shades.resize(width*height);
        for(auto& q:l.props)project(q);
        std::vector<Color> pixels(width*height);
        Color* swatches=LoadImageColors(atlas);
        const Color shadeColors[]={WHITE,hex(0xd8e3cc),hex(0x8cacb5),hex(0x647d95)};
        const int meadow[][5]={{0x8eb34d,0xadca56,0xc5d75f,0xe2db63,0xf6d960},
            {0x6a9d62,0x87b65c,0xabcb68,0xccce64,0xe8c458},{0x6d987b,0x88ae78,0xabc272,0xd4c467,0xeaa054}};
        for(int z=z0;z<z1;z++)for(int x=x0;x<x1;x++){
            Tile t=l.at(x,z).type;
            bool turf=land(t);
            auto other=[&](int i,int j){return land(l.at(x+i,z+j).type)!=turf;};
            bool a=other(-1,0),b=other(1,0),c=other(0,-1),d=other(0,1);
            int roads[3][3]={};
            if(turf)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)roads[j+1][i+1]=l.at(x+i,z+j).type==Tile::Path;
            auto field=[&](int i,int j){
                return sinf(i*.86f+j*.32f)+.6f*cosf(j*1.42f-i*.23f)+.8f*sinf(j*.63f-i*.52f);
            };
            float f00=field(x,z),f10=field(x+1,z),f01=field(x,z+1),f11=field(x+1,z+1);
            for(int v=0;v<density;v++)for(int u=0;u<density;u++){
                int ix=(x-x0)*density+u,iz=(z-z0)*density+v,index=iz*width+ix;
                float dx=(u+.5f)/density,dz=(v+.5f)/density;
                float f=(1-dz)*(f00*(1-dx)+f10*dx)+dz*(f01*(1-dx)+f11*dx);
                f+=.26f*variety(ix/3,iz/2);
                int edge=std::min({a?u:99,b?density-1-u:99,c?v:99,d?density-1-v:99});
                int material=Canal;
                int base=area==2?0x34718a:area==1?0x29848b:0x338fa1;
                if(turf){
                    material=Lawn;
                    base=meadow[area][std::clamp(int(2.35f+f*1.03f),0,4)];
                    if(edge==0)base=0xe2ce6c;
                    int sx=dx>.5f?1:0,sz=dz>.5f?1:0;
                    float mx=dx+.5f-sx,mz=dz+.5f-sz;
                    float path=(roads[sz][sx]*(1-mx)+roads[sz][sx+1]*mx)*(1-mz)+
                               (roads[sz+1][sx]*(1-mx)+roads[sz+1][sx+1]*mx)*mz;
                    path+=.23f*(variety(ix/3,iz/3,7)-.5f);
                    if(path>.47f){
                        material=Road;
                        base=path<.58f?0xcf985c:f<-.5f?0xebb467:f>.8f?0xffda87:0xf7c579;
                    }
                } else {
                    if(f>1.f) base=area==2?0x467e96:0x439eaa;
                    int shore=edge+int(3.f*variety(ix/5,iz/4));
                    if(shore<8)base=shore<2?0x256777:shore<5?0x44a7a2:0x4ab3b2;
                    if(shore==2&&variety(ix/5,iz/4)>.35f)base=0xa5e3c7;
                    if(t==Tile::Bridge)base=0x205972;
                }
                Color c0=swatches[(2+(iz&31))*atlas.width+2+material*36+(ix&31)];
                pixels[index]=multiply(multiply(hex(base),c0),shadeColors[shades[index]]);
            }
        }
        UnloadImageColors(swatches);
        return LoadTextureFromImage({pixels.data(),width,height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
};
// Exact orthographic projection of each chunk's axis-aligned bounds. This
// includes trees and roofs overhanging their home chunk at all camera yaws.
struct Bounds {
    P center{},half{};
    bool visible(Matrix view,Matrix projection) const {
        P p=Vector3Transform(center,view);
        float rx=std::abs(view.m0)*half.x+std::abs(view.m4)*half.y+std::abs(view.m8)*half.z;
        float ry=std::abs(view.m1)*half.x+std::abs(view.m5)*half.y+std::abs(view.m9)*half.z;
        return std::abs(p.x)<=rx+1.f/std::abs(projection.m0)+.01f &&
               std::abs(p.y)<=ry+1.f/std::abs(projection.m5)+.01f;
    }
};
static Bounds boundsFor(const Brush& floor,const Brush& props){
    P lo=floor.xyz.front(),hi=lo;
    for(auto* part:{&floor,&props})for(P pt:part->xyz){
        lo=Vector3Min(lo,pt);hi=Vector3Max(hi,pt);
    }
    return {(lo+hi)*.5f,(hi-lo)*.5f};
}
constexpr int wavePatch=32;
struct Batch { Bounds bounds; Mesh ground,solids; };
struct Scene {
    std::vector<Batch> batches;
    std::vector<Mesh> gates;
    std::vector<V> stones;
    std::vector<P> chimneys,axles;
    Mesh step{},puff{},sails{},bell{};
    P pivot{};
    std::array<Mesh,8> festival{};
    std::array<Mesh,8> ripples{};
    Material art{},field{};
} scene;
static void destroy(Mesh& m){if(m.vertexCount>0)UnloadMesh(m);}
void grass(Brush& b,int x,int z,int area){
    auto P0=[=](int s){
        return P{x+variety(x,z,s)-.5f,0,z+variety(x,z,s+1)-.5f};
    };
    float choice=variety(x,z,1);
    if(choice<.28f){
        float r=.06f+variety(x,z,8)*.14f;
        P pos=P0(2);
        b.rock(pos,r*1.25f,r*.64f,r,0xcbba99);
        if(choice<.14f)b.rock(pos+X*.19f+Z*.08f,r*.66f,r*.38f,r*.81f,0xf0cf95);
    }
    if(choice>.27f&&choice<.38f){
        int palette[]={0xffffff,0xff983d,0xff6153,0xe4c0ff};
        for(int i=0;i<3;i++)b.plant(P0(3+i*2),Daisy,.36f+variety(x,z,i)*.16f,.27f+variety(x,z,i+3)*.21f,
            palette[(hash(x,z,1)+area)%4]);
    }
    if(choice>.963f)b.plant(P0(6),Holly,.83f,.66f);
    if(choice>.36f)for(int i=0;i<2;i++){
        float h=.13f+variety(x,z,i)*.26f;
        b.plant(P0(3+i*3),Blade,h*1.6f,h,i==0?0xfff9bf:0xbcd373);
    }
}
static void footway(Brush& b,const Level& l,int x,int z,bool gate){
    auto t=l.at(x,z).type;
    auto same=[&](int a,int c){return l.at(a,c).type==t;};
    auto span=[&](int dx,int dz){
        int size=0;
        for(int sign:{-1,1})for(int k=1;k<16&&same(x+sign*k*dx,z+sign*k*dz);k++)size++;
        return size;
    };
    bool side=span(1,0)>=span(0,1);
    b.bridge({float(x),0,float(z)},side,gate,!same(x-!side,z-side),!same(x+!side,z+side),variety(x,z,1));
}
}
void unloadScene(){
    for(auto& c:scene.batches){destroy(c.ground);destroy(c.solids);}
    for(auto& m:scene.gates)destroy(m);
    for(auto& m:scene.ripples)destroy(m);
    destroy(scene.step);destroy(scene.puff);destroy(scene.sails);destroy(scene.bell);
    for(auto& m:scene.festival)destroy(m);
    if(scene.art.maps)UnloadMaterial(scene.art);
    if(scene.field.maps)UnloadMaterial(scene.field);
    scene=Scene{};
}
void buildScene(const Level& l){
    unloadScene();
    int area=l.name[0]=='C'?0:l.name[0]=='R'?1:2;
    Image atlas=LoadImage("assets/tiles.png");
    Ground ground;
    scene.art=LoadMaterialDefault();
    scene.field=LoadMaterialDefault();
    SetMaterialTexture(&scene.art,MATERIAL_MAP_DIFFUSE,LoadTextureFromImage(atlas));
    SetMaterialTexture(&scene.field,MATERIAL_MAP_DIFFUSE,ground.bake(l,atlas,area));
    UnloadImage(atlas);
    Brush b,f;
    std::array<Brush,8> glints,glow;
    std::vector<Brush> bridges(l.gates.size());
    constexpr int size=12;
    for(int z0=ground.z0;z0<ground.z1;z0+=size)for(int x0=ground.x0;x0<ground.x1;x0+=size){
        float du=1.f/(ground.x1-ground.x0),dv=1.f/(ground.z1-ground.z0);
        for(int z=z0;z<std::min(z0+size,ground.z1);z++)for(int x=x0;x<std::min(x0+size,ground.x1);x++){
            Cell cell=l.at(x,z);
            Tile t=cell.type;
            P p{float(x),0,float(z)};
            f.floor(x,z,land(t)?0:water,(x-ground.x0)*du,(z-ground.z0)*dv,du,dv);
            if(land(t)){
                int i=0;
                for(auto axis:{X,Z,X*-1.f,Z*-1.f}){
                    if(!land(l.at(x+int(axis.x),z+int(axis.z)).type)) b.bank(p,axis,variety(x,z,6+i),area==1&&t==Tile::Grass);
                    i++;
                }
                if(t==Tile::Grass)grass(b,x,z,area);
            } else if(t==Tile::Bridge)footway(b,l,x,z,false);
            else if(t==Tile::Gate){
                footway(bridges[cell.gate],l,x,z,true);
                for(int a:{-1,1})for(int c:{-1,1}){
                    Tile tx=l.at(x+a,z).type,tz=l.at(x,z+c).type;
                    if(tx!=t&&tz!=t)b.capstan(p+X*(.45f*a)+Z*(.45f*c),l.gates[cell.gate].shortcut);
                }
            }
            else if(t==Tile::Stone)scene.stones.push_back({float(x),float(z)});
        }
        for(auto& q:l.props){
            P p{q.pos.x,0,q.pos.z};
            if(p.x<x0||p.x>=x0+size||p.z<z0||p.z>=z0+size)continue;
            switch(q.type){
            case PropType::Tree:
                b.pine(p,q.w,q.h,hash(int(p.x*3),int(p.z*3))%200,area);
                b.plant(p+X*q.w*.18f,Holly,q.w*.41f,q.w*.24f,0xccdd9b);
                break;
            case PropType::Rock:b.rock(p,q.w,q.h,q.d,0xb7b9af,true);break;
            case PropType::Fence:b.fence(p,q.w,q.d,q.h);break;
            case PropType::Cottage:case PropType::Mill:
                if(area==2&&dist(q.pos,l.exit)<19)b.relight=&glow[q.pos.x<26?3:6];
                b.house(p,q.w,q.d,q.h,q.type==PropType::Mill);
                b.relight=nullptr;
                if(q.type==PropType::Mill){
                    P axle=p+Y*4.72f+Z*(q.d*.5f+1.36f);
                    b.box(axle-Z*1.24f,.35f,.35f,2.54f,Grain,bark);
                    scene.axles.push_back(axle);
                }
                scene.chimneys.push_back(p-X*(q.w*.32f)-Z*(q.d*.14f)+Y*(std::max(q.h,4.25f)+.97f));
                break;
            case PropType::Tower:{
                scene.pivot=p+Y*4.52f+Z*(q.d*.5f-.46f);
                b.relight=&glow[0];
                b.tower(p,q.w,q.d,q.h);
                b.relight=nullptr;
                // Strings meet the two houses on the bell terrace.
                P lintel=p+X*2.42f+Y*4.76f+Z*2;
                P eaves=p+X*8.13f+Y*2.83f-Z*.93f;
                P end=p+X*14.02f+Y*2.54f+Z*.46f;
                b.festival(lintel,eaves,glow,0,4);
                b.festival(eaves,end,glow,4,7);
                P post=p+X*7.55f+Y*3.17f+Z*7.03f;
                b.box(post-Y*1.58f,.14f,3.21f,.14f,Timber,bark);
                b.festival(lintel,post,glow,1,6);
                b.festival(end,post,glow,6,7);
                break;
            }
            }
        }
        scene.batches.push_back({boundsFor(f,b),f.upload(),b.upload()});
    }
    for(auto& br:bridges)scene.gates.push_back(br.upload());
    // The same world-anchored water patch repeats beyond the camera. Land,
    // stones and bridge decks naturally hide glints through their depth writes.
    for(int z=0;z<wavePatch;z++)for(int x=0;x<wavePatch;x++)if(variety(x,z)<.43f){
        P a{x+variety(x,z,1),water+.01f,z+variety(x,z,2)};
        int phase=hash(x,z,3)%8;
        for(int i=0;i<4;i++){
            P c=a+X*(i*.075f);
            auto& s=glints[(phase+i)%8];
            s.glint(c,.14f+.15f*sinf(i),.064f,i==1?0xd8f7d8:0x8dd5c5);
            if(i==1||i==2)s.glint(c+Z*.091f+X*.15f,.16f,.054f,0x8ae2ca);
        }
    }
    for(int i=0;i<8;i++)scene.ripples[i]=glints[i].upload();
    b.box(Y*-.19f,.966f,.37f,.966f,Stonework,0x8ab2b1);
    b.box(Y*-.032f,.945f,.064f,.945f,Granite,0xa6e7d3);
    b.solid(Y*.008f,(X+Z)*.23f,Y*.015f,(Z-X)*.23f,Ivory,0xfff3a9);
    b.solid(Y*.018f,(X+Z)*.13f,Y*.015f,(Z-X)*.13f,Ivory,0x5eada5);
    scene.step=b.upload();
    b.rock({},.53f,.38f,.48f,0xffedbd);
    scene.puff=b.upload();
    if(!scene.axles.empty()){b.sails();scene.sails=b.upload();}
    if(scene.pivot.y>0){
        b.bell();scene.bell=b.upload();
        for(int i=0;i<8;i++)scene.festival[i]=glow[i].upload();
    }
}
void drawScene(const Game& g,Shader shader,float seconds){
    Material art=scene.art,field=scene.field;
    art.shader=field.shader=shader;
    const Matrix unit=MatrixIdentity();
    rlDisableBackfaceCulling();
    const Matrix view=rlGetMatrixModelview(),projection=rlGetMatrixProjection();
    for(auto& c:scene.batches){
        if(!c.bounds.visible(view,projection))continue;
        DrawMesh(c.ground,field,unit);
        if(c.solids.vertexCount)DrawMesh(c.solids,art,unit);
    }
    for(int i=0;i<int(scene.gates.size());i++)if(g.open(i)&&scene.gates[i].vertexCount)DrawMesh(scene.gates[i],art,unit);
    auto& waves=scene.ripples[int(seconds*6)%8];
    float wx=std::floor(g.player.x/wavePatch)*wavePatch,wz=std::floor(g.player.z/wavePatch)*wavePatch;
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
        float x=wx+i*wavePatch,z=wz+j*wavePatch;
        constexpr float r=wavePatch*.5f;
        Bounds patch{{x+r,water,z+r},{r+.7f,.1f,r+.7f}};
        if(patch.visible(view,projection))DrawMesh(waves,art,MatrixTranslate(x,0,z));
    }
    for(auto p:scene.stones)if(g.revealed(p))DrawMesh(scene.step,art,MatrixTranslate(p.x,0,p.z));
    float beat=std::floor(seconds*8.f)*.125f;
    for(auto p:scene.chimneys)if(dist({p.x,p.z},g.player)<22)for(int i=0;i<4;i++){
        float t=std::fmod(beat+.64f*i,2.56f);
        float s=.86f-.32f*t;
        DrawMesh(scene.puff,art,MatrixMultiply(MatrixScale(s,s,s),MatrixTranslate(p.x+t*t*.19f,p.y+t*.85f,p.z-.25f*t)));
    }
    for(auto p:scene.axles)if(dist({p.x,p.z},g.player)<24)
        DrawMesh(scene.sails,art,MatrixMultiply(MatrixRotateZ(seconds*.37f),MatrixTranslate(p.x,p.y,p.z)));
    if(scene.bell.vertexCount){
        P p=scene.pivot;
        float angle=0;
        if(g.phase==Phase::Won){
            angle=sinf(seconds*5.2f)*.63f*expf(-.48f*seconds);
            for(int i=0;i<8;i++){
                Mesh& lights=scene.festival[i];
                if(lights.vertexCount&&seconds>=.18f+i*.51f)DrawMesh(lights,art,unit);
            }
        }
        DrawMesh(scene.bell,art,MatrixMultiply(MatrixRotateZ(angle),MatrixTranslate(p.x,p.y,p.z)));
    }
    rlEnableBackfaceCulling();
}
}
