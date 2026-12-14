cmake_minimum_required(VERSION 3.20)

# --- ÚNICO PUNTO DE VERDAD DE LA VERSIÓN ------------------------------------
# Para bumpear: cambiar solo estos tres números. Todo lo demás se deriva.
set(EMERALD_VERSION_MAJOR 1)
set(EMERALD_VERSION_MINOR 0)
set(EMERALD_VERSION_PATCH 0)
# ---------------------------------------------------------------------------

project(Emerald
    VERSION "${EMERALD_VERSION_MAJOR}.${EMERALD_VERSION_MINOR}.${EMERALD_VERSION_PATCH}"
    DESCRIPTION "Emerald - minimal C++ library scaffold for the Zen0x7 toolchain"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/emerald/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/emerald/version.hpp"
    @ONLY)

add_library(emerald INTERFACE)
add_library(emerald::emerald ALIAS emerald)
target_include_directories(emerald INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(emerald INTERFACE cxx_std_17)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(emerald_version_test tests/version_test.cpp)
    target_link_libraries(emerald_version_test
        PRIVATE emerald::emerald GTest::gtest GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(emerald_version_test)
endif()

install(TARGETS emerald EXPORT EmeraldTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/generated/emerald/version.hpp"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/emerald)
install(EXPORT EmeraldTargets
    NAMESPACE emerald::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Emerald)
