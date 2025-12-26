cmake_minimum_required(VERSION 4.1)
project(Notes)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS
        Core
        Widgets
        Sql
        REQUIRED)

add_executable(Notes
        main.cpp
        mainwindow.cpp
)

target_link_libraries(Notes
        Qt::Core
        Qt::Widgets
        Qt::Sql
)