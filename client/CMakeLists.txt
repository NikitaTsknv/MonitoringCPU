cmake_minimum_required(VERSION 3.10)
project(udp_client C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pthread")

add_executable(udp_client
    udp_client.c
    cpu_monitor.c
)

target_include_directories(udp_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Указываем ссылку на pthread (хотя флаг -pthread уже есть)
target_link_libraries(udp_client pthread)