# svgpp2 — Modern C++ SVG Framework

**v1.1** — header-only · zero external dependencies · C++17

Editable SVG document model with CSS queries, hit-testing, dirty rects, abstract rendering, and sprite-style animation.

```cpp
#include <svgpp2/svgpp2.hpp>

auto doc = svgpp2::dom::Document::load(svg_text);

// CSS query
for (auto& el : doc.query_selector_all(".sprite"))
    el->set("opacity", "1");

// Hit-test
if (auto hit = svgpp2::geom::hit_test(doc, {42, 17}))
    hit->set("stroke", "orange");

// Sprite animation
svgpp2::animate::Timeline tl;
tl.animate(hit, "x", 0, 200, 0, 1.5, /*repeat*/3);
tl.tick(t);   // call once per frame

// Dirty + render
svgpp2::geom::DirtyTracker dirty;
dirty.mark_dirty(*hit);
svgpp2::render::NullBackend backend;
svgpp2::render::render_document(doc, backend, 800, 600);
```

---

## Feature matrix

| Capability | Status |
|---|---|
| Mutable DOM + XML load/save | ✅ |
| Path `d` parser | ✅ |
| CSS selectors + query API | ✅ |
| Hit-testing + dirty rects | ✅ |
| Abstract render backend | ✅ |
| **Sprite / SMIL-lite animation** | ✅ v1.1 |
| Single-header (`dist/svgpp2.h`) | ✅ |
| Zero external deps | ✅ |

---

## Animation (sprite-friendly)

```cpp
using namespace svgpp2::animate;

Timeline tl;
tl.animate(el, "x", 0, 100, /*begin*/0, /*dur*/1.0, /*repeat*/2);
tl.animate_values(el, "opacity", {1, 0.2, 1}, 0, 0.5, 4);

// Or load <animate> elements already in the DOM:
Timeline smil = load_smil(doc.root());

// Per-frame:
tl.tick(now_seconds);
```

Supported SMIL subset on `<animate>`: `attributeName`, `from`/`to`, `values` (`;`-separated), `begin`, `dur` (`1s`/`500ms`), `repeatCount` (number or `indefinite`).

---

## Build

```bash
cmake -B build -DCMAKE_CXX_STANDARD=17
cmake --build build
ctest --test-dir build
./build/examples/sprite_anim
```

---

## License

Boost Software License 1.0
