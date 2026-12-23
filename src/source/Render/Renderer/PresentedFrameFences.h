// The fences of the frames handed to the display, and a wait for a free frame that gives up after a cap.
#pragma once

#include <SDL3/SDL_gpu.h>

#include <chrono>
#include <cstddef>
#include <deque>

namespace Render::Renderer
{
// SDL_WaitForGPUSwapchain and SDL_WaitAndAcquireGPUSwapchainTexture wait for the frame as many frames back as may be
// in flight, without a time limit (on Metal they spin until it's done). A window going out of sight, or a GPU that
// stops presenting, then held the whole game loop: no packets, no pings, no MU Helper, until the server dropped the
// client. This keeps those frames' fences itself and waits for the oldest only up to a cap; past it the frame is
// skipped and the game loop goes on.
class PresentedFrameFences
{
public:
    using Clock = std::chrono::steady_clock;

    struct Calls
    {
        decltype(&SDL_QueryGPUFence) query = &SDL_QueryGPUFence;
        decltype(&SDL_ReleaseGPUFence) release = &SDL_ReleaseGPUFence;
        Clock::time_point (*now)() = &Clock::now;
        // Between two queries of the same fence; gets how long the wait has lasted so far.
        void (*idle)(Clock::duration waited) = &IdleBetweenQueries;
    };

    // SDL's default; the renderer doesn't change it (SDL_SetGPUAllowedFramesInFlight).
    static constexpr std::size_t FramesInFlight = 2;

    PresentedFrameFences() = default;
    explicit PresentedFrameFences(Calls calls);
    ~PresentedFrameFences() = default;
    PresentedFrameFences(const PresentedFrameFences&) = delete;
    PresentedFrameFences& operator=(const PresentedFrameFences&) = delete;

    // Takes ownership of the fence of a submitted frame that drew into the swapchain.
    void Add(SDL_GPUDevice* device, SDL_GPUFence* fence);
    // True once fewer than FramesInFlight frames are on the GPU, so a swapchain texture is free; false when the
    // oldest frame didn't finish within the cap.
    [[nodiscard]] bool WaitForFreeFrame(SDL_GPUDevice* device, Clock::duration cap);
    // Releases every fence, before the device goes away.
    void Clear(SDL_GPUDevice* device);
    [[nodiscard]] std::size_t Count() const
    {
        return m_fences.size();
    }

    static void IdleBetweenQueries(Clock::duration waited);

private:
    void ReleaseFinished(SDL_GPUDevice* device);
    void ReleaseOldest(SDL_GPUDevice* device);

    Calls m_calls;
    std::deque<SDL_GPUFence*> m_fences;
};
} // namespace Render::Renderer
