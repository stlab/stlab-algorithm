file(TO_CMAKE_PATH "${CPP_LIBRARY_SOURCE}" CPP_LIBRARY_SOURCE)
string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef suffix)
set(work "${WORK_ROOT}/source-archive-version-${suffix}")
if(EXISTS "${work}")
    message(FATAL_ERROR "Test directory already exists: ${work}")
endif()
file(MAKE_DIRECTORY "${work}/empty-template")

function(run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE result OUTPUT_VARIABLE output
                    ERROR_VARIABLE error)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "Command failed (${result}): ${ARGN}\n${output}\n${error}")
    endif()
endfunction()

run("${GIT_EXECUTABLE}" -c "init.templateDir=${work}/empty-template" clone
    --no-hardlinks --no-tags "${SOURCE_DIR}" "${work}/repo")
file(COPY "${SOURCE_DIR}/CMakeLists.txt" DESTINATION "${work}/repo")
file(COPY "${SOURCE_DIR}/cmake/.gitattributes"
          "${SOURCE_DIR}/cmake/git-archive-version.txt" DESTINATION "${work}/repo/cmake")
run("${GIT_EXECUTABLE}" -C "${work}/repo" add -f
    CMakeLists.txt cmake/.gitattributes cmake/git-archive-version.txt)
run("${GIT_EXECUTABLE}" -C "${work}/repo"
    -c user.name=ArchiveTest -c user.email=archive-test@invalid
    -c commit.gpgsign=false -c "core.hooksPath=${work}/empty-template"
    commit --allow-empty --no-verify -m "Archive version test"
    -m "Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>")
run("${GIT_EXECUTABLE}" -C "${work}/repo" tag v91.82.73)
run("${GIT_EXECUTABLE}" -C "${work}/repo" archive
    --format=tar "--output=${work}/source.tar" v91.82.73)

file(MAKE_DIRECTORY "${work}/source" "${work}/cache/cpm")
file(COPY "${CPM_FILE}" DESTINATION "${work}/cache/cpm")
run("${CMAKE_COMMAND}" -E chdir "${work}/source" "${CMAKE_COMMAND}" -E tar xf
    "${work}/source.tar")

set(configure "${CMAKE_COMMAND}" -S "${work}/source" -B "${work}/build" -G "${GENERATOR}"
    -DBUILD_TESTING=OFF -DSTLAB_ALGORITHM_INSTALL=OFF
    "-DCPM_SOURCE_CACHE=${work}/cache" "-DCPM_cpp-library_SOURCE=${CPP_LIBRARY_SOURCE}")
run(${configure})
file(READ "${work}/build/include/stlab/algorithm/config.hpp" header)
if(NOT header MATCHES "algorithm_v91_82_73")
    message(FATAL_ERROR "Tagged archive did not preserve its version:\n${header}")
endif()

run(${configure} -DCPP_LIBRARY_VERSION_stlab-algorithm=8.4.6)
file(READ "${work}/build/include/stlab/algorithm/config.hpp" header)
if(NOT header MATCHES "algorithm_v8_4_6")
    message(FATAL_ERROR "Explicit version did not override archive metadata:\n${header}")
endif()

file(REMOVE_RECURSE "${work}")
