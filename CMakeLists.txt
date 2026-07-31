cmake_minimum_required(VERSION 3.24)

project(nursesolver LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(NURSESOLVER_BUILD_TESTS "Build the test suite" ON)
option(NURSESOLVER_ENABLE_CPSAT "Build the optional OR-Tools CP-SAT backend" OFF)
option(NURSESOLVER_ENABLE_HIGHS "Build the optional HiGHS MIP backend" OFF)

add_library(nursesolver
    src/parser.cpp
    src/evaluator.cpp
    src/validator.cpp
    src/io.cpp
    src/localsearch/local_search.cpp)
target_include_directories(nursesolver PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(nursesolver PUBLIC cxx_std_20)

add_executable(nursesolver-cli apps/main.cpp)
target_link_libraries(nursesolver-cli PRIVATE nursesolver)
set_target_properties(nursesolver-cli PROPERTIES OUTPUT_NAME nursesolver)

if(NURSESOLVER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
