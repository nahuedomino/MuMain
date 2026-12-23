// The texture uploads waiting for the next drawn frame's copy pass.
#pragma once

#include <utility>
#include <vector>

namespace Render::Renderer
{
// Queues an update of a whole texture in place of any earlier one still waiting for it. The game rewrites some
// textures every tick (the guild mark, once per player shown), but only a drawn frame takes the queue, and the
// game ticks on while frames are skipped (window out of sight, no drawable). Appending, the queue grew for as long
// as the client was away, by GB in half an hour, and the first frame drawn on return uploaded each copy into a new
// version of the same texture (SDL cycles a texture its own command buffer still uses), which took minutes or
// never ended. The result is the same: a frame's draws read the texture after its copy pass, so only the last write
// shows. The queue holds at most one update per texture.
template <class Update> void QueueLatestPerTexture(std::vector<Update>& queue, Update update)
{
    std::erase_if(queue, [&update](const Update& queued) { return queued.gpuTexture == update.gpuTexture; });
    queue.push_back(std::move(update));
}
} // namespace Render::Renderer
