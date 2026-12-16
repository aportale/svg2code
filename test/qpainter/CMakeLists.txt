# Compiles the code that svg2paint generates into a test, which compares its drawing with
# QtSvg's. Besides the shared test elements, the test draws elements that use more of the
# features which the generated code supports.
set(features_svg ${CMAKE_CURRENT_SOURCE_DIR}/features.svg)
set(features_elements strokes dashes opacity fillrules rotated mirrored stretched mask)

# Generates <name>.h and <name>.cpp
function(add_generated_code name svg)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${name}.h ${CMAKE_CURRENT_BINARY_DIR}/${name}.cpp
        COMMAND ${svg2paint_command} --backend qpainter --name ${name}
            --output ${CMAKE_CURRENT_BINARY_DIR}/${name} ${svg} ${ARGN}
        DEPENDS svg2paint ${svg}
        VERBATIM
    )
endfunction()
add_generated_code(animals ${test_svg} ${test_elements})
# Not features.h, which would hide the <features.h> of the C library
add_generated_code(svgfeatures ${features_svg} ${features_elements})

qt_add_executable(tst_qpainterbackend
    tst_qpainterbackend.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/animals.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/animals.h
    ${CMAKE_CURRENT_BINARY_DIR}/svgfeatures.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/svgfeatures.h
    features.svg
)
target_include_directories(tst_qpainterbackend PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_compile_definitions(tst_qpainterbackend PRIVATE
    TEST_SVG="${test_svg}"
    FEATURES_SVG="${features_svg}"
)
target_link_libraries(tst_qpainterbackend PRIVATE imagecomparison Qt6::Gui Qt6::Svg Qt6::Test)
add_test(NAME qpainter_compare COMMAND tst_qpainterbackend)
set_tests_properties(qpainter_compare PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
