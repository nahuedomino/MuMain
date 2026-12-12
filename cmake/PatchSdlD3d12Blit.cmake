cmake_minimum_required(VERSION 3.25)

# Writes SDL's SDL_gpu_d3d12.c and D3D12_Blit.h, with PATCH_FILE applied, to OUTPUT_DIR/src/gpu/d3d12/, leaving the SDL
# submodule untouched: a modified submodule would mark every build as changed (WriteGitCommit.cmake). Writes only when
# the patch or the two source files changed, so a configure again rebuilds nothing.
#
#   cmake -DSDL_SOURCE_DIR=<SDL> -DOUTPUT_DIR=<folder> -DPATCH_FILE=<patch> -P PatchSdlD3d12Blit.cmake

foreach(variable IN ITEMS SDL_SOURCE_DIR OUTPUT_DIR PATCH_FILE)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "${variable} is required")
    endif()
endforeach()

set(files src/gpu/d3d12/SDL_gpu_d3d12.c src/gpu/d3d12/D3D12_Blit.h)
file(SHA256 "${PATCH_FILE}" stamp)
foreach(file IN LISTS files)
    if(NOT EXISTS "${SDL_SOURCE_DIR}/${file}")
        message(FATAL_ERROR "${SDL_SOURCE_DIR}/${file} does not exist")
    endif()
    file(SHA256 "${SDL_SOURCE_DIR}/${file}" hash)
    string(APPEND stamp " ${hash}")
endforeach()

set(stamp_file "${OUTPUT_DIR}/patch.stamp")
if(EXISTS "${stamp_file}")
    file(READ "${stamp_file}" old_stamp)
    if(old_stamp STREQUAL stamp)
        return()
    endif()
endif()

# From the originals each time, so an edited patch never lands on top of its previous version.
file(REMOVE_RECURSE "${OUTPUT_DIR}")
file(MAKE_DIRECTORY "${OUTPUT_DIR}/src/gpu/d3d12")
foreach(file IN LISTS files)
    file(COPY_FILE "${SDL_SOURCE_DIR}/${file}" "${OUTPUT_DIR}/${file}")
endforeach()
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${OUTPUT_DIR}" "-DPATCH_FILE=${PATCH_FILE}"
            -P "${CMAKE_CURRENT_LIST_DIR}/ApplyGitPatch.cmake"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    file(REMOVE_RECURSE "${OUTPUT_DIR}")
    message(FATAL_ERROR "${PATCH_FILE} does not apply to ${SDL_SOURCE_DIR}")
endif()
file(WRITE "${stamp_file}" "${stamp}")
