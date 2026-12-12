add_executable(roundtrip_test roundtrip_test.cpp)
target_link_libraries(roundtrip_test PRIVATE svgpp2::svgpp2)
add_test(NAME roundtrip COMMAND roundtrip_test)

add_executable(selector_test selector_test.cpp)
target_link_libraries(selector_test PRIVATE svgpp2::svgpp2)
add_test(NAME selector COMMAND selector_test)

add_executable(geom_test geom_test.cpp)
target_link_libraries(geom_test PRIVATE svgpp2::svgpp2)
add_test(NAME geom COMMAND geom_test)

add_executable(animate_test animate_test.cpp)
target_link_libraries(animate_test PRIVATE svgpp2::svgpp2)
add_test(NAME animate COMMAND animate_test)

add_executable(png_test png_test.cpp)
target_link_libraries(png_test PRIVATE svgpp2::svgpp2)
add_test(NAME png COMMAND png_test)
