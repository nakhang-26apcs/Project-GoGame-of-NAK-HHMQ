cmake_minimum_required(VERSION 3.21)
project(GoGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Multimedia Svg)

qt_add_executable(Gogame WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/Board.cpp       include/Board.h
    src/Game.cpp        include/Game.h
    src/AI.cpp          include/AI.h
    src/Storage.cpp     include/Storage.h
    src/Assets.cpp      include/Assets.h
    src/Audio.cpp       include/Audio.h
    src/BoardWidget.cpp include/BoardWidget.h
    src/UI.cpp          include/UI.h
)

target_include_directories(Gogame PRIVATE include)
target_link_libraries(Gogame PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Multimedia Qt6::Svg)

# Use UTF-8 encoding with MSVC.
if(MSVC)
    target_compile_options(Gogame PRIVATE /utf-8)
endif()

# The game reads images and sounds next to the executable.
add_custom_target(CopyAssets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:Gogame>/assets"
    VERBATIM
)
add_dependencies(Gogame CopyAssets)
