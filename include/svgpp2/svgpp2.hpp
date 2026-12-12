#pragma once
// svgpp2 aggregate: include this for the full DOM + parser + serializer surface.

#include "svgpp2/dom/document.hpp"
#include "svgpp2/dom/serialize.hpp"
#include "svgpp2/parser/xml.hpp"
#include "svgpp2/parser/path.hpp"

namespace svgpp2::dom {

inline std::string Document::to_string(bool pretty) const {
    return root_ ? serialize(*root_, pretty ? 0 : -1) : std::string{};
}

inline Document Document::load(std::string_view text) {
    auto r = svgpp2::parser::parse_xml(text);
    if (!r.ok()) return Document{ElementPtr{}};
    return Document{std::move(r.root)};
}

} // namespace svgpp2::dom
