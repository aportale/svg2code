# Each backend has its own subdirectory. Its tests are named <backend>_<step>, with the
# backend as --backend names it. The steps are 'generate', which runs svg2paint, and
# 'compare', which compares the output or its drawing with a reference. A backend whose tests
# generate several outputs appends their names, like html5canvas_compare_features. The code that
# the backends share is tested in a subdirectory named like its test, like license.

# Input shared by the tests of all backends
set(test_svg ${CMAKE_CURRENT_SOURCE_DIR}/somesvg.svg)
set(test_elements cat dog)
# Input of the tests of the backends that generate code, with the drawing features that they
# generate code for
set(features_svg ${CMAKE_CURRENT_SOURCE_DIR}/features.svg)
set(features_elements strokes dashes opacity fillrules rotated mirrored stretched mask)

# Runs svg2paint without needing a display
set(svg2paint_command ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen $<TARGET_FILE:svg2paint>)

# Shared by the tests that compare the drawing of a backend's output with QtSvg's
add_library(imagecomparison INTERFACE)
target_sources(imagecomparison INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/imagecomparison.h)
target_include_directories(imagecomparison INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(imagecomparison INTERFACE Qt6::Gui)

add_subdirectory(html5canvas)
add_subdirectory(license)
add_subdirectory(qpainter)
add_subdirectory(qpicture)
