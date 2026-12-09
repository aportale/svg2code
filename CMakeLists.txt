cmake_minimum_required(VERSION 3.16)

project(svg2paint LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Svg Test)

qt_standard_project_setup(REQUIRES 6.5)

add_compile_definitions(QT_ENABLE_STRICT_MODE_UP_TO=0x060500)

qt_add_library(codepaintdevice STATIC
    codepaintdevice.cpp
    codepaintdevice.h
    codepaintdevicehtml5canvas.cpp
    codepaintdevicehtml5canvas.h
    codepaintdeviceqpainter.cpp
    codepaintdeviceqpainter.h
)
target_include_directories(codepaintdevice PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(codepaintdevice PUBLIC Qt6::Gui)

qt_add_executable(svg2paint
    main.cpp
)
target_link_libraries(svg2paint PRIVATE codepaintdevice Qt6::Svg)

enable_testing()
add_subdirectory(test)
