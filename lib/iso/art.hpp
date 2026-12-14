#pragma once
// Shared 480 x 270 pixel stage. Coordinates are scene pixels.
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace iso {
inline Color shade(Color c, float factor) {
    auto tone = [factor](unsigned char v) {
        return static_cast<unsigned char>(std::clamp(v * factor + .5f, 0.f, 255.f));
    };
    return {tone(c.r), tone(c.g), tone(c.b), c.a};
}

namespace paint {
using Byte = unsigned char;
constexpr Color sun{255, 249, 218, 255}, glint{244, 255, 255, 255};
constexpr Color dusk{40, 42, 76, 255}, ink{19, 26, 52, 255};
inline Color toward(Color a, Color b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    auto mix = [t](int a, int b) { return Byte(a + (b - a) * t + .5f); };
    return {mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), a.a};
}
inline Color alpha(Color c, Byte a) { c.a = a; return c; }
inline unsigned hash(unsigned s) {
    s ^= s >> 16; s *= 0x7feb352du;
    s ^= s >> 15; s *= 0x846ca68bu;
    return s ^ (s >> 16);
}
inline void rect(int x, int y, int w, int h, Color c) {
    if (w > 0 && h > 0 && c.a) DrawRectangle(x, y, w, h, c);
}
inline void stroke(int x, int y, int w, Color c) { rect(x, y, w, 1, c); }
inline void dot(int x, int y, Color c) { rect(x, y, 1, 1, c); }
inline int index(char p) {
    if (p >= '0' && p <= '9') return p - '0';
    if (p >= 'A' && p <= 'F') return 10 + p - 'A';
    if (p >= 'a' && p <= 'f') return 10 + p - 'a';
    return -1;
}
} // namespace paint

// Horizontal runs keep sprites in the same raylib shapes batch as the scenery.
inline void sprite(int x, int y, const char* pixels, int w, int h,
                   const Color* palette, int scale = 1, bool flip = false) {
    if (!pixels || !palette || scale < 1 || w < 1 || h < 1) return;
    const int left = x - w * scale / 2, top = y - h * scale;
    for (int j = 0; j < h; ++j) {
        while (*pixels == '\r' || *pixels == '\n') ++pixels;
        for (int i = 0; i < w;) {
            char ch = *pixels;
            if (!ch) return;
            if (ch == '\n' || ch == '\r') break;
            int start = i;
            do { ++pixels; ++i; } while (i < w && *pixels == ch);
            int index = paint::index(ch);
            if (index < 0) continue;
            Color c = palette[index];
            if (index == 0) c.a = 255;
            paint::rect(left + scale * (flip ? w - i : start), top + j * scale,
                        (i - start) * scale, scale, c);
        }
    }
}

inline void shadow(int x, int y, int radius = 8) {
    if (radius < 1) return;
    const int h = std::max(1, (radius + 1) / 3);
    for (int j = -h; j < h; ++j) {
        float f = (j + .5f) / h;
        int r = std::max(1, int(radius * std::sqrt(1.f - f * f) + .5f));
        paint::stroke(x - r, y + j, r * 2, {21, 22, 51, 49});
        if (r > 2 && std::abs(f) < .72f)
            paint::stroke(x - r + 2, y + j, r * 2 - 4, {19, 21, 46, 64});
    }
}

inline void sparkle(int x, int y, Color c, float phase) {
    int length = int(1.8f + std::sin(phase) * 1.7f);
    paint::rect(x, y - length, 1, length * 2 + 1, c);
    if (length) paint::stroke(x - length + 1, y, length * 2 - 1, c);
    paint::dot(x, y, paint::toward(c, paint::glint, .78f));
}

