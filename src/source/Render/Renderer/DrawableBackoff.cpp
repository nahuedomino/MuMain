#include "DrawableBackoff.h"

namespace Render::Renderer
{
DrawableBackoff& DrawableBackoffOfRenderer()
{
    static DrawableBackoff backoff;
    return backoff;
}
} // namespace Render::Renderer
