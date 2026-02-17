cmake_minimum_required(VERSION 3.20)

project(ExchangeCore)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# map all temporary files into some directory (out-of-sources build)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out)


#############################
#    core library           #
set(SOURCESLIB
    src/Order.cpp
    src/OrdersMatcher.cpp
    src/Trade.cpp
)
add_library(ExchangeCoreLib ${SOURCESLIB})
target_include_directories(ExchangeCoreLib PUBLIC include)

#############################
#     prod executable       #
set(SOURCESEXEC
    src/main.cpp
)
add_executable(ExchangeCore ${SOURCESEXEC})
target_link_libraries(ExchangeCore PRIVATE ExchangeCoreLib)

#############################
# tests executable          #
set(SOURCESTESTS
    tests/main.cpp
	tests/TestOrdersMatcher.cpp
    tests/TestSpscRingBuffer.cpp
)
add_executable(ExchangeCoreTests ${SOURCESTESTS})
target_link_libraries(ExchangeCoreTests PRIVATE ExchangeCoreLib)

# integrate GTest framework
target_link_libraries(ExchangeCoreTests PRIVATE GTest::gtest GTest::gmock_main)
enable_testing()
include(GoogleTest)
gtest_discover_tests(ExchangeCoreTests)