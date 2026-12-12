# svgpp2 — Modern C++ SVG Framework

**v1.2** — header-only · zero external dependencies · C++17 · BSL-1.0

Editable SVG DOM with CSS queries, hit-testing, dirty rects, sprite animation, software rasterizer, and pure-C++ PNG output.

```cpp
#include <svgpp2/svgpp2.hpp>

auto doc = svgpp2::dom::Document::load(svg_text);

// Query + mutate
for (auto& el : doc.query_selector_all("rect.shape"))
    el->set("fill", "red");

// Rasterize to PNG (no libpng required)
svgpp2::render::SoftwareBackend sw;
svgpp2::render::render_document(doc, sw, 400, 300);
svgpp2::render::write_png_file("out.png", sw.pixels().data(), sw.width(), sw.height());
```

---

## Feature matrix

| Capability | Status |
|---|---|
| Mutable DOM + XML load/save | ✅ |
| Path `d` parser | ✅ |
| CSS selectors + query API | ✅ |
| Hit-testing + dirty rects | ✅ |
| Sprite / SMIL-lite animation | ✅ |
| Software rasterizer (rect/circle/path) | ✅ v1.2 |
| Pure-C++ PNG encoder (no libpng) | ✅ v1.2 |
| Abstract `render::Backend` | ✅ |
| Single-header amalgamation | ✅ |
| Zero external dependencies | ✅ |

---

## PNG & licensing

PNG output is implemented **without libpng** — a minimal pure-C++ encoder using uncompressed deflate stored blocks. Fully compatible with the project’s **BSL-1.0** license.

Optional production paths (all license-compatible with BSL-1.0):

| Library | License | Role |
|---------|---------|------|
| Boost.GIL + libpng | BSL-1.0 / zlib-style | High-quality PNG I/O |
| plutosvg | MIT | Compact rasterizer backend |
| nanosvg | zlib | Lightweight path → bezier rasterizer |

Wire any of them through `render::Backend` without touching the core.

---

## Build

```bash
cmake -B build -DCMAKE_CXX_STANDARD=17
cmake --build build
ctest --test-dir build
./build/examples/svg_to_png demo.png
```

---

## License

Boost Software License 1.0
