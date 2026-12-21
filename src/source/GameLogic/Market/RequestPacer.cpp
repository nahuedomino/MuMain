#include "stdafx.h"
#include "GameLogic/Market/RequestPacer.h"

#include <algorithm>

namespace GameLogic::Market
{
namespace
{
constexpr std::size_t SubCodeIndex = 3;

std::uint8_t SubCodeOf(const std::vector<std::uint8_t>& packet)
{
    return packet.size() > SubCodeIndex ? packet[SubCodeIndex] : 0;
}
} // namespace

void RequestPacer::Enqueue(std::vector<std::uint8_t> packet)
{
    const std::uint8_t subCode = SubCodeOf(packet);
    const auto queued = std::find_if(m_queue.begin(), m_queue.end(), [subCode](const std::vector<std::uint8_t>& other)
                                     { return SubCodeOf(other) == subCode; });
    if (queued != m_queue.end())
    {
        *queued = std::move(packet);
        return;
    }

    m_queue.push_back(std::move(packet));
}

std::optional<std::vector<std::uint8_t>> RequestPacer::Next(Clock::time_point now)
{
    if (m_queue.empty())
        return std::nullopt;

    if (m_lastSent && now - *m_lastSent < m_interval)
        return std::nullopt;

    m_lastSent = now;
    auto packet = std::move(m_queue.front());
    m_queue.pop_front();
    return packet;
}

RequestPacer& MarketRequests()
{
    static RequestPacer pacer;
    return pacer;
}
} // namespace GameLogic::Market
