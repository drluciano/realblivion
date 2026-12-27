#pragma once

#include <cstdint>
#include <deque>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rb {
using Time = std::int64_t; // 100 ns on the Windows performance counter clock
constexpr Time ms = 10000;
constexpr Time before = 250 * ms, after = 1400 * ms;
constexpr Time spacing = 15 * ms;

struct Frame {
    Time time;
    std::vector<unsigned char> jpeg;
};

struct Press {
    Time lastUp{}, firstDown{}, firstUp{};
};

class Encounter {
    Time lastPoll{}, lastFrame{};
    bool held{};
    std::deque<Frame> pending;
    std::size_t retainedBytes{};

    void expire(Time now) {
        while (!pending.empty() && pending.front().time < now - before) pending.pop_front();
    }

    void retain(Frame frame) {
        retainedBytes += frame.jpeg.size();
        frames.push_back(std::move(frame));
    }
public:
    std::vector<Press> presses;
    std::vector<Frame> frames;

    bool limited() const { return retainedBytes >= 256 * 1024 * 1024 || presses.size() >= 128; }
    bool done() const {
        return limited() || (presses.size() >= 2 && lastFrame >= presses.back().firstDown + after);
    }

    void poll(Time time, bool down) {
        if (done() || time <= lastPoll) throw std::runtime_error("Invalid input clock.");
        if (down && !held && lastPoll) {
            presses.push_back({lastPoll, time, 0});
            expire(time);
            while (!pending.empty()) {
                retain(std::move(pending.front()));
                pending.pop_front();
            }
        }
        if (!down && held && !presses.empty()) presses.back().firstUp = time;
        held = down;
        lastPoll = time;
    }

    bool wanted(Time t) const {
        return !done() && t > lastFrame && t - lastFrame >= spacing;
    }

    void add(Frame frame) {
        if (!wanted(frame.time)) return;
        // Keep the union of all press windows. Earlier clicks remain visible
        // even when a new press arrives during the previous recovery.
        const bool active = !presses.empty() && lastFrame < presses.back().firstDown + after &&
            frame.time <= presses.back().firstDown + after + before;
        lastFrame = frame.time;
        if (active) {
            // A late frame can still belong to the preceding press.
            for (auto p = presses.rbegin(); p != presses.rend(); ++p) {
                if (frame.time > p->firstDown + after + before) break;
                if (frame.time >= p->firstDown - before) {
                    retain(std::move(frame));
                    break;
                }
            }
        } else {
            expire(lastFrame);
            pending.push_back(std::move(frame));
        }
    }
};
}
