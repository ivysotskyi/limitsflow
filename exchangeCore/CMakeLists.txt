cmake_minimum_required(VERSION 3.20)

project(exchangeCore)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)

set(SOURCES
    src/main.cpp
    src/OrdersMatcher.cpp
)

add_executable(exchangeCore ${SOURCES})

target_include_directories(exchangeCore
    PRIVATE include
)