inline void tuft(int x, int y, Color c, int seed) {
    using namespace paint;
    int sign = (hash(unsigned(seed)) & 2u) ? -1 : 1;
    Color deep = toward(c, dusk, .42f), tip = toward(c, sun, .52f);
    stroke(x - 2, y - 1, 5, deep);
    rect(x - sign, y - 4, 1, 3, c);
    rect(x + sign, y - 3, 1, 2, c);
    dot(x - sign * 2, y - 5, tip);
    dot(x + sign * 2, y - 4, tip);
    dot(x - sign * 2, y - 2, c);
    dot(x - sign * 3, y - 3, tip);
    dot(x, y - 2, tip);
}

// Two-pixel stair treads are shared by the crown, bevels and selection ring.
inline void rim(int x, int y, Color color) {
    for (int i = 0; i < 8; ++i) {
        for (int px : {x - 16 + i * 2, x + 14 - i * 2}) {
            paint::stroke(px, y - i - 1, 2, color);
            paint::stroke(px, y + i, 2, color);
        }
    }
}

namespace paint {
inline void sides(int x, int y, int h, int kind, Color top, unsigned s) {
    Color root = top;
    if (kind == 0) root = toward(top, {173, 106, 60, 255}, .85f);
    if (kind == 6) root = toward(top, {101, 118, 221, 255}, .68f);
    Color edge = toward(shade(root, .45f), ink, .46f);
    Color bevel = toward(top, dusk, kind == 6 ? .16f : .34f);
    for (int side : {-1, 1}) {
        Color body = toward(root, dusk, side < 0 ? .24f : .48f);
        if (kind == 6) body = side < 0 ? toward(root, {121, 210, 236, 255}, .52f)
                                      : toward(root, {78, 63, 158, 255}, .46f);
        Color light = toward(body, top, .38f);
        Color low = toward(body, edge, .35f);
        for (int i = 0; i < 8; ++i) {
            int px = x + (side < 0 ? -16 + i * 2 : 14 - i * 2);
            int py = y + i + 1;
            unsigned choice = (s >> (i * 2 + (side > 0 ? 13 : 0))) & 3u;
            stroke(px, py + h - 1, 2, edge);
            if (h <= 1) continue;
            if (kind == 6) {
                // Vertical refraction streaks in the freshly broken face.
                rect(px, py, 2, h - 1, choice == 3 ? light : choice == 1 ? low : body);
                rect(px, py, 2, std::min(h - 1, choice == 2 ? 3 : 1), toward(top, glint, .24f));
                if (choice == 0 && h > 4) dot(px, py + h - 3, light);
            } else {
                rect(px, py, 2, h - 1, body);
                if (kind == 0) {
                    int skirt = std::min(h - 1, choice == 0 ? 3 : choice == 2 ? 2 : 1);
                    rect(px, py, 2, skirt, bevel);
                    if (h > 6 && choice == 2) stroke(px, py + 4, 2, low);
                } else if (kind == 1) {
                    stroke(px, py, 2, light);
                    if (choice == 0 && h > 3) rect(px, py + 1, 1, h - 3, light);
                } else {
                    if (h > 3) stroke(px, py + h - 2, 2, low);
                    if (kind == 4 && h > 4) stroke(px, py + 1 + (i > 4), 2, light);
                    if ((kind == 5 || kind == 7 || kind == 2) && (i & 3) == 1)
                        rect(px, py, 1, h - 1, low);
                    if (kind == 3 && h > 4) stroke(px, py + 1, 2, edge);
                }
            }
            if (i == 0) rect(px + (side > 0), py, 1, h - 1, edge);
            if (i == 7 && side < 0) rect(px + 1, py, 1, h - 1, light);
        }
    }
}
// The marks are constructed in small connected groups. The seed chooses
// placement and wear, and never changes the geometry of the footprint.
inline void pattern(int x, int y, int kind, Color base, unsigned s) {
    Color low = toward(base, dusk, .21f), shade = toward(base, dusk, .11f);
    Color high = toward(base, kind == 6 ? glint : sun, .37f);
    int sign = (s & 1u) ? 1 : -1, shift = int((s >> 1) % 3) - 1;
    auto line = [=](int dx, int dy, int w, Color c) {
        stroke(x + (sign > 0 ? dx : -dx - w), y + dy, w, c);
    };
    switch (kind) {
    case 0: // Sunlit turf, with the occasional tiny buttercup.
        if ((s & 96u) == 0) {
            line(-10, 0, 4, shade); line(-8, -1, 3, shade);
            line(-6, -2, 2, high); line(1, 3, 2, shade);
            line(2, 2, 1, low); line(3, 1, 1, high);
            break;
        }
        line(-7, -2, 5, shade); line(-5, -3, 5, shade);
        line(-6, -3, 2, high); line(-4, -4, 1, high);
        line(4, 2, 3, low); line(5, 1, 1, shade); line(7, 1, 1, low);
        if ((s & 12u) == 4) {
            line(1, -3, 3, {255, 204, 75, base.a});
            line(2, -4, 1, sun); line(2, -2, 1, low);
        } else line(3 + shift, -3, 2, high);
        line(-4 + shift, 3, 2, high);
        break;
    case 1: // Ripples.
        line(-10, -1, 8, shade); line(-7, -2, 7, shade);
        line(-5, -3, 4, high); line(-7, -3, 1, high);
        line(2, 1, 7, low); line(4, 0, 5, shade);
        line(1 + shift, 2, 5, high); line(-3, 4, 2, shade);
        break;
    case 2: // Split flagstone.
        for (int i = -4; i <= 4; ++i) line(i * 2, i, 2, shade);
        line(3, -3, 3, high); line(6, -2, 2, high);
        line(-6, 2, 4, low); line(-5, 1, 3, high);
        line(1, 3, 2, shade); line(-1, 4, 2, shade);
        if (s & 8u) { line(6, -1, 1, shade); line(7, 0, 3, shade); }
        break;
    case 3: // Riveted key or machine panel.
        for (int i = 0; i < 5; ++i) {
            stroke(x - 10 + i * 2, y - i - 1, 2, low);
            stroke(x + 8 - i * 2, y - i - 1, 2, low);
            stroke(x - 10 + i * 2, y + i, 2, high);
            stroke(x + 8 - i * 2, y + i, 2, high);
        }
        for (int k : {-12, 10}) { line(k, -1, 2, high); line(k, 0, 2, low); }
        line(-4, -1, 5, high); line(-2, 0, 6, high); line(-2, 1, 5, shade);
        break;
    case 4: // Dune crests.
        line(-10, -1, 5, shade); line(-5, -2, 5, shade); line(0, -3, 4, shade);
        line(-4, -3, 4, high); line(0, -4, 3, high);
        line(2, 2, 6, shade); line(5, 1, 4, high);
        line(-4 + shift, 2, 2, low); line(-1 + shift, 3, 1, low);
        break;
    case 5: // Diagonal planks.
        for (int j : {-4, 0, 4}) for (int i = -4; i < 4; ++i) {
            line(2 * i + j, i - j / 2, 2, low);
            if (i > -4 && i < 2) line(2 * i + j, i - j / 2 + 1, 2, high);
        }
        line(4, -4, 1, low); line(-6, 3, 1, low); line(-9, 0, 3, shade);
        break;
    case 6: // Ice crystals, streaks and white rime.
        if ((s & 96u) == 0) {
            line(-10, 0, 6, high); line(-7, -1, 6, high);
            line(-5, -2, 4, high); line(4, 1, 3, shade);
            line(3, 2, 2, shade); line(2, 3, 2, high);
            break;
        }
        if ((s & 96u) == 32u) {
            line(-7, 2, 2, high); line(-5, 1, 2, high);
            line(-1, -5, 3, high); line(1, -4, 4, high);
            line(-2, 3, 4, shade); line(2, 2, 3, shade);
            line(5, 1, 3, shade); line(8, 0, 2, shade);
            break;
        }
        for (int i = 0; i < 5; ++i) {
            line(-9 + 2 * i, 1 - i, 4 + (i < 2 ? i : 2), high);
            line(1 + 2 * i, 3 - i, 3, shade);
        }
        line(-6, 2, 3, high); line(-3, 1, 2, high);
        if (s & 16u) {
            line(2, -4, 3, shade); line(1, -3, 2, low);
            line(3, -2, 1, shade); line(4, -2, 2, high);
        } else {
            line(3, -3, 1, high); line(2, -2, 3, glint); line(3, -1, 1, high);
        }
        line(-3, 5, 4, high);
        break;
    case 7: // Bonded brick.
        for (int j : {-3, 3}) for (int i = -4; i < 4; ++i)
            line(i * 2 + j, i - j / 3, 2, low);
        for (int i = 0; i < 3; ++i) {
            line(-3 + 2 * i, 1 - i, 2, low);
            line(4 + 2 * i, 2 - i, 2, shade);
            line(-9 + 2 * i, -i, 2, shade);
        }
        line(-2, -4, 4, high); line(-6, 2, 2, high);
        break;
    }
}
} // namespace paint

