cmake_minimum_required(VERSION 3.24)

include(cmake/CPM.cmake)
CPMAddPackage("gh:stlab/cpp-library@7.2.0")
include("${cpp-library_SOURCE_DIR}/cpp-library.cmake")
cpp_library_enable_dependency_tracking()

project(stlab-algorithm LANGUAGES CXX)
include(CTest)

cpp_library_setup(
    DESCRIPTION "Generic C++20 algorithms and iterator utilities."
    NAMESPACE stlab
    HEADERS
        algorithm/advance_to_first_position.hpp
        algorithm/append.hpp
        algorithm/binary_search.hpp
        algorithm/clamp.hpp
        algorithm/copy.hpp
        algorithm/erase.hpp
        algorithm/filter.hpp
        algorithm/find.hpp
        algorithm/for_each_position.hpp
        algorithm/gather.hpp
        algorithm/identity_element.hpp
        algorithm/iota.hpp
        algorithm/median.hpp
        algorithm/minmax.hpp
        algorithm/node_reverse.hpp
        algorithm/numeric.hpp
        algorithm/other_of.hpp
        algorithm/reduce.hpp
        algorithm/reverse_until.hpp
        algorithm/rotate.hpp
        algorithm/select.hpp
        algorithm/selection_algorithms.hpp
        algorithm/slide.hpp
        algorithm/sort.hpp
        algorithm/sorted.hpp
        algorithm/tuple.hpp
        iterator/node_concepts.hpp
        iterator/set_next.hpp
    TESTS node_algorithms_test.cpp sequence_utilities_test.cpp container_algorithms_test.cpp
        algorithm_families_test.cpp selection_algorithms_test.cpp
    EXAMPLES node_reversal.cpp
    DOCS_EXCLUDE_SYMBOLS
        stlab::selection_detail stlab::selection_detail::*
        stlab::tuple_detail stlab::tuple_detail::*
    DOCS_INPUTS
        docs/getting-started.md docs/tutorial.md docs/range-algorithms.md
        docs/reduction.md docs/selections.md docs/tuples.md docs/migration.md docs/reference.dox
    DOCS_OPTIONS
        "LAYOUT_FILE = \"${CMAKE_CURRENT_SOURCE_DIR}/docs/DoxygenLayout.xml\""
        "STRIP_FROM_PATH = \"${CMAKE_CURRENT_SOURCE_DIR}/include/stlab\""
        "USE_MDFILE_AS_MAINPAGE = \"${CMAKE_CURRENT_SOURCE_DIR}/docs/getting-started.md\""
    INSTALL_OPTION STLAB_ALGORITHM_INSTALL
    ENABLE_THREADS OFF
)

if(PROJECT_IS_TOP_LEVEL AND BUILD_TESTING)
    target_compile_definitions(algorithm_families_test PRIVATE DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN)
endif()

configure_file(
    include/stlab/algorithm/config.hpp.in
    "${CMAKE_CURRENT_BINARY_DIR}/include/stlab/algorithm/config.hpp"
    @ONLY
)
target_include_directories(stlab-algorithm INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>)
target_sources(stlab-algorithm INTERFACE
    FILE_SET headers
    TYPE HEADERS
    BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/include"
    FILES "${CMAKE_CURRENT_BINARY_DIR}/include/stlab/algorithm/config.hpp")
