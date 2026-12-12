#pragma once
// svgpp2 CSS selector engine (Track A)
// Supports: tag, #id, .class, [attr], [attr=value], descendant ( ), child (>)
// Zero dependencies, header-only, C++17.

#include "svgpp2/dom/element.hpp"
#include "svgpp2/dom/element_inl.hpp"
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace svgpp2::css {

enum class SimpleKind {
    Tag,          // "rect"
    Id,           // "#foo"
    Class,        // ".bar"
    AttrPresent,  // "[href]"
    AttrEquals,   // "[fill=red]" or [fill="red"]
    Universal     // "*"
};

struct SimpleSelector {
    SimpleKind kind = SimpleKind::Universal;
    std::string value;      // tag / id / class / attr name
    std::string attr_value; // only for AttrEquals
};

enum class Combinator {
    Descendant, // space
    Child,      // >
    None        // first compound
};

struct Compound {
    Combinator combinator = Combinator::None; // combinator that precedes this compound
    std::vector<SimpleSelector> simples;
};

struct Selector {
    std::vector<Compound> compounds; // left-to-right
};

// ---------- parser ----------

namespace detail {

inline void skip_ws(std::string_view s, std::size_t& i) {
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
}

inline std::string read_ident(std::string_view s, std::size_t& i) {
    std::string out;
    while (i < s.size()) {
        char c = s[i];
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == ':') {
            out.push_back(c);
            ++i;
        } else break;
    }
    return out;
}

inline std::string read_quoted(std::string_view s, std::size_t& i) {
    if (i >= s.size()) return {};
    char q = s[i++];
    std::string out;
    while (i < s.size() && s[i] != q) out.push_back(s[i++]);
    if (i < s.size()) ++i;
    return out;
}

// Parse one simple selector; does NOT skip leading whitespace.
inline bool parse_simple(std::string_view s, std::size_t& i, SimpleSelector& out) {
    if (i >= s.size()) return false;

    if (s[i] == '*') {
        ++i;
        out.kind = SimpleKind::Universal;
        return true;
    }
    if (s[i] == '#') {
        ++i;
        out.kind = SimpleKind::Id;
        out.value = read_ident(s, i);
        return !out.value.empty();
    }
    if (s[i] == '.') {
        ++i;
        out.kind = SimpleKind::Class;
        out.value = read_ident(s, i);
        return !out.value.empty();
    }
    if (s[i] == '[') {
        ++i;
        skip_ws(s, i);
        out.value = read_ident(s, i);
        if (out.value.empty()) return false;
        skip_ws(s, i);
        if (i < s.size() && s[i] == '=') {
            ++i;
            skip_ws(s, i);
            if (i < s.size() && (s[i] == '"' || s[i] == '\''))
                out.attr_value = read_quoted(s, i);
            else
                out.attr_value = read_ident(s, i);
            out.kind = SimpleKind::AttrEquals;
        } else {
            out.kind = SimpleKind::AttrPresent;
        }
        skip_ws(s, i);
        if (i >= s.size() || s[i] != ']') return false;
        ++i;
        return true;
    }
    // tag name
    out.value = read_ident(s, i);
    if (out.value.empty()) return false;
    out.kind = SimpleKind::Tag;
    return true;
}

} // namespace detail

inline std::optional<Selector> parse_selector(std::string_view text) {
    Selector sel;
    std::size_t i = 0;
    Combinator next_comb = Combinator::None;

    while (i < text.size()) {
        // Skip whitespace; if we skipped any, the next compound is joined by Descendant
        // (unless a '>' appears).
        std::size_t before_ws = i;
        detail::skip_ws(text, i);
        bool had_ws = (i > before_ws);

        if (i >= text.size()) break;

        if (text[i] == '>') {
            next_comb = Combinator::Child;
            ++i;
            detail::skip_ws(text, i);
            if (i >= text.size()) break;
            had_ws = true; // treat as explicit combinator
        } else if (had_ws && !sel.compounds.empty()) {
            next_comb = Combinator::Descendant;
        }

        // Start a new compound
        Compound compound;
        compound.combinator = next_comb;
        next_comb = Combinator::None;

        // Consume one or more simple selectors that form a compound.
        // Compound simples are adjacent (no whitespace between them).
        // Example: rect#box.shape  → three simples in one compound.
        while (i < text.size()) {
            // Peek: if whitespace or '>' then this compound is finished.
            if (std::isspace(static_cast<unsigned char>(text[i])) || text[i] == '>')
                break;

            SimpleSelector simple;
            std::size_t save = i;
            if (!detail::parse_simple(text, i, simple)) {
                i = save;
                break;
            }
            compound.simples.push_back(std::move(simple));
        }

        if (compound.simples.empty()) break;
        sel.compounds.push_back(std::move(compound));
    }

    if (sel.compounds.empty()) return std::nullopt;
    return sel;
}