inline void tile(int x, int y, int height, Color top, int pattern, int seed) {
    using namespace paint;
    unsigned s = hash(unsigned(seed) + 92821u);
    int kind = unsigned(pattern) % 8;
    Color b = toward(top, (s & 4u) ? sun : dusk, float(s % 4u) * .012f);
    Color near = toward(b, dusk, kind == 1 ? .08f : .24f);
    Color far = toward(b, kind == 6 ? glint : sun, kind == 1 ? .09f : .36f);
    Color side = toward(b, glint, kind == 1 ? .05f : .15f);
    if (height > 0) sides(x, y, height, kind, b, s);
    // Two rows at the waist, followed by paired 2:1 steps on each edge.
    for (int i = 0; i < 8; ++i) {
        int l = x - 16 + 2 * i, r = x + 14 - 2 * i;
        rect(l, y - i - 1, 2, 2 * (i + 1), b);
        rect(r, y - i - 1, 2, 2 * (i + 1), b);
        stroke(l, y - i - 1, 2, far);
        stroke(r, y - i - 1, 2, side);
        stroke(l, y + i, 2, kind == 6 ? glint : side);
        stroke(r, y + i, 2, near);
    }
    paint::pattern(x, y, kind, b, s);
}

namespace paint {
inline void cloud(int x, int y, int k, Color body, Color light) {
    auto part = [=](int u, int v, int w, int h, Color c) {
        rect(x + u * k, y + v * k, w * k, h * k, c);
    };
    part(-25, -1, 49, 2, body);
    part(-19, -3, 29, 2, body);
    part(-11, -5, 12, 3, body);
    part(1, -4, 12, 4, body);
    part(12, -2, 7, 2, body);
    part(-8, -6, 7, 2, light);
    part(-17, -4, 6, 1, light);
    part(-12, -5, 4, 1, light);
    part(4, -5, 6, 1, light);
    part(18, 2, 10, 1, body);
    part(-32, 0, 5, 1, light);
}

inline void peak(int x, int y, int left, int right, Color lit, Color dark, Color snow) {
    for (int i = 0; i < 130 - y; i += 2) {
        int w = left * i / (130 - y), v = right * i / (130 - y);
        int spine = (i * 2) / 5 + (i > 16 ? 3 : 0);
        rect(x - w, y + i, w + spine + 3, 2, lit);
        rect(x + spine + 3, y + i, v - spine, 2, dark);
        if (i < (130 - y) / 4) {
            rect(x - w, y + i, 3 + w + spine, 2, snow);
            rect(x + spine + 3, y + i, v - spine, 2, toward(dark, snow, .56f));
        } else if (i < (130 - y) / 3) {
            rect(x - w, y + i, 5, 2, snow);
            rect(x + spine - 6, y + i, 7, 2, snow);
        } else if (i < (130 - y) / 2) {
            rect(x + spine - 2, y + i, 3, 2, snow);
        }
    }
}

inline void valley(Color sky, Color haze, float seconds) {
    auto rear = toward(haze, {65, 139, 140, 255}, .4f);
    auto near = toward(haze, {35, 91, 114, 255}, .56f);
    for (int pass = 0; pass < 3; ++pass) {
        Color tree = toward(rear, near, .5f * pass);
        Color light = toward(tree, sun, .13f);
        for (int x = -5; x < 487; x += 4) {
            float t = pass * 1.47f + x * .028f;
            int y = 95 + pass * 18 + int(std::sin(t) * 11 + 7 * std::cos(t * 1.47f));
            int crown = int(hash(unsigned(x + 1987 * pass)) % 5u);
            rect(x, y + crown, 5, 153 - y, tree);
            rect(x + 1, y - 2 + crown, 3, 3, tree);
            if (crown == 0) stroke(x, y, 2, light);
        }
    }
    Color floor = toward(haze, {26, 104, 96, 255}, .64f);
    for (int j = 0; j < 10; ++j) rect(0, 143 + j * 13, 480, 13, toward(floor, sky, .32f * j / 10));
    for (int i = 0; i < 210; ++i) {
        unsigned s = hash(167u * i);
        int x = s % 480u, y = 148 + (s >> 10) % 124u;
        Color c = i % 3 ? toward(floor, sun, .10f) : toward(floor, dusk, .15f);
        stroke(x, y, 2 + (s >> 7) % 6u, c);
        if (i % 4 == 0) stroke(x + 2, y - 1, 3, c);
        if (i % 12 == 0) {
            int k = int(std::sin(seconds * 1.2f + i) * 2.5f);
            dot(x + k, y - 20 + k, toward(c, sun, .72f));
        }
    }
    // Orchard boughs frame the distant hills without competing with the board.
    for (int side : {-1, 1}) {
        Color deep = toward(floor, {25, 57, 65, 255}, .53f);
        Color leaf = toward(floor, {55, 122, 65, 255}, .51f);
        Color glade = toward(leaf, {224, 213, 96, 255}, .43f);
        int ox = side < 0 ? 12 : 465, oy = side < 0 ? 141 : 157;
        rect(ox - 2, oy - 30, 6, 32, deep);
        rect(ox + 1, oy - 28, 2, 27, toward(deep, sun, .23f));
        for (int i = 0; i < 9; ++i) {
            rect(ox - side * i, oy - 11 - i, 4, 3, deep);
            rect(ox + side * i, oy - 19 - i, 3, 3, deep);
        }
        for (int i = 0; i < 6; ++i) {
            constexpr int u[] = {4, -12, 9, -17, -4, 0};
            constexpr int v[] = {20, 27, 35, 34, 40, 48};
            int x = ox + side * u[i], y = oy - v[i];
            rect(x - 8, y - 4, 16, 11, deep);
            rect(x - 12, y - 3, 24, 7, deep);
            rect(x - 10, y - 6, 20, 8, leaf);
            rect(x - 7, y - 9, 14, 8, leaf);
            rect(x - 6, y - 10, 10, 3, glade);
            rect(x - 9, y - 8, 6, 3, glade);
            stroke(x + 6, y - 4, 3, glade);
            if (i & 1) {
                rect(x - 3, y - 2, 2, 2, toward(haze, sun, .63f));
                dot(x - 4, y - 3, sun);
            }
        }
        stroke(ox - 16, oy + 2, 32, deep);
        stroke(ox - 9, oy + 3, 16, deep);
    }
    // Leaves crowd the lower corners and keep the central play area quiet.
    for (int side : {-1, 1}) for (int i = 0; i < 27; ++i) {
        int x = side > 0 ? 480 - i * 4 : i * 4;
        int y = 219 + i * 2 + int(hash(i + 63u * side) % 9u);
        auto green = toward(floor, ink, .37f);
        rect(x - 2, y, 5, 271 - y, green);
        tuft(x, y + 1, green, i + side);
        if (i % 2 == 0) {
            rect(x - 4, y + 10, 8, 3, toward(green, sun, .15f));
            stroke(x + 1, y + 9, 5, toward(green, sun, .18f));
            tuft(x + 4, y + 24, toward(green, sun, .13f), i);
        }
        if (i % 5 == 3) {
            rect(x, y - 5, 1, 6, green);
            stroke(x - 1, y - 6, 3, toward(haze, sun, .6f));
            dot(x, y - 7, sun);
        }
    }
}

inline void fjord(Color sky, Color haze, float seconds) {
    Color ridge = toward(haze, {50, 102, 163, 255}, .35f);
    Color cool = toward(ridge, {24, 68, 139, 255}, .22f);
    Color snow = toward(haze, glint, .64f);
    peak(113, 70, 95, 90, ridge, cool, snow);
    peak(214, 92, 70, 100, ridge, cool, snow);
    peak(389, 73, 113, 84, ridge, cool, snow);
    peak(444, 61, 105, 78, cool, toward(cool, dusk, .14f), snow);
    peak(31, 54, 84, 119, cool, toward(cool, dusk, .14f), snow);
    Color sea = toward(haze, {34, 121, 173, 255}, .61f);
    for (int j = 0; j < 12; ++j)
        rect(0, 128 + 12 * j, 480, 12, toward(sea, toward(sky, ink, .47f), j * .066f));
    for (int i = 0; i < 178; ++i) {
        unsigned s = hash(i * 61u);
        int x = int(s % 480u) + int(4.f * std::sin(seconds * .55f + i));
        int y = 128 + (s >> 13) % 142;
        Color c = alpha(i % 3 ? snow : ink, i % 3 ? 60 : 42);
        int width = 3 + (s >> 9) % 12;
        stroke(x, y, width, c);
        if (i % 7 == 0) stroke(x - 4, y + 2, 6, c);
        if (i % 19 == 0) sparkle(x, y, alpha(snow, 130), seconds * 2.f + i);
    }
    // A half-submerged shelf on each side of the fjord.
    for (int side : {-1, 1}) {
        int base = side < 0 ? 165 : 210;
        for (int i = 0; i < 19; ++i) {
            int x = side < 0 ? 3 * i : 477 - 3 * i;
            int y = base + (i < 13 ? i : 26 - i);
            int h = 3 + (18 - i);
            rect(x, y - h, 3, h, toward(ridge, snow, .56f));
            rect(x, y - h, 3, 2, snow);
            int depth = 5 + int(hash(unsigned(i)) % 3u);
            rect(x, y, 3, depth, i < 13 ? cool : toward(cool, ink, .24f));
            rect(x, y, 3, 1, snow);
            if (i % 3 == 1) rect(x, y + 1, 1, 3, ridge);
            if (i % 4 == 1) stroke(x, y + 5, 5, snow);
        }
    }
}
// A recessed turquoise pool and three parallax-like layers of limestone.
inline void cavern(Color sky,Color water,float seconds){
    Color deep=toward(ink,sky,.39f), moss=toward(water,ink,.55f);
    for(int y=0;y<270;y+=6){
        float t=std::clamp(1-std::abs(160-y)/125.f,0.f,1.f);
        rect(0,y,480,6,toward(deep,moss,t*t));
    }
    for(int layer=0;layer<3;layer++){
        Color rock=toward(sky,ink,.24f+.34f*layer);
        for(int x=-20;x<500;x+=4){
            int ceiling=47-layer*18+int(9*cosf(x*.032f+layer)+5*sinf(x*.09f));
            unsigned n=hash(x/4+100*layer);
            rect(x,0,4,ceiling+n%5,rock);
            if(n%6==0){
                int h=12+n%34;
                for(int i=0;i<4;i++)rect(x+i*2,ceiling-4,15-i*4,h*(i+1)/4,rock);
            }
        }
        for(int i=0;i<14;i++){
            unsigned n=hash(358*layer+i+127);
            int x=i*40-22+n%20;
            if(layer==2&&x>65&&x<407)continue;
            int w=8+n%18+layer*5,bottom=160+layer*43;
            int height=52+n%65;
            for(int h=0;h<height;h+=4){
                int width=std::max(1,int(w*(1.f-float(h)/height)));
                rect(x-width,bottom-h,2*width,4,rock);
                rect(x-width,bottom-h,width,4,toward(rock,water,.11f));
            }
            if(layer==2)for(int h=0;h<4;h++){
                int top=bottom-height/2+int(h*5);
                rect(x+5*h-14,top,6,6,toward(moss,water,.74f));
                stroke(x+5*h-14,top,4,water);
                rect(x+5*h-12,top+6,2,9,moss);
            }
        }
    }
    for(int i=0;i<82;i++){
        unsigned n=hash(i+64);
        int y=162+n%107;
        stroke(n/173%480,y,4+n%16,alpha(water,Byte(28+14*sinf(seconds*2+i))));
        if(i%4==0)dot(n%480,42+n%120,alpha(water,Byte(145+78*cosf(seconds+i))));
    }
}
inline void moonsea(Color sky,Color sea,float seconds){
    Color violet={152,79,180,255};
    for(int y=0;y<270;y+=4){
        Color c=y<113?toward(sky,violet,.74f*y/112):toward(sea,ink,(y-112)/152.f);
        rect(0,y,480,4,c);
    }
    for(int i=0;i<72;i++){
        unsigned n=hash(i+8);
        dot(n%480,(n/523)%104,alpha(glint,Byte(145+87*sinf(seconds*2+i))));
    }
    for(int i=-22;i<=22;i++){
        int r=int(std::sqrt(22*22-i*i));
        stroke(386-r,66+i,r*2,toward(glint,sea,.16f));
    }
    for(int i=0;i<120;i++){
        unsigned n=hash(i+148);
        int x=n%480,y=114+n/498%156;
        stroke(x+int(4*sinf(seconds+i)),y,5+n%20,alpha(glint,Byte(26+n%27)));
        if(i%3==0)stroke(366+n%32,y,9+n%29,alpha(glint,Byte(60+35*cosf(seconds*2+i))));
    }
    for(int i=0;i<35;i++){
        unsigned n=hash(i+411);
        int x=i*15-5;
        int h=3+n%13;
        rect(x,114-h,16,h,ink);
        stroke(x,114-h,12,toward(violet,glint,.35f));
    }
}
} // namespace paint

