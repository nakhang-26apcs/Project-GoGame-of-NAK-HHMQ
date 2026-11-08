cmake_minimum_required(VERSION 3.21)
project(GoGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(GoConsole
    src/main.cpp
    src/Board.cpp
    src/Game.cpp
)
target_include_directories(GoConsole PRIVATE include)

qt_add_executable(GoGui WIN32 MACOSX_BUNDLE
    src/qt_main.cpp
    src/Board.cpp
    src/Game.cpp
)
target_include_directories(GoGui PRIVATE include)
target_link_libraries(GoGui PRIVATE Qt6::Widgets)