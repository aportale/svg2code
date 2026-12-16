# index.html shows the checked-in .js files, which svg2paint generates

# Checks that svg2paint still generates the checked-in <file>, with the object <name>
function(add_generated_js_test file name svg)
    add_test(NAME html5canvas_generate_${name}
        COMMAND ${svg2paint_command} --name ${name} --output ${file} ${svg} ${ARGN}
    )
    set_tests_properties(html5canvas_generate_${name} PROPERTIES
        FIXTURES_SETUP html5canvas_${name}
    )
    add_test(NAME html5canvas_compare_${name}
        COMMAND ${CMAKE_COMMAND} -E compare_files ${file} ${CMAKE_CURRENT_SOURCE_DIR}/${file}
    )
    set_tests_properties(html5canvas_compare_${name} PROPERTIES
        FIXTURES_REQUIRED html5canvas_${name}
    )
endfunction()
add_generated_js_test(test.js animals ${test_svg} ${test_elements})
add_generated_js_test(features.js features ${features_svg} ${features_elements})

# Regenerates the .js files after an intended change of the generated code. Builds svg2paint
# first, because the $<TARGET_FILE:svg2paint> in the commands implies that dependency.
add_custom_target(update_html5canvas_test
    COMMAND ${svg2paint_command} --name animals --output ${CMAKE_CURRENT_SOURCE_DIR}/test.js
        ${test_svg} ${test_elements}
    COMMAND ${svg2paint_command} --name features --output ${CMAKE_CURRENT_SOURCE_DIR}/features.js
        ${features_svg} ${features_elements}
    SOURCES
        ${test_svg}
        ${features_svg}
        index.html
        test.js
        features.js
        catalog.js
        catalog.css
    VERBATIM
)
