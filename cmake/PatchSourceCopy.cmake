cmake_minimum_required(VERSION 3.25)

# Writes FILES (paths relative to SOURCE_DIR, separated by "|"), with PATCH_FILE applied, to OUTPUT_DIR at the same
# relative paths, leaving SOURCE_DIR untouched: a modified submodule would mark every build as changed
# (WriteGitCommit.cmake). Writes only when the patch or a source file changed, so a configure again rebuilds nothing.
# The patch may also create files.
#
#   cmake -DSOURCE_DIR=<dir> "-DFILES=<a>|<b>" -DOUTPUT_DIR=<folder> -DPATCH_FILE=<patch> -P PatchSourceCopy.cmake

foreach(variable IN ITEMS SOURCE_DIR FILES OUTPUT_DIR PATCH_FILE)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "${variable} is required")
    endif()
endforeach()

string(REPLACE "|" ";" files "${FILES}")
file(SHA256 "${PATCH_FILE}" stamp)
foreach(file IN LISTS files)
    if(NOT EXISTS "${SOURCE_DIR}/${file}")
        message(FATAL_ERROR "${SOURCE_DIR}/${file} does not exist")
    endif()
    file(SHA256 "${SOURCE_DIR}/${file}" hash)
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
foreach(file IN LISTS files)
    get_filename_component(directory "${OUTPUT_DIR}/${file}" DIRECTORY)
    file(MAKE_DIRECTORY "${directory}")
    file(COPY_FILE "${SOURCE_DIR}/${file}" "${OUTPUT_DIR}/${file}")
endforeach()
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${OUTPUT_DIR}" "-DPATCH_FILE=${PATCH_FILE}"
            -P "${CMAKE_CURRENT_LIST_DIR}/ApplyGitPatch.cmake"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    file(REMOVE_RECURSE "${OUTPUT_DIR}")
    message(FATAL_ERROR "${PATCH_FILE} does not apply to ${SOURCE_DIR}")
endif()
file(WRITE "${stamp_file}" "${stamp}")
