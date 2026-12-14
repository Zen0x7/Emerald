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

add_library(emerald INTERFACE)
add_library(emerald::emerald ALIAS emerald)
target_link_libraries(emerald INTERFACE emerald_core emerald_http emerald_mysql)

add_executable(emerald_basic examples/basic.cpp)
target_link_libraries(emerald_basic PRIVATE emerald::emerald)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(emerald_version_test
        tests/version_test.cpp
        tests/framework_test.cpp)
    target_link_libraries(emerald_version_test
        PRIVATE emerald::emerald GTest::gtest GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(emerald_version_test DISCOVERY_MODE PRE_TEST)
    if(DEFINED ENV{TOOLCHAIN_VARIANT} AND "$ENV{TOOLCHAIN_VARIANT}" STREQUAL "tsan")
        target_compile_options(emerald_version_test PRIVATE -fno-pie)
        target_link_options(emerald_version_test PRIVATE -no-pie)
    endif()
endif()

install(TARGETS emerald_core emerald_http emerald_mysql emerald
    EXPORT EmeraldTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/emerald/version.hpp"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/emerald)
install(EXPORT EmeraldTargets
    NAMESPACE emerald::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Emerald)
