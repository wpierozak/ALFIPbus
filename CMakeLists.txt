cmake_minimum_required(VERSION 3.14)
enable_testing()

project(AlfIPbus VERSION 2.0 LANGUAGES CXX)
include(GNUInstallDirs)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(cma ${CMAKE_CURRENT_SOURCE_DIR}/lib)

find_package(Threads REQUIRED)

# Standalone Asio (header-only)
add_library(asio INTERFACE)
target_include_directories(asio SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/asio/asio/include
)
target_compile_definitions(asio INTERFACE ASIO_STANDALONE)
target_link_libraries(asio INTERFACE Threads::Threads)

# spdlog (compiled static library)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_INSTALL OFF CACHE BOOL "" FORCE)
set(SPDLOG_SYSTEM_INCLUDES ON CACHE BOOL "" FORCE)
add_subdirectory(third_party/spdlog)

# CLI11 (header-only CLI parser)
set(CLI11_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CLI11_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CLI11_BUILD_DOCS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/CLI11)

file(GLOB_RECURSE SOURCES "src/*.cxx")
add_executable(AlfIPbus ${SOURCES})

target_include_directories(AlfIPbus PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_include_directories(AlfIPbus PUBLIC ${CMAKE_SOURCE_DIR}/DimRpcParallel/include/DimRpcParallel)
target_link_libraries(AlfIPbus PRIVATE
    DimRpcParallel
    dim
    asio
    spdlog::spdlog
    CLI11::CLI11
    Threads::Threads
)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    message("Release mode compilation")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(AlfIPbus PRIVATE -g -Wall -Wextra)
    message("DEBUG mode compilation")
endif()

add_subdirectory(DimRpcParallel)

add_test(NAME in-container-test COMMAND ./test/in-container-test/in-container-test.sh)
set_tests_properties(in-container-test PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(in-container-test PROPERTIES ENVIRONMENT "PATH=/usr/local/bin:${PATH};LD_LIBRARY_PATH=/usr/local/lib")

install(TARGETS AlfIPbus DESTINATION ${CMAKE_INSTALL_BINDIR})
