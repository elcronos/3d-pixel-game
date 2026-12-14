#pragma once
// Opaque world-space geometry for raylib 5.5. The caller owns the camera,
// material, depth buffer and cutout pass. All authored units are in cells.
#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace iso::geo {
namespace detail {

struct V {
    float x, y, z;
    constexpr V operator+(V b) const { return {x+b.x, y+b.y, z+b.z}; }
    constexpr V operator-(V b) const { return {x-b.x, y-b.y, z-b.z}; }
    constexpr V operator*(float a) const { return {x*a, y*a, z*a}; }
};
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr V compass[]{X, Z, X*-1, Z*-1};
constexpr V octagon[]{
    {1,0,.4142f},{.4142f,0,1},{-.4142f,0,1},{-1,0,.4142f},
    {-1,0,-.4142f},{-.4142f,0,-1},{.4142f,0,-1},{1,0,-.4142f}
};
inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline V unit(V v) { return v*(1/std::sqrt(std::max(1e-9f,v.x*v.x+v.y*v.y+v.z*v.z))); }
inline std::uint32_t hash(int seed) {
    std::uint32_t u = std::uint32_t(seed)+0x9e3779b9u;
    u=(u^(u>>16))*0x7feb352du;
    u=(u^(u>>15))*0x846ca68bu;
    return u^(u>>16);
}
constexpr Color hex(unsigned n) {
    return {static_cast<unsigned char>(n>>16),static_cast<unsigned char>(n>>8),
            static_cast<unsigned char>(n),255};
}
constexpr Color dark=hex(0x342944), wood=hex(0x794347), oak=hex(0xb56b49),
    amber=hex(0xf8b655), cream=hex(0xffe8b6), ivory=hex(0xfff6cd),
    stone=hex(0xaa8790), forest=hex(0x14434a), moss=hex(0x609752);
inline Color mix(Color a,Color b,float f) {
    auto channel=[f](int x,int y){return static_cast<unsigned char>(x+(y-x)*f+.5f);};
    return {channel(a.r,b.r),channel(a.g,b.g),channel(a.b,b.b),255};
}

struct Brush {
    V offset, right, forward;
    float size;
    std::uint32_t variant;
    Brush(float x,float y,float z,float scale,int turns,int seed)
        : offset{x,y,z}, right(compass[unsigned(turns)%4]),
          forward(compass[(unsigned(turns)+1)%4]), size(scale), variant(hash(seed)) {}

    V orient(V p) const { return right*p.x+Y*p.y+forward*p.z; }
    Color lit(Color c,V n) const {
        // Rotate the surface normal with the object. The key stays world fixed.
        V d=orient(n);
        float value=-.54f*d.x+.80f*d.y+.30f*d.z;
        if (value>.64f) return mix(c,ivory,.13f);
        if (value>.15f) return c;
        if (value>-.2f) return mix(c,hex(0x463a61),.22f);
        return mix(c,hex(0x262444),value<-.60f ? .56f : .39f);
    }
    void vertex(V p) const {
        V w=offset+orient(p)*size;
        rlVertex3f(w.x,w.y,w.z);
    }
    void tri(V a,V b,V c,Color ink) const {
        rlColor4ub(ink.r,ink.g,ink.b,255);
        vertex(a); vertex(b); vertex(c);
    }
    void quad(V a,V b,V c,V d,Color ink) const {
        rlColor4ub(ink.r,ink.g,ink.b,255);
        vertex(a); vertex(b); vertex(c);
        vertex(a); vertex(c); vertex(d);
    }
    void block(V p,V a,V b,V c,Color ink) const {
        V edges[]{a*.5f,b*.5f,c*.5f};
        for (int i=0;i<3;++i) {
            V u=edges[(i+1)%3],v=edges[(i+2)%3],n=unit(edges[i]);
            for (float sign:{-1.f,1.f}) {
                V h=p+edges[i]*sign;
                quad(h-u-v,h+u-v,h+u+v,h-u+v,lit(ink,n*sign));
            }
        }
    }
    void box(V p,float w,float h,float d,Color ink) const {
        block(p,X*w,Y*h,Z*d,ink);
    }
    void beam(V a,V b,float w,Color ink) const {
        V d=unit(b-a);
        V t=unit(cross(d,std::abs(d.z)>.91f ? X : Z));
        block((a+b)*.5f,b-a,t*w,cross(t,d)*w,ink);
    }
    // Offset rings can be stacked to give rocks, crowns and masonry a waist.
    void band(V low,V high,float r,float cap,Color ink,bool seal=false) const {
        for (int i=0;i<8;++i) {
            V a=octagon[i], b=octagon[(i+1)%8];
            V normal=unit(unit(a+b)*(high.y-low.y)+Y*(r-cap));
            V p=low+a*r,q=low+b*r;
            if (cap==0) tri(p,q,high,lit(ink,normal));
            else {
                V s=high+a*cap,t=high+b*cap;
                quad(p,q,t,s,lit(ink,normal));
                if (seal) tri(s,t,high,lit(ink,Y));
            }
        }
    }
    void mound(V base,float r,float height,Color ink) const {
        V mid=base+Y*(height*.45f);
        band(base,mid,r*.71f,r,mix(ink,dark,.12f));
        band(mid,base+Y*height,r,r*.58f,ink,true);
    }

