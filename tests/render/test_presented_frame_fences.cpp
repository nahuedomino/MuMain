#include <doctest.h>

#include "Render/Renderer/PresentedFrameFences.h"

#include <array>
#include <chrono>
#include <cstdint>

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
    fences.Add(nullptr, gpu.Fence(0));
    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.idles == 0);
}

TEST_CASE("waiting for a free frame ends when the oldest frame finishes")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(nullptr, gpu.Fence(0));
    fences.Add(nullptr, gpu.Fence(1));
    gpu.done[0] = true;

    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.releases[0] == 1);
    CHECK(gpu.releases[1] == 0);
    CHECK(fences.Count() == 1);
}

TEST_CASE("a frame that never finishes holds the wait no longer than the cap")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(nullptr, gpu.Fence(0));
    fences.Add(nullptr, gpu.Fence(1));
    const auto start = gpu.now;

    CHECK_FALSE(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.now - start == Cap);
    CHECK(fences.Count() == 2);

    // The next frame waits again and goes on as soon as the GPU catches up.
    gpu.done[0] = true;
    CHECK(fences.WaitForFreeFrame(nullptr, Cap));
    CHECK(gpu.releases[0] == 1);
}

TEST_CASE("finished frames are released when the next one is added")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(nullptr, gpu.Fence(0));
    gpu.done[0] = true;
    fences.Add(nullptr, gpu.Fence(1));

    CHECK(gpu.releases[0] == 1);
    CHECK(fences.Count() == 1);
    fences.Add(nullptr, nullptr);
    CHECK(fences.Count() == 1);
}

TEST_CASE("clearing releases every fence once, finished or not")
{
    FakeGpu gpu;
    Fences fences(FakeGpu::Calls());
    fences.Add(nullptr, gpu.Fence(0));
    fences.Add(nullptr, gpu.Fence(1));
    fences.Add(nullptr, gpu.Fence(2));

    fences.Clear(nullptr);
    CHECK(fences.Count() == 0);
    CHECK(gpu.releases[0] == 1);
    CHECK(gpu.releases[1] == 1);
    CHECK(gpu.releases[2] == 1);
}
