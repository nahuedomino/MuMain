#include "Render/Renderer/PresentedFrameFences.h"

#include <algorithm>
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

void PresentedFrameFences::Add(SDL_GPUFence* fence)
{
    if (fence == nullptr)
    {
        return;
    }
    m_fences.push_back({fence, false, false});
}

std::size_t PresentedFrameFences::Unfinished() const
{
    return static_cast<std::size_t>(
        std::count_if(m_fences.begin(), m_fences.end(), [](const Frame& frame) { return !frame.finished; }));
}

bool PresentedFrameFences::WaitForFreeFrame(SDL_GPUDevice* device, Clock::duration cap)
{
    const auto start = m_calls.now();
    for (Frame& frame : m_fences)
    {
        if (Unfinished() < FramesInFlight)
        {
            return true;
        }
        if (frame.finished)
        {
            continue;
        }
        while (!m_calls.query(device, frame.fence))
        {
            const auto waited = m_calls.now() - start;
            if (waited >= cap)
            {
                return false;
            }
            m_calls.idle(waited);
        }
        frame.finished = true;
    }
    return Unfinished() < FramesInFlight;
}

void PresentedFrameFences::FinishedBeforeSubmit(SDL_GPUDevice* device)
{
    for (Frame& frame : m_fences)
    {
        frame.finished = frame.finished || m_calls.query(device, frame.fence);
        frame.reclaimable = frame.finished;
    }
}

void PresentedFrameFences::ReleaseAfterSubmit(SDL_GPUDevice* device)
{
    std::erase_if(m_fences,
                  [this, device](const Frame& frame)
                  {
                      if (!frame.reclaimable)
                      {
                          return false;
                      }
                      m_calls.release(device, frame.fence);
                      return true;
                  });
}

void PresentedFrameFences::Clear(SDL_GPUDevice* device)
{
    for (const Frame& frame : m_fences)
    {
        m_calls.release(device, frame.fence);
    }
    m_fences.clear();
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
} // namespace Render::Renderer
