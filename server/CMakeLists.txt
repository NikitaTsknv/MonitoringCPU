cmake_minimum_required(VERSION 3.10)
project(cpu_server)

find_package(Qt5 COMPONENTS Core Widgets Network PrintSupport REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

add_executable(cpu_server
    main.cpp
    server.cpp
    qcustomplot.cpp
)

target_include_directories(cpu_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cpu_server
    Qt5::Core
    Qt5::Widgets
    Qt5::Network
    Qt5::PrintSupport
)
