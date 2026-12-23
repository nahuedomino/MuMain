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
//
// A fence goes back to SDL only after SDL has reclaimed its frame. SDL reclaims a finished frame (its buffers and
// textures stop counting as in use) when the next frame is submitted, and on Vulkan only when that frame presents; but
// that submit first takes a fence from SDL's pool and resets it, and the pool hands out the last fence given back. A
// fence given back as soon as its frame finished was taken again by the next submit, reset, and its old frame never
// counted as finished: the buffers it used stayed in use, and every frame after it got new copies (64 MB vertex
// buffers), gigabytes within minutes (1.51.32 and 1.51.33). So a fence seen finished before a presenting submit is
// given back after it (FinishedBeforeSubmit, ReleaseAfterSubmit).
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
    void Add(SDL_GPUFence* fence);
    // True once fewer than FramesInFlight frames are on the GPU, so a swapchain texture is free; false when the
    // oldest frame didn't finish within the cap. Gives no fence back.
    [[nodiscard]] bool WaitForFreeFrame(SDL_GPUDevice* device, Clock::duration cap);
    // Right before submitting a frame that presents: notes the frames finished by now, which that submit reclaims.
    void FinishedBeforeSubmit(SDL_GPUDevice* device);
    // Right after that submit: gives back the fences of the frames FinishedBeforeSubmit noted.
    void ReleaseAfterSubmit(SDL_GPUDevice* device);
    // Releases every fence, before the device goes away.
    void Clear(SDL_GPUDevice* device);
    [[nodiscard]] std::size_t Count() const
    {
        return m_fences.size();
    }

    static void IdleBetweenQueries(Clock::duration waited);

    // Frames not seen finished yet.
    [[nodiscard]] std::size_t Unfinished() const;

private:
    struct Frame
    {
        SDL_GPUFence* fence;
        bool finished;    // Seen finished; the fence stays ours until a submit has reclaimed the frame.
        bool reclaimable; // Finished before the presenting submit under way.
    };

    Calls m_calls;
    std::deque<Frame> m_fences;
};
} // namespace Render::Renderer
