cmake_minimum_required(VERSION 3.16)
project(bezier_surfaces VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(bezier-surfaces
    src/main.cpp
    src/mathutil.h
    src/beziersurface.h src/beziersurface.cpp
    src/sceneloader.h src/sceneloader.cpp
    src/canvas.h src/canvas.cpp
    src/mainwindow.h src/mainwindow.cpp
    src/mesh.h
    src/mesh.cpp
    src/rasterizer.h
    src/rasterizer.cpp
)
target_link_libraries(bezier-surfaces PRIVATE Qt6::Widgets)

# Kopiuje dane obok pliku .exe, zeby program znalazl surfaces.txt przy starcie
add_custom_command(TARGET bezier-surfaces POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:bezier-surfaces>/data)
