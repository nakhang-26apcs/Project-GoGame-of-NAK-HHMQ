cmake_minimum_required(VERSION 3.21)
project(GoGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)


qt_add_executable(Gogame WIN32 MACOSX_BUNDLE
    src/main.cpp src/BoardWidget.cpp src/Board.cpp
    src/UI.cpp src/Game.cpp
    src/Storage.cpp
    src/Assets.cpp src/Audio.cpp
    include/Board.h include/BoardWidget.h include/Game.h include/Storage.h include/UI.h include/Assets.cpp include/Audio.cpp
)
target_include_directories(Gogame PRIVATE include)
target_link_libraries(Gogame PRIVATE Qt6::Widgets)
if(MSVC)
    target_compile_options(Gogame PRIVATE /utf-8)
endif()
