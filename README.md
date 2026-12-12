# svgpp2 — Modern C++ SVG Framework

**v1.0** — header-only · zero external dependencies · C++17

A complete, editable SVG document model with CSS queries, hit-testing, dirty-rectangle tracking, and an abstract rendering backend. Designed as the concrete foundation for modernizing the original [svgpp](https://github.com/svgpp/svgpp) library.

```cpp
#include <svgpp2/svgpp2.hpp>   // modular
// #include "svgpp2.h"         // or single-header from dist/

auto doc = svgpp2::dom::Document::load(svg_text);

// CSS query
for (auto& el : doc.query_selector_all("rect.shape, #logo"))
    el->set("fill", "#00f");

// Hit-test
if (auto hit = svgpp2::geom::hit_test(doc, {42, 17}))
    hit->set("stroke", "orange");

// Dirty tracking
svgpp2::geom::DirtyTracker dirty;
dirty.mark_dirty(*hit);
auto region = dirty.take_dirty();

// Render via any backend
svgpp2::render::NullBackend backend;
svgpp2::render::render_document(doc, backend, 800, 600);

std::string out = doc.to_string(/*pretty=*/true);
```

---

## Feature matrix

| Capability | Status |
|---|---|
| Mutable DOM (`Document` / `Element` / `Attribute`) | ✅ |
| XML load + pretty/compact serialize | ✅ |
| Path `d` parser (rel/abs, implicit L after M) | ✅ |
| CSS selectors (`#id` `.class` `tag` `[attr]` descendant/child) | ✅ |
| `querySelector` / `querySelectorAll` / `matches` | ✅ |
| Bounding boxes (rect, circle, ellipse, line, path) | ✅ |
| Hit-testing (paint-order, pointer-events:none) | ✅ |
| Dirty-rectangle accumulation | ✅ |
| Abstract `render::Backend` + NullBackend + DOM walker | ✅ |
| Single-header amalgamation (`dist/svgpp2.h`) | ✅ |
| Zero Boost / zero external libraries | ✅ |

---

## Build

```bash
cmake -B build -DCMAKE_CXX_STANDARD=17
cmake --build build
ctest --test-dir build
```

Single-header:

```bash
python3 -c "exec(open('tools/amalgamate.py').read())"   # or bash tools/amalgamate.sh
# then #include "svgpp2.h"
```

---

## Layout

```
include/svgpp2/
  svgpp2.hpp              aggregate header
  dom/                    Document, Element, Attribute, PathCommand
  parser/                 XML + path d
  css/selector.hpp        CSS selector engine
  geom/                   Point, Rect, Matrix, bbox, hit-test, dirty
  render/backend.hpp      Backend interface + NullBackend + walker
examples/edit_roundtrip.cpp
tests/                    roundtrip, selector, geom
tools/amalgamate.sh
dist/svgpp2.h
docs/
```

---

## Design principles

- **Header-only core** – drop in and compile
- **Zero dependencies** – no Boost, no XML libs, no renderers bundled
- **Editable first** – the gap nanosvg / plutosvg leave open
- **Pluggable rendering** – backends live outside; interface stays thin
- **Incremental** – dirty rects for UI-friendly updates

See `docs/` for migration notes from svgpp 1.x and the original master-PR strategy.

---

## License

Boost Software License 1.0
