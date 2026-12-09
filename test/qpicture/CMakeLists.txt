# Saves the elements as QPicture files, and compares their drawing with QtSvg's. The
# comparison also runs svg2paint, to compare a picture on the standard output with its file.
set(picture_dir ${CMAKE_CURRENT_BINARY_DIR}/pictures)

add_test(NAME qpicture_generate
    COMMAND ${svg2paint_command} --backend qpicture --output ${picture_dir}
        ${test_svg} ${test_elements}
)
set_tests_properties(qpicture_generate PROPERTIES FIXTURES_SETUP qpicture)

qt_add_executable(tst_qpicturebackend
    tst_qpicturebackend.cpp
)
target_compile_definitions(tst_qpicturebackend PRIVATE
    TEST_SVG="${test_svg}"
    PICTURE_DIR="${picture_dir}"
    SVG2PAINT="$<TARGET_FILE:svg2paint>"
)
target_link_libraries(tst_qpicturebackend PRIVATE imagecomparison Qt6::Gui Qt6::Svg Qt6::Test)
add_test(NAME qpicture_compare COMMAND tst_qpicturebackend)
set_tests_properties(qpicture_compare PROPERTIES
    FIXTURES_REQUIRED qpicture
    ENVIRONMENT QT_QPA_PLATFORM=offscreen
)
