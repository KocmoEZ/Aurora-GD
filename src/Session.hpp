#pragma once

#include <chrono>
#include <deque>

// Состояние текущей попытки. Одновременно существует только один PlayLayer.
namespace aurora {
    struct Session {
        using Clock = std::chrono::steady_clock;

        bool tainted = false;       // в этой попытке были читы
        bool hitThisFrame = false;
        bool wasHit = false;
        int frames = 0;
        int hitFrames = 0;
        int noclipHits = 0;
        int jumps = 0;
        int maxCps = 0;
        float fps = 0.f;
        double attemptTime = 0.0;
        std::deque<Clock::time_point> clicks;

        void resetAttempt() {
            hitThisFrame = false;
            wasHit = false;
            frames = 0;
            hitFrames = 0;
            noclipHits = 0;
            jumps = 0;
            maxCps = 0;
            attemptTime = 0.0;
            clicks.clear();
        }

        int cps() {
            auto now = Clock::now();
            while (!clicks.empty() && now - clicks.front() > std::chrono::seconds(1)) {
                clicks.pop_front();
            }
            return static_cast<int>(clicks.size());
        }

        float accuracy() const {
            if (frames == 0) return 100.f;
            return 100.f * static_cast<float>(frames - hitFrames) / static_cast<float>(frames);
        }
    };

    inline Session& session() {
        static Session instance;
        return instance;
    }
}
