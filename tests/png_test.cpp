#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::render;

    auto doc = Document::load(R"(<svg><rect x="0" y="0" width="16" height="16" fill="red"/><circle cx="8" cy="8" r="4" fill="blue"/></svg>)");
    SoftwareBackend sw;
    render_document(doc, sw, 16, 16);
    assert(sw.width() == 16 && sw.height() == 16);
    assert(sw.pixels().size() == 16*16*4);

    // top-left should be red-ish (fill)
    assert(sw.pixels()[0] > 200); // R
    // center should be blue-ish
    std::size_t mid = (8*16 + 8) * 4;
    assert(sw.pixels()[mid+2] > 200); // B

    auto png = encode_png_rgba(sw.pixels().data(), 16, 16);
    assert(png.size() > 8);
    assert(png[0] == 137 && png[1] == 80); // PNG signature

    std::cout << "All png tests passed. PNG bytes=" << png.size() << "\n";
    return 0;
}
