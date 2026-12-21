cmake_minimum_required(VERSION 3.24)

include(cmake/CPM.cmake)
CPMAddPackage("gh:stlab/cpp-library@7.2.0")
include("${cpp-library_SOURCE_DIR}/cpp-library.cmake")
cpp_library_enable_dependency_tracking()

project(stlab-node-algorithms LANGUAGES CXX)
include(CTest)

cpp_library_setup(
    DESCRIPTION "Algorithms for intrusive node iterators."
    NAMESPACE stlab
    HEADERS
        algorithm/reverse.hpp
        iterator/concepts.hpp
        iterator/set_next.hpp
    TESTS node_algorithms_test.cpp
    INSTALL_OPTION STLAB_NODE_ALGORITHMS_INSTALL
    ENABLE_THREADS OFF
)

configure_file(
    include/stlab/node_algorithms/config.hpp.in
    "${CMAKE_CURRENT_BINARY_DIR}/include/stlab/node_algorithms/config.hpp"
    @ONLY
)
target_include_directories(stlab-node-algorithms INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>)
target_sources(stlab-node-algorithms INTERFACE
    FILE_SET headers
    TYPE HEADERS
    BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/include"
    FILES "${CMAKE_CURRENT_BINARY_DIR}/include/stlab/node_algorithms/config.hpp")
