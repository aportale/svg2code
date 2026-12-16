# Tests the copyright and license lines that the code backends copy from the SVG file to the top
# of the code

qt_add_executable(tst_license
    tst_license.cpp
)
target_link_libraries(tst_license PRIVATE writers Qt6::Test)
add_test(NAME license COMMAND tst_license)
set_tests_properties(license PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
