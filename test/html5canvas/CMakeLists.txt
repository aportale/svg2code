# index.html shows the checked-in test.js, which svg2paint generates
set(test_js ${CMAKE_CURRENT_SOURCE_DIR}/test.js)

# Checks that svg2paint still generates test.js
add_test(NAME html5canvas_generate
    COMMAND ${svg2paint_command} --name animals --output test.js ${test_svg} ${test_elements}
)
set_tests_properties(html5canvas_generate PROPERTIES FIXTURES_SETUP html5canvas)
add_test(NAME html5canvas_compare
    COMMAND ${CMAKE_COMMAND} -E compare_files test.js ${test_js}
)
set_tests_properties(html5canvas_compare PROPERTIES FIXTURES_REQUIRED html5canvas)

# Regenerates test.js after an intended change of the generated code. Builds svg2paint first,
# because the $<TARGET_FILE:svg2paint> in the command implies that dependency.
add_custom_target(update_html5canvas_test
    COMMAND ${svg2paint_command} --name animals --output ${test_js} ${test_svg} ${test_elements}
    SOURCES
        ${test_svg}
        index.html
        test.js
        catalog.js
        catalog.css
    VERBATIM
)
