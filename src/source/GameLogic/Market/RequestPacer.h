#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

// MU Volta: the global market server drops a player's request that comes less than 300 ms after the previous one,
// so the client queues its market requests and sends them one at a time, at least `interval` apart.
namespace GameLogic::Market
{
inline constexpr std::chrono::milliseconds RequestInterval{350};

class RequestPacer
{
public:
    using Clock = std::chrono::steady_clock;

    explicit RequestPacer(Clock::duration interval = RequestInterval) : m_interval(interval) {}

    // Queues a request packet (C1 <length> FB <sub code> ...). A queued request with the same sub code is replaced
    // in its place: a newer search or page makes the older one pointless.
    void Enqueue(std::vector<std::uint8_t> packet);

    // The request to send at `now`: the oldest queued one, once `interval` has passed since the last one sent.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> Next(Clock::time_point now);

    [[nodiscard]] bool IsEmpty() const
    {
        return m_queue.empty();
    }

private:
    Clock::duration m_interval;
    std::optional<Clock::time_point> m_lastSent;
    std::deque<std::vector<std::uint8_t>> m_queue;
};

// The market requests of the game.
RequestPacer& MarketRequests();
} // namespace GameLogic::Market
