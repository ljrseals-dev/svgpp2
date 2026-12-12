# svgpp2 — Modern C++ SVG Framework (Master PR Blueprint)

**Status:** Working v0.1 skeleton — header-only, zero external dependencies, C++17.

This repository implements the strategic vision of **feat: svgpp 2.0 – modernize, integrate, innovate**:

- Drop heavy Boost.Spirit dependency
- Target C++17
- Introduce a first-class in-memory **DOM** for programmatic editing & serialization
- Draw inspiration from lightweight peers (nanosvg single-header ethos, plutosvg memory focus)
- Provide a clean, ergonomic modern C++ API

> Original [svgpp](https://github.com/svgpp/svgpp) last major activity ~2024 (v1.3.x). This is a forward-looking redesign, not a drop-in fork.

---

## Quick start

```bash
cmake -B build -DCMAKE_CXX_STANDARD=17
cmake --build build
./build/examples/edit_roundtrip
ctest --test-dir build
```

Or just include the aggregate header:

```cpp
#include <svgpp2/svgpp2.hpp>

auto doc = svgpp2::dom::Document::load(svg_text);
if (auto rect = doc.root()->find_first("rect"))
    rect->set("fill", "#00f");
std::string out = doc.to_string(/*pretty=*/true);
```

---

## What works today

| Claim from the blueprint | Backed by |
|---|---|
| Drop Boost.Spirit | `parser/xml.hpp` — hand-written, zero deps |
| C++17 baseline | `target_compile_features(... cxx_std_17)` |
| `dom::Document` / `dom::Element` | `dom/element.hpp`, `dom/document.hpp` |
| `load / modify / save` round-trip | `tests/roundtrip_test.cpp` cases 2–3 |
| Editable path command lists | `parser/path.hpp` + `PathCommand` |
| Header-only core | All implementation is `inline` in headers |
| nanosvg/plutosvg ethos | small (~1k LOC total), zero external deps |

---

## Repository layout

```
svgpp2/
├── include/svgpp2/
│   ├── svgpp2.hpp          ← one-include aggregate
│   ├── dom/                ← Document, Element, Attribute, PathCommand
│   └── parser/             ← XML + path d parsers
├── examples/edit_roundtrip.cpp
├── tests/roundtrip_test.cpp
├── docs/
│   ├── design.md
│   ├── migration.md
│   └── master-pr-strategy.md
├── CMakeLists.txt
└── LICENSE                 (Boost Software License 1.0)
```

---

## Suggested next PR slices

1. `feat(dom): add Element::replace(child, new_child)` + test
2. `feat(path): add path_to_string(commands)` (inverse of `parse_path`)
3. `feat(dom): basic CSS class/id selector matcher` for `find_all`
4. `feat(render): abstract render::Backend interface` (do not bundle nanosvg/plutosvg)
5. `docs(migration): side-by-side 1.x vs 2.x snippets`

Each slice is independently mergeable and keeps the “no heavy deps” promise intact.

---

## License

Boost Software License 1.0 (compatible with original svgpp).
