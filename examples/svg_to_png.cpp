#include <svgpp2/svgpp2.hpp>
#include <iostream>

int main(int argc, char** argv) {
    using namespace svgpp2::dom;
    using namespace svgpp2::render;

    const char* out_path = (argc > 1) ? argv[1] : "out.png";

    auto doc = Document::load(R"(
<svg xmlns="http://www.w3.org/2000/svg" width="200" height="120">
  <rect x="10" y="10" width="180" height="100" fill="blue"/>
  <circle cx="100" cy="60" r="35" fill="red"/>
  <rect x="70" y="40" width="60" height="40" fill="green"/>
</svg>)");

    SoftwareBackend sw;
    render_document(doc, sw, 200, 120);

    if (!write_png_file(out_path, sw.pixels().data(), sw.width(), sw.height())) {
        std::cerr << "failed to write " << out_path << "\n";
        return 1;
    }
    std::cout << "wrote " << out_path
              << " (" << sw.width() << "x" << sw.height() << ")\n";
    return 0;
}
