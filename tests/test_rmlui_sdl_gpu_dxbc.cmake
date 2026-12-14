cmake_minimum_required(VERSION 3.25)

# RmlUi's SDL_gpu renderer gets DXBC shaders for D3D12 devices without shader model 6 (src/CMakeLists.txt). Checks
# that cmake/patches/rmlui-sdl-gpu-dxbc.patch applies to the submodule's renderer and picks DXBC after DXIL, and that
# src/shaders/rmlui-dxbc/ has one DXBC blob for each of the submodule's shaders and nothing else, so a shader added or
# removed upstream is noticed.

foreach(variable IN ITEMS MU_REPO_ROOT MU_WORK_DIR)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "${variable} is required")
    endif()
endforeach()

set(rmlui "${MU_REPO_ROOT}/src/ThirdParty/RmlUi")
set(copy "${MU_WORK_DIR}/rmlui-sdl-gpu-dxbc")
file(REMOVE_RECURSE "${copy}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${rmlui}" "-DFILES=Backends/RmlUi_Renderer_SDL_GPU.cpp"
            "-DOUTPUT_DIR=${copy}" "-DPATCH_FILE=${MU_REPO_ROOT}/cmake/patches/rmlui-sdl-gpu-dxbc.patch"
            -P "${MU_REPO_ROOT}/cmake/PatchSourceCopy.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "The RmlUi patch does not apply:\n${output}")
endif()
file(READ "${copy}/Backends/RmlUi_Renderer_SDL_GPU.cpp" renderer)
string(FIND "${renderer}" "SDL_GPU_SHADERFORMAT_DXIL)" dxil_at)
string(FIND "${renderer}" "SDL_GPU_SHADERFORMAT_DXBC)" dxbc_at)
if(dxbc_at EQUAL -1 OR dxbc_at LESS dxil_at)
    message(FATAL_ERROR "The patched renderer must pick DXBC, and only after DXIL")
endif()

file(GLOB sources LIST_DIRECTORIES FALSE "${rmlui}/Backends/RmlUi_SDL_GPU/*.vert" "${rmlui}/Backends/RmlUi_SDL_GPU/*.frag")
file(GLOB blobs LIST_DIRECTORIES FALSE "${MU_REPO_ROOT}/src/shaders/rmlui-dxbc/*.dxbc")
set(source_names "")
foreach(source IN LISTS sources)
    get_filename_component(name "${source}" NAME_WE)
    list(APPEND source_names "${name}")
endforeach()
set(blob_names "")
foreach(blob IN LISTS blobs)
    get_filename_component(name "${blob}" NAME_WE)
    list(APPEND blob_names "${name}")
    file(READ "${blob}" magic LIMIT 4 HEX)
    if(NOT magic STREQUAL "44584243")
        message(FATAL_ERROR "${blob} is not DXBC")
    endif()
endforeach()
list(SORT source_names)
list(SORT blob_names)
if(NOT source_names OR NOT source_names STREQUAL blob_names)
    message(FATAL_ERROR "RmlUi shaders (${source_names}) and their DXBC blobs (${blob_names}) differ")
endif()
