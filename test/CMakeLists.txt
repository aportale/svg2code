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
