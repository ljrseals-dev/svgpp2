add_executable(edit_roundtrip edit_roundtrip.cpp)
target_link_libraries(edit_roundtrip PRIVATE svgpp2::svgpp2)

add_executable(sprite_anim sprite_anim.cpp)
target_link_libraries(sprite_anim PRIVATE svgpp2::svgpp2)

add_executable(svg_to_png svg_to_png.cpp)
target_link_libraries(svg_to_png PRIVATE svgpp2::svgpp2)