    void terrain(int pattern,Color c,float top) const {
        V a=(X+Z)*-.5f;
        Color base=mix(c,(variant&16)?ivory:dark,.024f);
        Color light=mix(base,ivory,.29f),shade=mix(base,dark,.23f);
        quad(a,a+X,a+X+Z,a+Z,base);
        // The walls share their entire perimeter with the top, even on cliffs.
        float floor=-.68f-top;
        if (floor<0) {
            bool earth=pattern==0 || pattern==2 || pattern==4 || pattern==7;
            Color core=earth ? hex(0x996653) : shade;
            float lip=std::max(floor,-.105f);
            for (int i=0;i<4;++i) {
                V n=compass[i], t=compass[(i+1)%4];
                V p=(n-t)*.5f,q=p+t;
                quad(p,q,q+Y*lip,p+Y*lip,lit(c,n));
                if (floor==lip) continue;
                float step=std::max(floor,-.38f-.05f*((variant>>i)&3u));
                quad(p+Y*lip,q+Y*lip,q+Y*step,p+Y*step,lit(core,n));
                if (floor<step)
                    quad(p+Y*step,q+Y*step,q+Y*floor,p+Y*floor,lit(mix(core,dark,.38f),n));
            }
        }

        // Small, contiguous marks on a 32 by 32 design grid. Only material
        // variation uses seed. The marks never move with camera or frame time.
        auto patch=[&](int x,int z,int w,int d,Color paint,float y=.004f){
            V o=a+V{x/32.f,y,z/32.f};
            V u=X*(w/32.f),v=Z*(d/32.f);
            quad(o,o+u,o+u+v,o+v,paint);
        };
        int u=3+int((variant>>5)&7u),v=3+int((variant>>8)&7u);
        switch (pattern) {
        case 0: { // Grass and low clover
            Color straw=mix(base,amber,.23f);
            patch(u,v,6,2,straw);
            patch(u+2,v-1,3,1,straw);
            patch(27-u,27-v,3,2,mix(c,forest,.17f));
            if ((variant&3)==0) {
                V p=a+V{(26-u)/32.f,.005f,(27-v)/32.f};
                tri(p-X*.07f,p,p-X*.11f+Y*.12f,light);
                tri(p,p+X*.06f,p+X*.075f+Y*.16f,straw);
            }
            break;
        }
        case 1: // Water bands
            patch(14-u,v,9,2,light);
            patch(22-u,v+2,4,1,light);
            patch(25-u,29-v,7,2,mix(c,dark,.11f));
            if ((variant&3)==1) patch(3,23,4,1,ivory);
            break;
        case 2: // Offset pavers
        case 7: {
            int rows=pattern==2?2:4;
            for (int j=0;j<rows;j++) {
                int z=32*j/rows,dx=8+((j&1)?13:0);
                patch(0,z,32,1,shade);
                patch(dx,z+1,1,32/rows-1,shade);
                patch(dx+1,z+1,6,1,light);
            }
            break;
        }
        case 3: // Inlaid metal
            patch(0,0,32,1,shade);patch(0,1,1,31,shade);
            patch(1,1,30,1,light);patch(1,2,1,28,light);
            for (int x:{3,27}) for (int z:{3,27}) patch(x,z,2,2,shade);
            break;
        case 4: // Sand
            patch(u,v,5,1,light);patch(u+4,v+1,4,1,light);
            patch(26-u,24-v,3,2,mix(c,wood,.19f));
            break;
        case 5: // Deck
            for (int i=0;i<4;i++) {
                int z=8*i;
                patch(0,z,32,1,shade);
                patch(2,z+1,28,1,light);
                patch(i%2?u:18,z+4,9,1,mix(c,wood,.18f));
            }
            break;
        case 6: // Ice plates
            tri(a+V{.05f,.004f,.79f},a+V{.77f,.004f,.25f},a+V{.44f,.004f,.77f},light);
            patch(20,23,8,1,ivory);patch(25,21,2,2,ivory);
            break;
        }
    }

