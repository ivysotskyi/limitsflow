cmake_minimum_required(VERSION 3.20)

project(LimitsFlow)

option(BUILD_DESKTOP_CLIENT "Build DesktopClient" OFF)

add_subdirectory(ExchangeCore)

if(BUILD_DESKTOP_CLIENT)
    add_subdirectory(DesktopClient)
else()
    message(STATUS "Skipping DesktopClient build (Qt not required)")
endif()

add_subdirectory(external/json)
add_subdirectory(external/cpp-httplib)

# don't build examples and installation (GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # MSVC
add_subdirectory(external/googletest)