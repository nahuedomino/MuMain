// What a client away from its window (frames skipped for a long time) keeps: one queued upload per texture, and a
// pause in asking for swapchain textures the system doesn't give.

#include <doctest.h>

#include "Render/Renderer/DrawableBackoff.h"
#include "Render/Renderer/TextureUpdateQueue.h"

#include <chrono>
#include <cstdint>
#include <vector>

using Render::Renderer::DrawableBackoff;
using Render::Renderer::QueueLatestPerTexture;

namespace
{
struct FakeUpdate
{
    const void* gpuTexture;
    std::uint8_t pixel;
};

int textureA = 0;
int textureB = 0;

using Clock = DrawableBackoff::Clock;
constexpr Clock::time_point At(int ms)
{
    return Clock::time_point{} + std::chrono::hours(1) + std::chrono::milliseconds(ms);
}
} // namespace

TEST_CASE("updates of one texture queued during skipped frames leave only the last")
{
    std::vector<FakeUpdate> queue;
    for (int tick = 0; tick < 100000; ++tick)
    {
        QueueLatestPerTexture(queue, FakeUpdate{&textureA, static_cast<std::uint8_t>(tick)});
    }

    REQUIRE(queue.size() == 1u);
    CHECK(queue[0].gpuTexture == &textureA);
    CHECK(queue[0].pixel == static_cast<std::uint8_t>(99999));
}

TEST_CASE("updates of other textures stay queued")
{
    std::vector<FakeUpdate> queue;
    QueueLatestPerTexture(queue, FakeUpdate{&textureA, 1});
    QueueLatestPerTexture(queue, FakeUpdate{&textureB, 2});
    QueueLatestPerTexture(queue, FakeUpdate{&textureA, 3});

    REQUIRE(queue.size() == 2u);
    CHECK(queue[0].gpuTexture == &textureB);
    CHECK(queue[0].pixel == 2);
    CHECK(queue[1].gpuTexture == &textureA);
    CHECK(queue[1].pixel == 3);
}

TEST_CASE("a quick miss doesn't pause asking for swapchain textures")
{
    DrawableBackoff backoff;
    CHECK_FALSE(backoff.Acquired(At(0), At(5), false));
    CHECK_FALSE(backoff.Paused(At(6)));
}

TEST_CASE("a slow miss pauses asking until the pause is over")
{
    DrawableBackoff backoff;
    CHECK(backoff.Acquired(At(0), At(1000), false));

    CHECK(backoff.Paused(At(1000)));
    CHECK(backoff.Paused(At(5999)));
    CHECK_FALSE(backoff.Paused(At(6000)));
}

TEST_CASE("a texture got ends a pause")
{
    DrawableBackoff backoff;
    backoff.Acquired(At(0), At(1000), false);

    CHECK_FALSE(backoff.Acquired(At(1000), At(1300), true));
    CHECK_FALSE(backoff.Paused(At(1301)));
}

TEST_CASE("a slow acquire that got a texture doesn't pause")
{
    DrawableBackoff backoff;
    CHECK_FALSE(backoff.Acquired(At(0), At(900), true));
    CHECK_FALSE(backoff.Paused(At(901)));
}
