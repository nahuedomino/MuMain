#include "Render/Renderer/GpuDevice.h"

#include "Render/Renderer/GpuShaderFormats.h"

#include <SDL3/SDL_gpu.h>

#include <string>

namespace Render
{

void FillGpuDeviceProperties(SDL_PropertiesID props, std::string_view configBackend, bool debugMode)
{
    for (const ShaderFormat& entry : kShaderFormats)
    {
        SDL_SetBooleanProperty(props, entry.createProperty, true);
    }
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, debugMode);
    // D3D12 without Resource Binding Tier 2 (Intel Haswell and Broadwell). SDL allows it for apps with at most 8
    // storage resources per shader stage; ours have 2 (skinned_vertex.hlsli, skinned_shadow.hlsli). The property only
    // drops SDL's Tier 2 check, so Tier 2 hardware gets the same device as before.
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN, true);
    AddTargetGpuDeviceProperties(props);
    if (!configBackend.empty() && configBackend != "default")
    {
        SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, std::string(configBackend).c_str());
    }
}

} // namespace Render
