cmake_minimum_required(VERSION 3.16)
project(WorkWatch)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt6_add_executable(WorkWatch
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(WorkWatch PRIVATE
    Qt6::Widgets
    shell32
    ole32
    winmm
    user32
)
