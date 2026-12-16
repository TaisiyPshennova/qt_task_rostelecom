cmake_minimum_required(VERSION 3.16)
project(ShapesApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(ShapesApp
    main.cpp
    mainwindow.h mainwindow.cpp
    database.h database.cpp
    shapeitems.h shapeitems.cpp
    countdelegate.h countdelegate.cpp
)
target_link_libraries(ShapesApp PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)