// Explicit variant for games whose sky palettes change during the day.
inline void scenicBackdrop(Color sky, Color horizon, float seconds, bool polar) {
    using namespace paint;
    sky.a = horizon.a = 255;
    Color haze = toward(horizon, sun, .13f);
    for (int i = 0; i < 18; ++i)
        rect(0, i * 8, 480, 8, toward(sky, haze, std::min(1.f, .068f * i)));
    int cx = polar ? 365 : 102, cy = polar ? 52 : 58;
    for (int i = -25; i <= 25; ++i) {
        int r = int(std::sqrt(float(26 * 26 - i * i)));
        stroke(cx - r, cy + i, 2 * r, alpha(sun, 33));
        if (std::abs(i) <= 14) {
            int half = int(std::sqrt(float(15 * 15 - i * i)));
            stroke(cx - half, cy + i, 2 * half, toward(sun, haze, .13f));
        }
    }
    for (int i = 0; i < 7; ++i) {
        int x = int(std::fmod(130.f + 93.f * i + seconds * (1 + i % 3), 620.f)) - 70;
        int y = 24 + (29 * i) % 66;
        cloud(x, y, i % 3 ? 1 : 2, toward(haze, glint, .21f), toward(haze, sun, .63f));
    }
    if (polar) fjord(sky, haze, seconds);
    else valley(sky, haze, seconds);
}
inline void backdrop(Color sky, Color horizon, float seconds) {
    bool polar = horizon.b > horizon.r + 5 && horizon.b + 7 >= horizon.g;
    scenicBackdrop(sky, horizon, seconds, polar);
}
} // namespace iso
