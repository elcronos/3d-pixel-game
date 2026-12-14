#pragma once
// Small, deterministic primitives for real-time and turn-based adventures.
// All durations are in caller-owned ticks. No world, input or rendering dependency.
#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

namespace iso::adventure {

// Construct with 0 <= value <= capacity. spend is atomic, drain saturates.
// gain and drain return the amount actually transferred.
struct Meter {
    int value, capacity;
    bool empty() const { return value == 0; }
    int gain(int amount) {
        int n = std::clamp(amount, 0, capacity - value);
        value += n;
        return n;
    }
    int drain(int amount) {
        int n = std::clamp(amount, 0, value);
        value -= n;
        return n;
    }
    bool spend(int amount) {
        if (amount < 0 || amount > value) return false;
        value -= amount;
        return true;
    }
};

// Advance once per tick before contacts. Multiple simultaneous hits share grace.
struct Vitality {
    Meter health;
    int protectedFor = 0;
    void tick() { if (protectedFor > 0) --protectedFor; }
    bool hit(int damage, int graceTicks) {
        if (protectedFor > 0 || health.empty() || damage <= 0) return false;
        health.drain(damage);
        protectedFor = std::max(0, graceTicks);
        return true;
    }
};

// Increasing XP cost. Return the number of levels gained, preserving surplus.
struct Progress {
    int level = 1, xp = 0, threshold = 3, growth = 1;
    int earn(int amount) {
        int levels = 0;
        xp += std::max(0, amount);
        while (threshold > 0 && xp >= threshold) {
            xp -= threshold;
            ++level;
            ++levels;
            threshold += growth;
        }
        return levels;
    }
};

// xorshift32 with explicit state for reproducible maps and replays.
struct Random {
    std::uint32_t seed = 1;
    std::uint32_t next() {
        if (!seed) seed = 1;
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed;
    }
    int below(int n) { return n > 1 ? int(next() % std::uint32_t(n)) : 0; }
};

// Odd square map with one-cell walls. Randomized depth-first generation,
// optional loops, and a shortest-path first step through the current floor.
// Customize cells[y*N+x] after carving to add doors or additional chambers.
template<int N>
struct Maze {
    static_assert(N >= 5 && N % 2 == 1);
    using Point = std::pair<int,int>;
    static constexpr std::array<Point,4> directions{{{1,0},{0,1},{-1,0},{0,-1}}};
    std::array<bool,N*N> cells{};
    bool floor(int x, int y) const {
        return x >= 0 && y >= 0 && x < N && y < N && cells[y*N+x];
    }
    void carve(Random& rng, int loopPercent = 0) {
        cells.fill(false);
        std::array<Point,N*N> stack{};
        int size = 1;
        stack[0] = {1,1};
        cells[N+1] = true;
        while (size > 0) {
            auto [x,y] = stack[size-1];
            std::array<Point,4> options{};
            int count = 0;
            for (auto [dx,dy] : directions) {
                int a = x + 2*dx, b = y + 2*dy;
                if (a > 0 && b > 0 && a < N-1 && b < N-1 && !floor(a,b))
                    options[count++] = {a,b};
            }
            if (count == 0) { --size; continue; }
            auto [a,b] = options[rng.below(count)];
            cells[(b+y)/2*N+(a+x)/2] = true;
            cells[b*N+a] = true;
            stack[size++] = {a,b};
        }
        if (loopPercent <= 0) return;
        for (int y=1;y<N-1;++y)
            for (int x=1;x<N-1;++x)
                if ((x+y)%2 && !floor(x,y) && rng.below(100)<loopPercent)
                    cells[y*N+x]=true;
    }

    // Return the origin if already there, blocked or unreachable.
    Point nextStep(int x, int y, int tx, int ty) const {
        if (!floor(x,y) || !floor(tx,ty) || (x==tx && y==ty)) return {x,y};
        std::array<Point,N*N> queue{};
        std::array<bool,N*N> visited{};
        queue[0]={tx,ty};
        visited[ty*N+tx]=true;
        int tail=1;
        for (int head=0;head<tail;++head) {
            auto [a,b]=queue[head];
            for (auto [dx,dy] : directions) {
                int nx=a+dx, ny=b+dy;
                if (nx==x && ny==y) return {a,b};
                if (!floor(nx,ny) || visited[ny*N+nx]) continue;
                visited[ny*N+nx]=true;
                queue[tail++]={nx,ny};
            }
        }
        return {x,y};
    }
};

} // namespace iso::adventure
