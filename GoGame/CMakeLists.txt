cmake_minimum_required(VERSION 3.21)
project(GoGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Multimedia)

qt_add_executable(Gogame WIN32 MACOSX_BUNDLE
    src/main.cpp src/BoardWidget.cpp src/Board.cpp
    src/UI.cpp src/Game.cpp src/AI.cpp src/Storage.cpp
    src/Assest.cpp src/Audio.cpp
    include/Board.h include/BoardWidget.h include/Game.h
    include/Storage.h include/UI.h include/AI.h
)

target_include_directories(Gogame PRIVATE include)
target_link_libraries(Gogame PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Multimedia)
if(MSVC)
    target_compile_options(Gogame PRIVATE /utf-8)
endif()

# Chép assets vào cạnh chương trình mỗi khi build.
add_custom_target(CopyAssets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:Gogame>/assets"
    VERBATIM
)
add_dependencies(Gogame CopyAssets)