// ---------- matching ----------

namespace detail {

inline bool has_class(const dom::Element& el, std::string_view cls) {
    auto opt = el.get("class");
    if (!opt) return false;
    std::string_view classes = *opt;
    std::size_t i = 0;
    while (i < classes.size()) {
        while (i < classes.size() && std::isspace(static_cast<unsigned char>(classes[i]))) ++i;
        std::size_t start = i;
        while (i < classes.size() && !std::isspace(static_cast<unsigned char>(classes[i]))) ++i;
        if (classes.substr(start, i - start) == cls) return true;
    }
    return false;
}

inline bool match_simple(const dom::Element& el, const SimpleSelector& s) {
    switch (s.kind) {
        case SimpleKind::Universal: return true;
        case SimpleKind::Tag:       return el.tag() == s.value;
        case SimpleKind::Id: {
            auto id = el.get("id");
            return id && *id == s.value;
        }
        case SimpleKind::Class: return has_class(el, s.value);
        case SimpleKind::AttrPresent: return el.has(s.value);
        case SimpleKind::AttrEquals: {
            auto v = el.get(s.value);
            return v && *v == s.attr_value;
        }
    }
    return false;
}

inline bool match_compound(const dom::Element& el, const Compound& c) {
    for (const auto& s : c.simples)
        if (!match_simple(el, s)) return false;
    return true;
}

// Full matching via ancestor chain (handles descendant and child correctly)
inline bool matches_full(const dom::Element& el, const Selector& sel) {
    if (sel.compounds.empty()) return false;

    // Build ancestor chain: [el, parent, grandparent, ...]
    std::vector<const dom::Element*> chain;
    const dom::Element* cur = &el;
    while (cur) {
        chain.push_back(cur);
        auto p = cur->parent();
        cur = p ? p.get() : nullptr;
    }

    // Match compounds from right to left against the chain
    std::size_t chain_idx = 0; // start at the element itself
    for (std::size_t k = sel.compounds.size(); k-- > 0; ) {
        const Compound& compound = sel.compounds[k];

        if (k == sel.compounds.size() - 1) {
            // rightmost compound must match the original element
            if (!match_compound(*chain[0], compound)) return false;
            chain_idx = 0;
            continue;
        }

        // Combinator that sits between this compound and the one to its right
        // is stored on the *right-hand* compound.
        Combinator comb = sel.compounds[k + 1].combinator;
        if (comb == Combinator::None) comb = Combinator::Descendant;

        if (comb == Combinator::Child) {
            // must be the immediate parent
            if (chain_idx + 1 >= chain.size()) return false;
            ++chain_idx;
            if (!match_compound(*chain[chain_idx], compound)) return false;
        } else {
            // Descendant: any ancestor further up
            bool found = false;
            for (std::size_t a = chain_idx + 1; a < chain.size(); ++a) {
                if (match_compound(*chain[a], compound)) {
                    chain_idx = a;
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
    }
    return true;
}

} // namespace detail

inline bool matches(const dom::Element& el, const Selector& sel) {
    return detail::matches_full(el, sel);
}

inline bool matches(const dom::Element& el, std::string_view selector_text) {
    auto sel = parse_selector(selector_text);
    if (!sel) return false;
    return matches(el, *sel);
}

// Collect every element under `root` (including root) that matches.
inline std::vector<dom::ElementPtr> query_selector_all(const dom::ElementPtr& root,
                                                       std::string_view selector_text) {
    std::vector<dom::ElementPtr> result;
    if (!root) return result;
    auto sel = parse_selector(selector_text);
    if (!sel) return result;

    root->accept([&](dom::Element& el) {
        if (matches(el, *sel)) {
            result.push_back(el.shared_from_this());
        }
    });
    return result;
}

inline dom::ElementPtr query_selector(const dom::ElementPtr& root,
                                      std::string_view selector_text) {
    auto all = query_selector_all(root, selector_text);
    return all.empty() ? nullptr : all.front();
}

} // namespace svgpp2::css
