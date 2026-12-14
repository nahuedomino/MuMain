#pragma once

#include <SDL3/SDL_gpu.h>

#include <array>
#include <string>

namespace Render
{

// One shader format the build ships: how the device is asked for it, the blob file extension and the entry point.
struct ShaderFormat
{
    SDL_GPUShaderFormat format;
    const char* createProperty;
    const char* extension;
    const char* entrypoint;
};

// In order of preference: a device that accepts several of these gets the first.
inline constexpr std::array kShaderFormats{
    ShaderFormat{SDL_GPU_SHADERFORMAT_SPIRV, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, "spv", "main"},
    ShaderFormat{SDL_GPU_SHADERFORMAT_DXIL, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXIL_BOOLEAN, "dxil", "main"},
    // Shader model 5.1 (fxc), for D3D12 drivers without shader model 6, e.g. Intel Haswell and Broadwell. Every D3D12
    // device accepts it, so it must come after DXIL.
    ShaderFormat{SDL_GPU_SHADERFORMAT_DXBC, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXBC_BOOLEAN, "dxbc", "main"},
    // spirv-cross renames "main" to "main0" in MSL because Metal reserves "main".
    ShaderFormat{SDL_GPU_SHADERFORMAT_MSL, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN, "msl", "main0"},
};

// The first shipped format among `accepted` (SDL_GetGPUShaderFormats), or nullptr when the device takes none.
[[nodiscard]] inline const ShaderFormat* PickShaderFormat(SDL_GPUShaderFormat accepted)
{
    for (const ShaderFormat& entry : kShaderFormats)
    {
        if (accepted & entry.format)
        {
            return &entry;
        }
    }
    return nullptr;
}

// The shipped extensions, "spv, dxil, dxbc, msl", for error messages.
[[nodiscard]] inline std::string ShaderFormatNames()
{
    std::string names;
    for (const ShaderFormat& entry : kShaderFormats)
    {
        names += names.empty() ? "" : ", ";
        names += entry.extension;
    }
    return names;
}

} // namespace Render
