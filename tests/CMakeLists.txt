add_executable(roundtrip_test roundtrip_test.cpp)
target_link_libraries(roundtrip_test PRIVATE svgpp2::svgpp2)
add_test(NAME roundtrip COMMAND roundtrip_test)
