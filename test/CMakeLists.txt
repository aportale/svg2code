# html5canvas/index.html shows the checked-in html5canvas/test.js, which svg2code generates
set(test_svg ${CMAKE_CURRENT_SOURCE_DIR}/somesvg.svg)
set(test_elements cat dog)
set(test_js ${CMAKE_CURRENT_SOURCE_DIR}/html5canvas/test.js)

# Checks that svg2code still generates html5canvas/test.js
add_test(NAME html5canvas_generate
    COMMAND svg2code --name animals --output test.js ${test_svg} ${test_elements}
)
set_tests_properties(html5canvas_generate PROPERTIES
    FIXTURES_SETUP html5canvas
    ENVIRONMENT QT_QPA_PLATFORM=offscreen
)
add_test(NAME html5canvas_compare
    COMMAND ${CMAKE_COMMAND} -E compare_files test.js ${test_js}
)
set_tests_properties(html5canvas_compare PROPERTIES FIXTURES_REQUIRED html5canvas)

# Regenerates html5canvas/test.js after an intended change of the generated code
add_custom_target(update_html5canvas_test
    COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen
        $<TARGET_FILE:svg2code> --name animals --output ${test_js} ${test_svg} ${test_elements}
    SOURCES
        somesvg.svg
        html5canvas/index.html
        html5canvas/test.js
        html5canvas/catalog.js
        html5canvas/catalog.css
    VERBATIM
)

# Compiles the code that svg2code generates for the QPainter backend into a test, which
# compares its drawing with QtSvg's
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/animals.h
    COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen
        $<TARGET_FILE:svg2code> --backend qpainter --name animals
        --output ${CMAKE_CURRENT_BINARY_DIR}/animals.h ${test_svg} ${test_elements}
    DEPENDS svg2code ${test_svg}
    VERBATIM
)
qt_add_executable(tst_qpainterbackend
    tst_qpainterbackend.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/animals.h
)
target_include_directories(tst_qpainterbackend PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(tst_qpainterbackend PRIVATE Qt6::Gui Qt6::Svg Qt6::Test)
add_test(NAME qpainter COMMAND tst_qpainterbackend)
set_tests_properties(qpainter PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
