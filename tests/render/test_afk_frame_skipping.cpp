// What a client away from its window (frames skipped for a long time) keeps: one queued upload per texture.

#include <doctest.h>

#include "Render/Renderer/TextureUpdateQueue.h"

#include <cstdint>
#include <vector>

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
