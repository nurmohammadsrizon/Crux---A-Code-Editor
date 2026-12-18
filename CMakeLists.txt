cmake_minimum_required(VERSION 3.16)

project(CruxWindow LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(crux_window
    src/main.cpp
    src/mainwindow.cpp
    src/codeeditor.cpp
    src/syntaxhighlighter.cpp
    src/terminalwidget.cpp
    src/theme.cpp
    src/effects.cpp
    include/crux/mainwindow.h
    include/crux/codeeditor.h
    include/crux/syntaxhighlighter.h
    include/crux/terminalwidget.h
    include/crux/theme.h
    include/crux/effects.h
)

target_include_directories(crux_window PRIVATE include)
target_link_libraries(crux_window PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
