cmake_minimum_required(VERSION 3.25)

# cmake/PatchSourceCopy.cmake with cmake/patches/sdl-3.4.8-d3d12-dxbc-blit.patch gives SDL's D3D12 backend blit shaders every D3D12 device runs (DXBC, shader model
# 5.1), where SDL 3.4.8 has DXIL only and its blits crash without shader model 6 (src/CMakeLists.txt). Checks that the
# patch applies to the submodule's SDL, that the copy's six blit shaders are SM 5.1 and the backend creates them as
# DXBC, that a second run writes nothing, and that the submodule stays unmodified.

foreach(variable IN ITEMS MU_REPO_ROOT MU_WORK_DIR)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "${variable} is required")
    endif()
endforeach()

set(sdl "${MU_REPO_ROOT}/src/ThirdParty/SDL")
if(NOT EXISTS "${sdl}/src/gpu/d3d12/SDL_gpu_d3d12.c")
    message(FATAL_ERROR "The SDL submodule is not checked out at ${sdl}")
endif()
set(copy "${MU_WORK_DIR}/sdl-d3d12-dxbc-blit")
file(REMOVE_RECURSE "${copy}")

function(run_patch)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${sdl}" "-DOUTPUT_DIR=${copy}"
                "-DFILES=src/gpu/d3d12/SDL_gpu_d3d12.c|src/gpu/d3d12/D3D12_Blit.h"
                "-DPATCH_FILE=${MU_REPO_ROOT}/cmake/patches/sdl-3.4.8-d3d12-dxbc-blit.patch"
                -P "${MU_REPO_ROOT}/cmake/PatchSourceCopy.cmake"
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "PatchSourceCopy.cmake failed:\n${output}")
    endif()
endfunction()

run_patch()
file(READ "${copy}/src/gpu/d3d12/D3D12_Blit.h" header)
string(REGEX MATCHALL "\n(vs|ps)_5_1\n" sm51 "${header}")
list(LENGTH sm51 sm51_count)
if(NOT sm51_count EQUAL 6)
    message(FATAL_ERROR "The patched D3D12_Blit.h has ${sm51_count} shader model 5.1 shaders, not 6")
endif()
if(header MATCHES "\n(vs|ps)_6_[0-9]\n")
    message(FATAL_ERROR "The patched D3D12_Blit.h still has a shader model 6 shader")
endif()
file(READ "${copy}/src/gpu/d3d12/SDL_gpu_d3d12.c" backend)
if(NOT backend MATCHES "#else\n    shaderCreateInfo.format = SDL_GPU_SHADERFORMAT_DXBC;\n#endif")
    message(FATAL_ERROR "The patched SDL_gpu_d3d12.c does not create the blit shaders as DXBC on Windows")
endif()

file(TIMESTAMP "${copy}/src/gpu/d3d12/SDL_gpu_d3d12.c" first "%s")
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
run_patch()
file(TIMESTAMP "${copy}/src/gpu/d3d12/SDL_gpu_d3d12.c" second "%s")
if(NOT first STREQUAL second)
    message(FATAL_ERROR "A second run wrote the copy again, which rebuilds SDL's D3D12 backend on every configure")
endif()

find_package(Git REQUIRED)
execute_process(
    COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=no
    WORKING_DIRECTORY "${sdl}" OUTPUT_VARIABLE status RESULT_VARIABLE status_result)
if(status_result EQUAL 0 AND NOT status STREQUAL "")
    message(FATAL_ERROR "The SDL submodule has changes, which would mark every build as modified:\n${status}")
endif()
