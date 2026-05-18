cmake_minimum_required(VERSION 3.16)
project(Network_project)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Svg)

add_executable(Network_project
    main.cpp
    src/core/NetworkNode.cpp
    src/core/NetworkNode.h
    src/core/DerivedNodes.h
    src/core/NetworkEdge.cpp
    src/core/NetworkEdge.h
    src/core/LayoutEngine.cpp
    src/core/LayoutEngine.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/TopologyView.cpp
    src/ui/TopologyView.h
    src/network/NetworkScanner.cpp
    src/network/NetworkScanner.h
)

target_link_libraries(Network_project PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Svg)
