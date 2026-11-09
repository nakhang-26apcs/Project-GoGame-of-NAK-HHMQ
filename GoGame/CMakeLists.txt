cmake_minimum_required(VERSION 3.21)
project(GoGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)


qt_add_executable(GoGui WIN32 MACOSX_BUNDLE
    src/qt_main.cpp src/Board.cpp src/Game.cpp src/UI.cpp src/BoardWidget.cpp
    include/Board.h include/BoardWidget.h include/UI.h include/Game.h
)
target_include_directories(GoGui PRIVATE include)
target_link_libraries(GoGui PRIVATE Qt6::Widgets)
if(MSVC)
    target_compile_options(GoGui PRIVATE /utf-8)
endif()