    void pine(Color c) const {
        Color leaf=mix(c,forest,.34f);
        box({0,.45f,0},.18f,.90f,.18f,wood);
        for (V dir:compass) beam(dir*.22f+Y*.04f,Y*.33f,.08f,oak);
        // Serrate the four overlapping skirts. Slightly bent tips keep
        // neighbouring trees from sharing an identical profile.
        float bend=(int(variant&7)-3)*.027f;
        for (int j=0;j<4;++j) {
            float r=.62f-j*.102f;
            V p={bend*j*.25f,.48f+j*.40f,0};
            V tip=p+Y*(1.04f-.054f*j)+X*bend;
            Color coat=mix(leaf,hex(0xa9c965),.05f+.11f*j);
            auto skirt=[&](int i){
                V d=octagon[i%8]*r;
                float dip=((i+j)&1) ? -.115f : .025f;
                return p+d+Y*dip;
            };
            for (int i=0;i<8;++i) {
                V a=skirt(i),b=skirt(i+1),mid=(a+b)*.5f;
                V n=unit(mid-p+Y*.45f);
                V point=mid+(mid-p)*.11f-Y*.12f;
                V u=a*.46f+tip*.54f, v=b*.46f+tip*.54f;
                V k=(u+v)*.5f;
                tri(tip,u,v,lit(j==3?coat:leaf,n));
                quad(a,point,k,u,lit(coat,unit(n+(a-b)*.55f)));
                quad(point,b,v,k,lit(mix(coat,forest,.14f),unit(n+(b-a)*.55f)));
                tri(a,b,point,forest);
                tri(a,p,b,forest);
            }
        }
    }

    void orchard(Color c) const {
        Color foliage=mix(c,moss,.36f);
        band({},Y*.93f,.15f,.086f,wood);
        for (int i=0;i<4;i++) {
            V d=compass[i];
            beam(Y*.52f,Y*1.16f+d*.41f,.126f,oak);
            V p=Y*(.88f+.08f*(i&1))+d*.39f;
            mound(p,.415f,.72f,mix(foliage,i&1 ? amber:forest,.15f));
            V q=p+d*.408f+Y*.27f;
            box(q,.12f,.13f,.12f,hex(0xef583d));
            box(q+Y*.047f+d*.065f,.058f,.048f,.052f,amber);
            box(p+d*.32f-Y*.02f,.104f,.11f,.104f,hex(0xff8643));
        }
        mound({-.08f,1.31f,0},.59f,.80f,mix(foliage,hex(0xe3de68),.28f));
        mound({.39f,1.44f,.06f},.31f,.52f,mix(foliage,amber,.18f));
    }

    void stones(Color c) const {
        Color rock=mix(c,stone,.24f);
        band({},Y*.26f,.34f,.39f,mix(rock,dark,.13f));
        band(Y*.26f,{-.074f,.58f,.03f},.39f,.245f,rock,true);
        mound({.28f,0,.24f},.16f,.24f,mix(rock,cream,.14f));
        if (variant&1u) mound({-.23f,0,.33f},.093f,.12f,rock);
    }

    void flower(Color c) const {
        mound({-.1f,0,-.05f},.31f,.41f,hex(0x487843));
        mound({.21f,0,.10f},.21f,.32f,moss);
        for (int i=0;i<3;i++) {
            V p=octagon[(2+i*3)%8]*.23f+Y*(.33f+.08f*i);
            beam(p-Y*.18f,p,.035f,forest);
            box(p,.14f,.093f,.14f,mix(c,ivory,.23f*i));
            box(p+Y*.055f,.065f,.036f,.065f,amber);
        }
    }

