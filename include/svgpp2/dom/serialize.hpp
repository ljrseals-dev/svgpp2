#pragma once
#include "svgpp2/dom/element.hpp"
#include <string>
#include <string_view>

namespace svgpp2::dom {

inline std::string escape_xml(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '<': out += "&lt;";  break;
            case '>': out += "&gt;";  break;
            case '&': out += "&amp;"; break;
            case '"': out += "&quot;";break;
            default:  out.push_back(c);
        }
    }
    return out;
}

inline std::string serialize(const Element& el, int indent = -1) {
    const bool pretty = indent >= 0;
    const std::string pad = pretty ? std::string(static_cast<std::size_t>(indent), ' ') : std::string{};

    std::string out;
    out.reserve(128);
    out += pad;
    out += '<';
    out += el.tag();
    for (const auto& a : el.attributes()) {
        out += ' ';
        out += a.name();
        out += "=\"";
        out += escape_xml(a.value());
        out += '"';
    }

    const bool has_children = el.child_count() > 0;
    const bool has_text     = !el.text().empty();

    if (!has_children && !has_text) {
        out += "/>";
        if (pretty) out += '\n';
        return out;
    }

    out += '>';
    if (has_text) out += escape_xml(el.text());

    if (has_children) {
        if (pretty) out += '\n';
        for (const auto& c : el.children())
            out += serialize(*c, pretty ? indent + 2 : -1);
        if (pretty) out += pad;
    }

    out += "</";
    out += el.tag();
    out += '>';
    if (pretty) out += '\n';
    return out;
}

} // namespace svgpp2::dom
