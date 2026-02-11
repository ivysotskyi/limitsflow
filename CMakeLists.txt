cmake_minimum_required(VERSION 3.20)

project(LimitsFlow)

add_subdirectory(ExchangeCore)

# don't build examples and installation (GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # MSVC
include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/heads/main.zip
)

FetchContent_MakeAvailable(googletest)