    void crystal(Color c) const {
        mound({},.34f,.19f,mix(c,dark,.61f));
        for (int i=-1;i<=1;i++) {
            V root={.14f*i,.085f,.06f*i};
            V h={.31f*i,i==0?.86f:(i>0?.59f:.45f),.08f*i};
            float r=i==0?.153f:.10f;
            band(root,h,r*.67f,r,c);
            band(h,h+Y*(1.7f*r)+X*(i*.051f),r,0,mix(c,ivory,.52f));
        }
    }

    void fence(Color c) const {
        Color plank=mix(oak,c,.56f);
        for (float side:{-.439f,.439f}) {
            box({side,.36f,0},.122f,.72f,.136f,plank);
            box({side,.67f,0},.127f,.071f,.142f,wood);
            box({side,.74f,0},.122f,.068f,.136f,mix(plank,cream,.46f));
        }
        for (float level:{.24f,.55f}) {
            box({0,level,.084f},.98f,.125f,.079f,plank);
            for (float side:{-.439f,.439f})
                box({side,level,.132f},.05f,.05f,.033f,dark);
        }
    }

    void crate(Color c) const {
        Color plank=mix(oak,c,.55f);
        box(Y*.39f,.724f,.74f,.724f,mix(plank,wood,.49f));
        for (int i=0;i<4;++i) {
            V n=compass[i],a=compass[(i+1)%4];
            V low=n*.366f+Y*.064f;
            box((a+n)*.355f+Y*.39f,.096f,.78f,.096f,plank);
            for (float y:{0.f,.645f})
                block(low+Y*y,a*.66f,Y*.10f,n*.068f,plank);
            beam(low-a*.292f+Y*.045f,low+a*.292f+Y*.60f,.077f,mix(plank,cream,.28f));
        }
        for (int i=0;i<4;i++) box({-.29f+.194f*i,.764f,0},.178f,.054f,.64f,plank);
        for (float x:{-.31f,.31f}) box({x,.795f,0},.086f,.06f,.73f,dark);
    }

    void lantern(Color c) const {
        band({},Y*.18f,.18f,.157f,stone,true);
        box(Y*.75f,.13f,1.27f,.13f,wood);
        box(Y*1.23f,.155f,.096f,.155f,amber);
        band(Y*1.33f,Y*1.45f,.09f,.21f,dark,true);
        Color glass=mix(c,hex(0xffc74c),.64f);
        box(Y*1.61f,.294f,.358f,.294f,glass);
        for (V dir:compass)
            box(Y*1.63f+dir*.148f,.19f,.235f,.19f,ivory);
        for (float x:{-.15f,.15f}) for (float z:{-.15f,.15f})
            box({x,1.61f,z},.043f,.39f,.043f,dark);
        band(Y*1.79f,Y*1.84f,.24f,.24f,dark);
        band(Y*1.84f,Y*2.02f,.24f,.061f,mix(dark,wood,.4f),true);
        box(Y*2.05f,.083f,.11f,.083f,amber);
    }

    void pier(float x,Color c) const {
        box({x,.115f,0},.46f,.23f,.52f,c);
        for (int j=0;j<4;j++){
            Color tint=mix(c,(j&1)?cream:dark,.085f);
            box({x,.35f+j*.264f,0},.338f,.265f,.39f,tint);
        }
        box({x,1.255f,0},.405f,.117f,.458f,mix(c,dark,.22f));
        box({x,1.34f,0},.451f,.092f,.51f,mix(c,cream,.33f));
    }
    void arch(Color c) const {
        Color masonry=mix(c,stone,.25f);
        pier(-.96f,masonry);pier(.96f,masonry);
        constexpr int n=11;
        for (int i=0;i<n;i++) {
            float ang=PI*i/n;
            V a{std::cos(ang),std::sin(ang),0};
            V b{std::cos(ang+PI/n),std::sin(ang+PI/n),0};
            bool key=i==n/2;
            V center=Y*1.38f,thick=Z*(key?.286f:.211f);
            V lo=center+a*(key?.69f:.77f),li=center+b*(key?.69f:.77f);
            V hi=center+a*(key?1.226f:1.15f),ho=center+b*(key?1.226f:1.15f);
            Color ash=key?amber:mix(masonry,i&1?dark:cream,.10f);
            for (float f:{-1.f,1.f}) {
                V t=thick*f;
                quad(lo+t,hi+t,ho+t,li+t,lit(ash,Z*f));
                if (key && f>0) {
                    quad(lo+t,hi+t,hi-t,lo-t,lit(ash,Y));
                    quad(li+t,ho+t,ho-t,li-t,lit(ash,Y));
                }
            }
            quad(hi-thick,hi+thick,ho+thick,ho-thick,lit(ash,unit(a+b)));
            quad(lo-thick,li-thick,li+thick,lo+thick,lit(ash,unit(a+b)*-1));
        }
    }

