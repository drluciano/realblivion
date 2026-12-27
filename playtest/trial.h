#pragma once

#include <cstdint>
#include <deque>
#include <stdexcept>
#include <vector>

namespace rb {
using Time = std::int64_t; // 100 ns on the Windows performance counter clock
constexpr Time ms = 10000;
constexpr Time before = 250 * ms, after = 1400 * ms;
constexpr Time spacing = 15 * ms;

struct Frame {
    Time time;
    std::vector<unsigned char> bgra;
};

struct Swing {
    Time lastUp{}, firstDown{}, firstUp{};
    std::deque<Frame> frames;
};

class Pair {
    Time lastPoll{}, lastFrame{};
    bool held{};
    Swing current;
public:
    std::vector<Swing> finished;

    bool done() const { return finished.size() == 2; }

    void poll(Time time, bool down) {
        if (done() || time <= lastPoll) throw std::runtime_error("Invalid input clock.");
        if (down && !held) {
            if (current.firstDown || (!finished.empty() && time - finished.back().firstDown < 2 * 1000 * ms))
                throw std::runtime_error("Swings too close together. Wait at least two seconds.");
            if (!lastPoll || current.frames.empty() || current.frames.front().time > time - 100 * ms)
                throw std::runtime_error("No lead-in. Wait for the game capture border, then count one second.");
            current.lastUp = lastPoll;
            current.firstDown = time;
        }
        if (!down && held) current.firstUp = time;
        held = down;
        lastPoll = time;
    }

    bool wanted(Time t) const {
        return !done() && t > lastFrame && t - lastFrame >= spacing;
    }

    void add(Frame frame) {
        if (!wanted(frame.time)) return;
        lastFrame = frame.time;
        auto& frames = current.frames;
        const auto edge = (current.firstDown ? current.firstDown : lastFrame) - before;
        while (!frames.empty() && frames.front().time < edge) frames.pop_front();
        frames.push_back(std::move(frame));
        if (current.firstDown && lastFrame - current.firstDown >= after) {
            if (!current.firstUp) throw std::runtime_error("Use a single quick attack, then release.");
            if (frames.size() < 8 || frames.front().time >= current.lastUp)
                throw std::runtime_error("Too few frames around the click. Try borderless windowed mode.");
            finished.push_back(std::move(current));
            current = {};
        }
    }
};
}
