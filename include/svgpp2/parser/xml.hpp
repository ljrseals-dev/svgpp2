#pragma once
#include "svgpp2/dom/element.hpp"
#include "svgpp2/dom/element_inl.hpp"
#include <cctype>
#include <string>
#include <string_view>

namespace svgpp2::parser {

struct XmlParseResult {
    svgpp2::dom::ElementPtr root;
    std::string error;
    bool ok() const noexcept { return error.empty() && root; }
};

namespace detail {

struct Cursor {
    std::string_view s;
    std::size_t i = 0;
    bool eof() const noexcept { return i >= s.size(); }
    char peek() const noexcept { return eof() ? '\0' : s[i]; }
    char advance() { return eof() ? '\0' : s[i++]; }
    bool starts_with(std::string_view p) const noexcept {
        return s.substr(i, p.size()) == p;
    }
    void skip_ws() {
        while (!eof() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    }
    void skip_until(std::string_view end) {
        auto p = s.find(end, i);
        i = (p == std::string_view::npos) ? s.size() : p + end.size();
    }
};

inline std::string read_name(Cursor& c) {
    std::string out;
    while (!c.eof()) {
        char ch = c.peek();
        if (std::isalnum(static_cast<unsigned char>(ch)) ||
            ch == '-' || ch == '_' || ch == ':' || ch == '.')
            out.push_back(c.advance());
        else break;
    }
    return out;
}

inline std::string read_quoted(Cursor& c) {
    char q = c.advance();
    std::string out;
    while (!c.eof() && c.peek() != q) out.push_back(c.advance());
    if (!c.eof()) c.advance();
    return out;
}

inline std::string unescape_xml(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ) {
        if (s[i] == '&') {
            auto end = s.find(';', i);
            if (end != std::string_view::npos) {
                auto ent = s.substr(i + 1, end - i - 1);
                if      (ent == "amp")  out.push_back('&');
                else if (ent == "lt")   out.push_back('<');
                else if (ent == "gt")   out.push_back('>');
                else if (ent == "quot") out.push_back('"');
                else if (ent == "apos") out.push_back('\'');
                else                    out.append(s.substr(i, end - i + 1));
                i = end + 1;
                continue;
            }
        }
        out.push_back(s[i++]);
    }
    return out;
}

inline void skip_misc(Cursor& c) {
    c.skip_ws();
    while (!c.eof() && c.peek() == '<') {
        if      (c.starts_with("<!--")) c.skip_until("-->");
        else if (c.starts_with("<?"))   c.skip_until("?>");
        else if (c.starts_with("<!"))   c.skip_until(">");
        else break;
        c.skip_ws();
    }
}

inline svgpp2::dom::ElementPtr parse_element(Cursor& c, std::string& err) {
    skip_misc(c);
    if (c.peek() != '<') { err = "expected '<'"; return nullptr; }
    c.advance();
    if (c.peek() == '/') { err = "unexpected closing tag"; return nullptr; }

    std::string name = read_name(c);
    if (name.empty()) { err = "empty tag name"; return nullptr; }

    auto el = std::make_shared<svgpp2::dom::Element>(name);

    while (true) {
        c.skip_ws();
        if (c.eof()) { err = "unexpected EOF in tag"; return nullptr; }
        if (c.peek() == '/' || c.peek() == '>') break;
        std::string aname = read_name(c);
        if (aname.empty()) { err = "expected attribute name"; return nullptr; }
        c.skip_ws();
        if (c.peek() != '=') { err = "expected '='"; return nullptr; }
        c.advance();
        c.skip_ws();
        std::string aval = read_quoted(c);
        el->set(std::move(aname), unescape_xml(aval));
    }

    if (c.peek() == '/') {
        c.advance();
        if (c.peek() != '>') { err = "expected '>' after '/'"; return nullptr; }
        c.advance();
        return el;
    }
    if (c.peek() != '>') { err = "expected '>'"; return nullptr; }
    c.advance();

    while (true) {
        skip_misc(c);
        if (c.eof()) { err = "missing </" + name + ">"; return nullptr; }
        if (c.starts_with("</")) {
            c.advance(); c.advance();
            std::string close_name = read_name(c);
            c.skip_ws();
            if (c.peek() != '>') { err = "expected '>' in closing tag"; return nullptr; }
            c.advance();
            if (close_name != name) { err = "mismatched tag: /" + close_name; return nullptr; }
            return el;
        }
        if (c.peek() == '<') {
            auto child = parse_element(c, err);
            if (!child) return nullptr;
            el->append(std::move(child));
        } else {
            std::string text;
            while (!c.eof() && c.peek() != '<') text.push_back(c.advance());
            if (!text.empty()) el->set_text(el->text() + unescape_xml(text));
        }
    }
}

} // namespace detail

inline XmlParseResult parse_xml(std::string_view xml) {
    XmlParseResult r;
    detail::Cursor c{xml};
    try {
        r.root = detail::parse_element(c, r.error);
    } catch (const std::exception& e) {
        r.error = e.what();
        r.root.reset();
    }
    return r;
}

} // namespace svgpp2::parser
