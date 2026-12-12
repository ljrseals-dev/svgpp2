#pragma once
#include "svgpp2/dom/document.hpp"
#include "svgpp2/dom/serialize.hpp"
#include "svgpp2/parser/xml.hpp"
#include "svgpp2/parser/path.hpp"
#include "svgpp2/css/selector.hpp"
#include "svgpp2/geom/types.hpp"
#include "svgpp2/geom/bbox.hpp"
#include "svgpp2/geom/hit_test.hpp"
#include "svgpp2/geom/dirty.hpp"
#include "svgpp2/render/backend.hpp"
#include "svgpp2/render/software.hpp"
#include "svgpp2/render/png.hpp"
#include "svgpp2/animate/timeline.hpp"

namespace svgpp2::dom {
inline std::string Document::to_string(bool pretty) const {
    return root_ ? serialize(*root_, pretty ? 0 : -1) : std::string{};
}
inline Document Document::load(std::string_view text) {
    auto r = svgpp2::parser::parse_xml(text);
    if (!r.ok()) return Document{ElementPtr{}};
    return Document{std::move(r.root)};
}
inline ElementPtr Document::query_selector(std::string_view selector) const {
    return css::query_selector(root_, selector);
}
inline std::vector<ElementPtr> Document::query_selector_all(std::string_view selector) const {
    return css::query_selector_all(root_, selector);
}
} // namespace svgpp2::dom
