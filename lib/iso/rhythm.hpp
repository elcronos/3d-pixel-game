#pragma once
// Deterministic chart timing in simulation ticks. The hit window is inclusive.
// Use a positive interval and independent Beat sections for tempo changes.
namespace iso::rhythm {
struct Beat {
    int first, interval, window;
    constexpr int center(int index) const {return first+index*interval;}
    constexpr int offset(int tick,int index) const {return tick-center(index);}
    constexpr bool accepts(int tick,int index) const {
        int error=offset(tick,index);
        return error>=-window && error<=window;
    }
    constexpr bool missed(int tick,int index) const {return offset(tick,index)>window;}
};
}
