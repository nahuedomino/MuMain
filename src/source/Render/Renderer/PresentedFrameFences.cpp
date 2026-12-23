#include "Render/Renderer/PresentedFrameFences.h"

#include <thread>

namespace Render::Renderer
{
namespace
{
// A frame normally finishes within a display refresh: spin that long for the lowest latency, then sleep.
constexpr auto SpinBeforeSleeping = std::chrono::milliseconds(2);
constexpr auto SleepBetweenQueries = std::chrono::milliseconds(1);
} // namespace

PresentedFrameFences::PresentedFrameFences(Calls calls) : m_calls(calls) {}

void PresentedFrameFences::Add(SDL_GPUDevice* device, SDL_GPUFence* fence)
{
    if (fence == nullptr)
    {
        return;
    }
    m_fences.push_back(fence);
    // A frame submitted while another wait timed out leaves more than FramesInFlight; the oldest beyond that are
    // waited for along with the newest anyway, so only finished ones go.
    ReleaseFinished(device);
}

bool PresentedFrameFences::WaitForFreeFrame(SDL_GPUDevice* device, Clock::duration cap)
{
    ReleaseFinished(device);
    const auto start = m_calls.now();
    while (m_fences.size() >= FramesInFlight)
    {
        if (m_calls.query(device, m_fences.front()))
        {
            ReleaseOldest(device);
            continue;
        }
        const auto waited = m_calls.now() - start;
        if (waited >= cap)
        {
            return false;
        }
        m_calls.idle(waited);
    }
    return true;
}

void PresentedFrameFences::Clear(SDL_GPUDevice* device)
{
    while (!m_fences.empty())
    {
        ReleaseOldest(device);
    }
}

void PresentedFrameFences::IdleBetweenQueries(Clock::duration waited)
{
    if (waited < SpinBeforeSleeping)
    {
        std::this_thread::yield();
        return;
    }
    std::this_thread::sleep_for(SleepBetweenQueries);
}

void PresentedFrameFences::ReleaseFinished(SDL_GPUDevice* device)
{
    while (!m_fences.empty() && m_calls.query(device, m_fences.front()))
    {
        ReleaseOldest(device);
    }
}

void PresentedFrameFences::ReleaseOldest(SDL_GPUDevice* device)
{
    m_calls.release(device, m_fences.front());
    m_fences.pop_front();
}
} // namespace Render::Renderer