    void door(float z) const {
        box({0,.44f,z},.57f,.90f,.092f,wood);
        box({0,.452f,z+.044f},.43f,.776f,.058f,mix(wood,dark,.35f));
        box({0,.635f,z+.083f},.29f,.226f,.033f,amber);
        box({0,.635f,z+.10f},.042f,.226f,.034f,wood);
        box({.134f,.338f,z+.102f},.068f,.074f,.07f,amber);
        box({0,.906f,z+.056f},.71f,.092f,.176f,oak);
        box({0,.062f,z+.20f},.78f,.124f,.397f,stone);
    }
    void window(V position,V side) const {
        V span=cross(Y,side);
        block(position,span*.483f,Y*.493f,side*.05f,wood);
        block(position+side*.023f,span*.377f,Y*.379f,side*.044f,amber);
        for (float s:{-1.f,1.f}) {
            V p=position+span*(s*.104f)+side*.054f;
            block(p,span*.124f,Y*.236f,side*.03f,ivory);
        }
        block(position+side*.079f,span*.39f,Y*.042f,side*.033f,wood);
        block(position-Y*.233f+side*.03f,span*.573f,Y*.072f,side*.168f,oak);
    }

    void cottage(Color c) const {
        Color clay=mix(c,hex(0xb74839),.33f);
        box(Y*.185f,2.18f,.37f,1.85f,stone);
        box(Y*.80f,2.10f,1.08f,1.78f,cream);
        box(Y*.316f,2.20f,.109f,1.872f,wood);
        for (float side:{-1.f,1.f}) {
            for (float z:{-.878f,.878f})
                box({side*1.042f,.826f,z},.123f,1.04f,.124f,wood);
            for (float z:{-.39f,.39f})
                window({side*1.052f,.824f,z},X*side);
            window({.684f*side,.83f,.89f},Z);
            window({.552f*side,.83f,-.89f},Z*-1);
            V gable={0,1.30f,side*.891f};
            tri(gable-X*1.056f,gable+X*1.056f,gable+Y*.929f,lit(cream,Z*side));
            box(gable+Z*(.026f*side),2.25f,.114f,.128f,wood);
            box(gable+Y*.399f+Z*(.041f*side),.40f,.40f,.09f,wood);
            box(gable+Y*.399f+Z*(.092f*side),.26f,.25f,.06f,amber);
            for (float x:{-1.f,1.f})
                beam(gable+X*(x*1.16f),gable+Y*.938f,.13f,wood);
        }
        door(.936f);
        // Six overlapping courses. Keep the shadow joint continuous along
        // the eave and stagger the warm highlights on successive rows.
        for (float side:{-1.f,1.f}) {
            V ridge=Y*2.36f, drop={side*.219f,-.187f,0};
            V n=unit({side*.187f,.219f,0});
            V edge=Z*1.10f;
            V root=ridge+drop*6;
            box(root-Y*.04f,.113f,.145f,2.20f,wood);
            for (float end:{-1.f,1.f})
                beam(ridge+edge*end-Y*.06f,root+edge*end-Y*.06f,.117f,oak);
            for (int j=0;j<6;j++) {
                V p=ridge+drop*float(j),q=p+drop+Y*.055f;
                quad(q-edge,q+edge,q-Y*.07f+edge,q-Y*.07f-edge,lit(mix(clay,dark,.28f),X*side));
                for (int k=0;k<8;k++) {
                    V from=Z*(-1.11f+k*.2775f),to=from+Z*.2775f;
                    Color tile=mix(clay,((j*3+k)%5==0)?amber:cream,(k+j)%3*.076f);
                    quad(p+from,p+to,q+to,q+from,lit(tile,n));
                }
                for (float end:{-1.f,1.f})
                    quad(p+edge*end,q+edge*end,q+edge*end-Y*.08f,p+edge*end-Y*.08f,lit(clay,Z*end));
            }
        }
        box(Y*2.384f,.16f,.115f,2.329f,mix(clay,amber,.28f));
        box({.78f,2.034f,-.534f},.31f,.98f,.347f,mix(stone,wood,.29f));
        box({.78f,2.444f,-.534f},.40f,.167f,.41f,wood);
        box({.78f,2.53f,-.534f},.185f,.025f,.207f,dark);
    }

