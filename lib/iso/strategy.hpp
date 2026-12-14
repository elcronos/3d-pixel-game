#pragma once
#include <algorithm>
#include <cstdint>

namespace iso::strategy {

// A single production slot. Choose a clock (turns, fixed ticks, days) and call
// tick once per unit. The finished batch stays available until collected.
class Batch {
    int remaining_ = 0, quantity_ = 0;
public:
    bool idle() const { return quantity_ == 0; }
    bool ready() const { return !idle() && remaining_ == 0; }
    int remaining() const { return remaining_; }
    bool start(int duration, int quantity = 1) {
        if (!idle() || duration < 0 || quantity < 1) return false;
        remaining_ = duration;
        quantity_ = quantity;
        return true;
    }
    // True only on the transition to ready. Zero-duration batches start ready.
    bool tick(int units = 1) {
        if (remaining_ == 0 || units <= 0) return false;
        remaining_ -= std::min(remaining_, units);
        return ready();
    }
    int take() {
        if (!ready()) return 0;
        int result = quantity_;
        quantity_ = 0;
        return result;
    }
};

// Ping-pong index over an inclusive range. Phase offsets are measured in
// steps, dwell in clock units per step. Both directions and negative phases
// are supported. Evaluate at turn+1 to show a player the next patrol beat.
inline int shuttle(int turn, int first, int last, int phase = 0, int dwell = 1) {
    std::int64_t distance = std::int64_t(last) - first;
    if (!distance) return first;
    std::int64_t span = distance < 0 ? -distance : distance;
    auto position = (std::int64_t(std::max(0, turn)) / std::max(1, dwell) + phase) % (2 * span);
    if (position < 0) position += 2 * span;
    if (position > span) position = 2 * span - position;
    return int(first + (distance < 0 ? -position : position));
}

// Trace one grid axis, omitting the origin and the first opaque cell.
// The caller's blocks(x,y) includes board bounds. Feed the same visited
// cells to the visual forecast and the rules so the two cannot diverge.
template<class Blocks, class Visit>
void ray(int x, int y, int dx, int dy, int length, Blocks blocks, Visit visit) {
    if ((dx == 0) == (dy == 0)) return;
    dx = (dx > 0) - (dx < 0);
    dy = (dy > 0) - (dy < 0);
    for (int i = 0; i < length; ++i) {
        x += dx;
        y += dy;
        if (blocks(x,y)) break;
        visit(x,y);
    }
}

} // namespace iso::strategy
