#include <doctest.h>

#include "Render/Renderer/PresentedFrameFences.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <vector>

namespace
{
using Fences = Render::Renderer::PresentedFrameFences;
using Clock = Fences::Clock;

// Fence n is the address of done[n]; the GPU finishes it when the test sets done[n].
struct FakeGpu
{
    static inline FakeGpu* active = nullptr;
    std::array<bool, 8> done{};
    std::array<int, 8> releases{};
    Clock::time_point now{};
    int idles = 0;

    FakeGpu()
    {
        active = this;
    }
    ~FakeGpu()
    {
        active = nullptr;
    }

    SDL_GPUFence* Fence(int n)
    {
        return reinterpret_cast<SDL_GPUFence*>(&done[n]);
    }
    int Index(SDL_GPUFence* fence) const
    {
        return static_cast<int>(reinterpret_cast<const bool*>(fence) - done.data());
    }

    static Fences::Calls Calls()
    {
        Fences::Calls calls;
        calls.query = [](SDL_GPUDevice*, SDL_GPUFence* fence) { return active->done[active->Index(fence)]; };
        calls.release = [](SDL_GPUDevice*, SDL_GPUFence* fence) { ++active->releases[active->Index(fence)]; };
        calls.now = [] { return active->now; };
        // Each idle step is a millisecond of the fake clock.
        calls.idle = [](Clock::duration)
        {
            ++active->idles;
            active->now += std::chrono::milliseconds(1);
        };
        return calls;
    }
};

constexpr auto Cap = std::chrono::milliseconds(100);
} // namespace

TEST_CASE("a free frame is there at once while fewer frames than may be in flight are on the GPU")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());

    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    fences.Add(gpu.Fence(0));
    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.idles == 0);
}

TEST_CASE("waiting for a free frame ends when the oldest frame finishes, and gives no fence back")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(gpu.Fence(0));
    fences.Add(gpu.Fence(1));
    gpu.done[0] = true;

    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(fences.Unfinished() == 1);
    CHECK(gpu.releases[0] == 0);
    CHECK(fences.Count() == 2);
}

TEST_CASE("a frame that never finishes holds the wait no longer than the cap")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(gpu.Fence(0));
    fences.Add(gpu.Fence(1));
    const auto start = gpu.now;

    CHECK_FALSE(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.now - start == Cap);
    CHECK(fences.Unfinished() == 2);

    // The next frame waits again and goes on as soon as the GPU catches up.
    gpu.done[0] = true;
    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
}

TEST_CASE("a fence goes back after the next presenting submit, if its frame finished before that submit")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(gpu.Fence(0));
    fences.Add(gpu.Fence(1));
    gpu.done[0] = true;

    fences.FinishedBeforeSubmit(nullptr);
    // Frame 1 finishes during the submit: that submit may not have reclaimed it.
    gpu.done[1] = true;
    fences.ReleaseAfterSubmit(nullptr);
    fences.Add(gpu.Fence(2));
    CHECK(gpu.releases[0] == 1);
    CHECK(gpu.releases[1] == 0);
    CHECK(fences.Count() == 2);

    fences.FinishedBeforeSubmit(nullptr);
    fences.ReleaseAfterSubmit(nullptr);
    CHECK(gpu.releases[1] == 1);
    CHECK(gpu.releases[2] == 0);
    fences.Add(nullptr);
    CHECK(fences.Count() == 1);
}

TEST_CASE("clearing releases every fence once, finished or not")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(gpu.Fence(0));
    fences.Add(gpu.Fence(1));
    fences.Add(gpu.Fence(2));
    gpu.done[0] = true;
    fences.FinishedBeforeSubmit(nullptr);

    fences.Clear(nullptr);
    CHECK(fences.Count() == 0);
    CHECK(gpu.releases[0] == 1);
    CHECK(gpu.releases[1] == 1);
    CHECK(gpu.releases[2] == 1);
}

namespace
{
// SDL's fence handling on Metal, Direct3D 12 and Vulkan alike: a submit takes the fence given back last from the pool
// and resets it, and only then reclaims the submitted frames whose fence reads finished.
struct FakeSdl
{
    static inline FakeSdl* active = nullptr;
    struct Fence
    {
        bool done = false;
        int refs = 0;
    };
    struct Frame
    {
        int fence;
        bool reclaimed = false;
    };
    std::vector<Fence> fences;
    std::vector<int> pool;
    std::vector<Frame> frames;
    int releasedBeforeReclaim = 0;

    FakeSdl()
    {
        active = this;
    }
    ~FakeSdl()
    {
        active = nullptr;
    }

    static SDL_GPUFence* Handle(int fence)
    {
        return reinterpret_cast<SDL_GPUFence*>(static_cast<std::uintptr_t>(fence + 1));
    }
    static int Index(SDL_GPUFence* fence)
    {
        return static_cast<int>(reinterpret_cast<std::uintptr_t>(fence)) - 1;
    }

    // SDL_SubmitGPUCommandBufferAndAcquireFence: the caller holds one reference.
    SDL_GPUFence* Submit()
    {
        int fence;
        if (pool.empty())
        {
            fence = static_cast<int>(fences.size());
            fences.push_back({});
        }
        else
        {
            fence = pool.back();
            pool.pop_back();
        }
        fences[fence] = {false, 1};
        for (Frame& frame : frames)
        {
            frame.reclaimed = frame.reclaimed || fences[frame.fence].done;
        }
        frames.push_back({fence});
        return Handle(fence);
    }

    // The GPU finishes the oldest frame not finished yet.
    void FinishOldest()
    {
        for (const Frame& frame : frames)
        {
            if (!fences[frame.fence].done)
            {
                fences[frame.fence].done = true;
                return;
            }
        }
    }

    [[nodiscard]] int Unreclaimed() const
    {
        int count = 0;
        for (const Frame& frame : frames)
        {
            count += frame.reclaimed ? 0 : 1;
        }
        return count;
    }

    static Fences::Calls Calls()
    {
        Fences::Calls calls;
        calls.query = [](SDL_GPUDevice*, SDL_GPUFence* fence) { return active->fences[Index(fence)].done; };
        calls.release = [](SDL_GPUDevice*, SDL_GPUFence* handle)
        {
            const int fence = Index(handle);
            for (const Frame& frame : active->frames)
            {
                if (frame.fence == fence && !frame.reclaimed)
                {
                    ++active->releasedBeforeReclaim;
                }
            }
            if (--active->fences[fence].refs == 0)
            {
                active->pool.push_back(fence);
            }
        };
        calls.now = [] { return Clock::time_point{}; };
        calls.idle = [](Clock::duration) { active->FinishOldest(); };
        return calls;
    }
};
} // namespace

TEST_CASE("every frame is reclaimed while the GPU runs behind: no fence goes back to SDL before its frame")
{
    FakeSdl sdl;
    Fences fences(FakeSdl::Calls());
    for (int frame = 0; frame < 1000; ++frame)
    {
        // The GPU finishes a frame only while the game waits for one, as when it is the bottleneck.
        REQUIRE(fences.WaitForFreeFrame(nullptr, Cap));
        fences.FinishedBeforeSubmit(nullptr);
        SDL_GPUFence* fence = sdl.Submit();
        // A frame finishing right after the submit is the race that kept frames unreclaimed.
        sdl.FinishOldest();
        fences.ReleaseAfterSubmit(nullptr);
        fences.Add(fence);
        CHECK(sdl.Unreclaimed() <= 4);
    }
    CHECK(sdl.releasedBeforeReclaim == 0);
    CHECK(sdl.fences.size() <= 5);
}
