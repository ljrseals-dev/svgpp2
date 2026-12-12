#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::render;

    // Normal path
    auto doc = Document::load(R"(<svg><rect x="0" y="0" width="16" height="16" fill="red"/><circle cx="8" cy="8" r="4" fill="blue"/></svg>)");
    SoftwareBackend sw;
    render_document(doc, sw, 16, 16);
    assert(sw.frame_ok());
    assert(sw.width() == 16 && sw.height() == 16);
    assert(sw.pixels().size() == 16*16*4);
    assert(sw.pixels()[0] > 200);
    std::size_t mid = (8*16 + 8) * 4;
    assert(sw.pixels()[mid+2] > 200);

    auto png = encode_png_rgba(sw.pixels().data(), 16, 16);
    assert(png.size() > 8);
    assert(png[0] == 137 && png[1] == 80);

    // Reject oversize dimensions (no overflow / no alloc)
    SoftwareBackend limited;
    limited.set_limits({64, 64, 64ull * 64ull});
    assert(!limited.resize(100, 100));
    assert(limited.width() == 0);
    limited.begin_frame(10000, 10000);
    assert(!limited.frame_ok());

    // Reject encode of absurd sizes
    assert(encode_png_rgba(sw.pixels().data(), 0, 16).empty());
    assert(encode_png_rgba(sw.pixels().data(), -1, 16).empty());
    assert(encode_png_rgba(nullptr, 16, 16).empty());

    std::cout << "All png tests passed. PNG bytes=" << png.size() << "\n";
    return 0;
}