    void windmill(Color c,float seconds) const {
        Color clay=mix(c,hex(0xbd543b),.29f);
        band({},Y*.33f,.904f,.853f,stone);
        band(Y*.33f,Y*1.85f,.853f,.578f,cream);
        band(Y*.291f,Y*.423f,.882f,.890f,wood,true);
        band(Y*1.56f,Y*1.676f,.661f,.691f,wood,true);
        band(Y*1.795f,Y*1.918f,.776f,.766f,dark,true);
        band(Y*1.91f,Y*2.157f,.85f,.651f,clay,true);
        band(Y*2.148f,Y*2.386f,.701f,.464f,mix(clay,amber,.11f),true);
        band(Y*2.38f,Y*2.77f,.515f,.073f,mix(clay,amber,.20f),true);
        box(Y*2.81f,.117f,.146f,.117f,amber);
        door(.876f);
        for (V d:compass) if (d.z<=0) window(d*.767f+Y*1.02f,d);

        V hub={0,1.785f,1.024f};
        beam(hub-Z*.56f,hub+Z*.076f,.222f,wood);
        float angle=.48f+seconds*.71f;
        V dir{std::cos(angle),std::sin(angle),0};
        for (int i=0;i<4;++i) {
            V v={-dir.y,dir.x,0};
            beam(hub,hub+dir*1.49f,.071f,wood);
            V a=hub+dir*.451f,b=hub+dir*1.459f;
            quad(a,b,b+v*.30f,a+v*.188f,ivory);
            beam(a+v*.188f,b+v*.30f,.041f,oak);
            for (int j=0;j<4;j++){
                V p=a+dir*(j*.333f)+Z*.012f;
                beam(p,p+v*(.197f+j*.037f),.038f,oak);
            }
            V ribbon=b-dir*.213f+Z*.008f;
            quad(ribbon,ribbon+dir*.105f,ribbon+dir*.105f+v*.285f,ribbon+v*.275f,clay);
            dir=v;
        }
        box(hub+Z*.055f,.251f,.251f,.132f,dark);
        box(hub+Z*.14f,.148f,.148f,.072f,amber);
    }
};
} // namespace detail

inline void tile(int x,int z,float top,Color color,int pattern,int seed) {
    detail::Brush mesh(float(x),top,float(z),1,0,seed);
    rlBegin(RL_TRIANGLES);
    mesh.terrain(pattern,color,top);
    rlEnd();
}
inline void prop(int kind,float x,float z,float base,Color tint,float scale,
                 int turns,int seed,float seconds=0) {
    detail::Brush mesh(x,base,z,scale,turns,seed);
    rlBegin(RL_TRIANGLES);
    switch (kind) {
        case 0: mesh.pine(tint); break;
        case 1: mesh.stones(tint); break;
        case 2: mesh.crate(tint); break;
        case 3: mesh.lantern(tint); break;
        case 4: mesh.cottage(tint); break;
        case 5: mesh.fence(tint); break;
        case 6: mesh.windmill(tint,seconds); break;
        case 7: mesh.arch(tint); break;
        case 8: mesh.orchard(tint); break;
        case 9: mesh.crystal(tint); break;
        case 10: mesh.pier(0,tint); break;
        case 11: mesh.flower(tint); break;
    }
    rlEnd();
}
} // namespace iso::geo
