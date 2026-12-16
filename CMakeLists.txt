cmake_minimum_required(VERSION 3.16)

project(svg2paint LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Svg Test)

qt_standard_project_setup(REQUIRES 6.5)

add_compile_definitions(QT_ENABLE_STRICT_MODE_UP_TO=0x060500)

qt_add_library(writers STATIC
    codewriter.cpp
    codewriter.h
    html5canvaswriter.cpp
    html5canvaswriter.h
    qpainterwriter.cpp
    qpainterwriter.h
    qpicturewriter.cpp
    qpicturewriter.h
    svglicense.cpp
    svglicense.h
)
target_include_directories(writers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(writers PUBLIC Qt6::Gui)

qt_add_executable(svg2paint
    main.cpp
    README.md # Not compiled, but listed in IDE project trees
)
target_link_libraries(svg2paint PRIVATE writers Qt6::Svg)

enable_testing()
add_subdirectory(test)
