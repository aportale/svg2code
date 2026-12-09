qt_add_executable(svg2code_test
    testmain.cpp
    resources.qrc
    html5canvas/index.html
    html5canvas/test.js
    html5canvas/catalog.js
    html5canvas/catalog.css
)
set_target_properties(svg2code_test PROPERTIES AUTORCC ON)
target_link_libraries(svg2code_test PRIVATE codepaintdevice Qt6::Svg)
