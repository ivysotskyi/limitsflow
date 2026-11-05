cmake_minimum_required(VERSION 3.20)

project(LimitsFlow)

option(BUILD_DESKTOP_CLIENT "Build DesktopClient" OFF)

# must be in the top-level CMakeLists.txt so `ctest` run from the build root finds the tests
enable_testing()

add_subdirectory(ExchangeCore)

if(BUILD_DESKTOP_CLIENT)
    add_subdirectory(DesktopClient)
else()
    message(STATUS "Skipping DesktopClient build (Qt not required)")
endif()

add_subdirectory(external/json)
add_subdirectory(external/cpp-httplib)

# QuickFIX
set(QUICKFIX_EXAMPLES OFF CACHE BOOL "" FORCE)
set(QUICKFIX_TESTS OFF CACHE BOOL "" FORCE)
set(QUICKFIX_SHARED_LIBS OFF CACHE BOOL "" FORCE)
#set(QUICKFIX_LIB_OUTPUT_DIR "${CMAKE_BINARY_DIR}/out" CACHE PATH "QuickFIX output directory" FORCE)
add_subdirectory(external/quickfix)

# don't build examples and installation (GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # MSVC
add_subdirectory(external/googletest)
