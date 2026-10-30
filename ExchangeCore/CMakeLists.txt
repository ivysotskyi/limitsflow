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
set(SOURCES_LIB
    src/GatewayFIX.cpp
    src/GatewayREST.cpp
    src/OrdersMatcher.cpp
    src/OrdersPool.cpp
    src/TickerContext.cpp
    src/TickerEngine.cpp
    src/TickersStorage.cpp
    src/Trade.cpp
)
set(HEADERS_LIB
    include/ITickersStorage.h
    include/GatewayFIX.h
    include/GatewayREST.h
    include/Order.h
    include/OrdersList.h
    include/OrdersPool.h
    include/OrdersMatcher.h
    include/OrdersMatcherArray.h
    include/SpscRingBuffer.h
    include/TickerContext.h
    include/TickerEngine.h
    include/TickersStorage.h
    include/Trade.h
)
add_library(ExchangeCoreLib ${SOURCES_LIB} ${HEADERS_LIB})
target_include_directories(ExchangeCoreLib PUBLIC include)
target_link_libraries(ExchangeCoreLib PRIVATE nlohmann_json::nlohmann_json)
target_include_directories(ExchangeCoreLib PRIVATE ../external/cpp-httplib)
target_link_libraries(ExchangeCoreLib PRIVATE quickfix)

# Visual Studio filters
source_group("src" FILES ${SOURCES_LIB})
source_group("include" FILES ${HEADERS_LIB})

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
    tests/TestOrdersMatcherArray.cpp
    tests/TestPriceIndexTracker.cpp
    tests/TestSpscRingBuffer.cpp
    tests/TestTickerContext.cpp
    tests/TestTickerEngine.cpp
    tests/TestIntrusiveOrdersPool.cpp
)
add_executable(ExchangeCoreTests ${SOURCESTESTS})
target_link_libraries(ExchangeCoreTests PRIVATE ExchangeCoreLib)

# integrate GTest framework
target_link_libraries(ExchangeCoreTests PRIVATE GTest::gtest GTest::gmock)
enable_testing()
include(GoogleTest)
gtest_discover_tests(ExchangeCoreTests)

#############################
# benchmarks executables    #
set(SOURCEBENCHMARKS
    benchmarks/main.cpp
    benchmarks/ThroughputBenchmark.cpp
    benchmarks/RingBufferBenchmark.cpp
)
add_executable(Benchmarks ${SOURCEBENCHMARKS})
target_include_directories(Benchmarks PUBLIC include)
target_link_libraries(Benchmarks PRIVATE ExchangeCoreLib)
