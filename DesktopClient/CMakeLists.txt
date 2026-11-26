cmake_minimum_required(VERSION 3.20)

find_package(Qt6 COMPONENTS Core Quick Network REQUIRED)

set(DESKTOP_SOURCES
    src/main.cpp
    src/RESTApiConnection.cpp
    src/models/CandleChartDataModel.cpp
    src/models/ChartViewport.cpp
    src/models/MarketDataModel.cpp
    src/views/CandlestickChartItem.cpp
)

set(DESKTOP_HEADERS
    include/RESTApiConnection.h
    include/models/CandleChartDataModel.h
    include/models/ChartViewport.h
    include/models/MarketDataModel.h
    include/views/CandlestickChartItem.h
)

set(DESKTOP_RESOURCES
    res/qml.qrc
    res/qml/main.qml
    res/qml/CandlestickChart.qml
    res/qml/Panel.qml
)

add_executable(DesktopClient ${DESKTOP_SOURCES} ${DESKTOP_HEADERS} ${DESKTOP_RESOURCES})

target_link_libraries(DesktopClient PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::Network
)

target_include_directories(DesktopClient PUBLIC include)

set_target_properties(DesktopClient PROPERTIES
    AUTOMOC ON
    AUTORCC ON
)

########################
# Remove cmd window
# Windows
if(WIN32)
    set_target_properties(DesktopClient PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# macOS
if(APPLE)
    set_target_properties(DesktopClient PROPERTIES
        MACOSX_BUNDLE TRUE
    )
endif()

# Visual Studio filters
source_group("src" FILES ${DESKTOP_SOURCES})
source_group("include" FILES ${DESKTOP_HEADERS})
source_group("res" FILES ${DESKTOP_RESOURCES})
