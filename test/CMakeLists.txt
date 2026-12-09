# Each backend has its own subdirectory. Its tests are named <backend>_<step>, with the
# backend as --backend names it. The steps are 'generate', which runs svg2code, and
# 'compare', which compares the generated code or its drawing with a reference.

# Input shared by the tests of all backends
set(test_svg ${CMAKE_CURRENT_SOURCE_DIR}/somesvg.svg)
set(test_elements cat dog)

# Runs svg2code without needing a display
set(svg2code_command ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen $<TARGET_FILE:svg2code>)

add_subdirectory(html5canvas)
add_subdirectory(qpainter)
