cmake_minimum_required(VERSION 3.20)

# --- ÚNICO PUNTO DE VERDAD DE LA VERSIÓN ------------------------------------
set(EMERALD_VERSION_MAJOR 1)
set(EMERALD_VERSION_MINOR 0)
set(EMERALD_VERSION_PATCH 0)
# ---------------------------------------------------------------------------

project(Emerald
    VERSION "${EMERALD_VERSION_MAJOR}.${EMERALD_VERSION_MINOR}.${EMERALD_VERSION_PATCH}"
    DESCRIPTION "Emerald - an asio-coroutine C++ framework"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/emerald/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/emerald/version.hpp"
    @ONLY)

find_package(Boost REQUIRED COMPONENTS json program_options)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

# Core: solo headers livianos. Sin Beast, sin MySQL.
add_library(emerald_core INTERFACE)
add_library(emerald::core ALIAS emerald_core)
target_include_directories(emerald_core INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(emerald_core INTERFACE cxx_std_20)

# Beast y MySQL se compilan AQUÍ, nunca se exportan en un header público.
add_library(emerald_http src/http/router.cpp src/http/server.cpp)
add_library(emerald::http ALIAS emerald_http)
target_include_directories(emerald_http PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_include_directories(emerald_http PRIVATE src)
target_compile_features(emerald_http PUBLIC cxx_std_20)
target_link_libraries(emerald_http
    PUBLIC emerald_core
    PRIVATE Boost::json OpenSSL::SSL OpenSSL::Crypto Threads::Threads)

add_library(emerald_mysql src/mysql/pool.cpp)
add_library(emerald::mysql ALIAS emerald_mysql)
target_include_directories(emerald_mysql PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_include_directories(emerald_mysql PRIVATE src)
target_compile_features(emerald_mysql PUBLIC cxx_std_20)
target_link_libraries(emerald_mysql
    PUBLIC emerald_core emerald_http
    PRIVATE Boost::json OpenSSL::SSL OpenSSL::Crypto Threads::Threads)

add_library(emerald_cli src/cli/app.cpp)
add_library(emerald::cli ALIAS emerald_cli)
target_include_directories(emerald_cli PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(emerald_cli PUBLIC cxx_std_20)
target_link_libraries(emerald_cli
    PUBLIC emerald_core
    PRIVATE Boost::program_options Threads::Threads)

add_library(emerald INTERFACE)
add_library(emerald::emerald ALIAS emerald)
target_link_libraries(emerald INTERFACE
    emerald_core emerald_http emerald_mysql emerald_cli)

add_executable(emerald_basic examples/basic.cpp)
target_link_libraries(emerald_basic PRIVATE emerald::emerald)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    include(GoogleTest)

    function(emerald_add_test name label)
        add_executable(${name} ${ARGN})
        target_link_libraries(${name}
            PRIVATE emerald::emerald GTest::gtest GTest::gtest_main)
        if(DEFINED ENV{TOOLCHAIN_VARIANT} AND
           "$ENV{TOOLCHAIN_VARIANT}" STREQUAL "tsan")
            target_compile_options(${name} PRIVATE -fno-pie)
            target_link_options(${name} PRIVATE -no-pie)
        endif()
        gtest_discover_tests(${name}
            DISCOVERY_MODE PRE_TEST
            PROPERTIES LABELS ${label})
    endfunction()

    emerald_add_test(emerald_test_core unit tests/unit/test_core.cpp)
    emerald_add_test(emerald_test_http unit tests/unit/test_http.cpp)
    emerald_add_test(emerald_test_integration integration
        tests/integration/test_http_roundtrip.cpp)

    option(EMERALD_BUILD_BENCHMARKS "Build benchmarks" ON)
    if(EMERALD_BUILD_BENCHMARKS)
        add_executable(emerald_bench_router
            tests/benchmarks/bench_router.cpp)
        target_link_libraries(emerald_bench_router PRIVATE emerald::emerald)
        if(DEFINED ENV{TOOLCHAIN_VARIANT} AND
           "$ENV{TOOLCHAIN_VARIANT}" STREQUAL "tsan")
            target_compile_options(emerald_bench_router PRIVATE -fno-pie)
            target_link_options(emerald_bench_router PRIVATE -no-pie)
        endif()
    endif()
endif()

install(TARGETS emerald_core emerald_http emerald_mysql emerald_cli emerald
    EXPORT EmeraldTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/emerald/version.hpp"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/emerald)
install(EXPORT EmeraldTargets
    NAMESPACE emerald::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Emerald)
