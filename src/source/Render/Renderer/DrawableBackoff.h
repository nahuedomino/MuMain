// A pause in asking for a swapchain texture after the system had none to give.
#pragma once

#include <chrono>

namespace Render::Renderer
{
// On macOS, asking for a swapchain texture ([CAMetalLayer nextDrawable]) waits up to 1 s when the system holds
// them all, and then returns none: with the display asleep or the screen locked, macOS still calls the window
// visible but stops showing it. Every frame then waited that second, and the game loop (packets, MU Helper) ran at
// about one turn per second while the player was away. After such a slow miss the renderer stops asking for a
// while and skips its frames like those of a window out of sight; one try per pause costs at most that second.
class DrawableBackoff
{
public:
    using Clock = std::chrono::steady_clock;

    // A miss that took this long is the system holding the textures, not a frame that just isn't free yet.
    static constexpr Clock::duration SlowMiss = std::chrono::milliseconds(250);
    static constexpr Clock::duration Pause = std::chrono::seconds(5);

    [[nodiscard]] bool Paused(Clock::time_point now) const
    {
        return now < m_pausedUntil;
    }

    // Notes an acquire that started and ended at the given times; returns whether it started a pause.
    bool Acquired(Clock::time_point started, Clock::time_point ended, bool gotTexture)
    {
        if (gotTexture)
        {
            m_pausedUntil = {};
            return false;
        }
        if (ended - started < SlowMiss)
        {
            return false;
        }
        m_pausedUntil = ended + Pause;
        return true;
    }

private:
    Clock::time_point m_pausedUntil{};
};

// The renderer's; the game loop paces its turns like those of a window out of sight while it's paused.
DrawableBackoff& DrawableBackoffOfRenderer();
} // namespace Render::Renderer
