#pragma once
#include "svgpp2/dom/path.hpp"
#include <cctype>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace svgpp2::parser {

namespace detail {

struct PathCursor {
    std::string_view s;
    std::size_t i = 0;
    void skip_sep() {
        while (i < s.size() &&
               (std::isspace(static_cast<unsigned char>(s[i])) || s[i] == ','))
            ++i;
    }
    bool eof() const { return i >= s.size(); }
};

inline double parse_number(PathCursor& c, bool& ok) {
    c.skip_sep();
    if (c.eof()) { ok = false; return 0.0; }
    std::size_t start = c.i;
    if (c.s[c.i] == '+' || c.s[c.i] == '-') ++c.i;
    bool digits = false;
    while (c.i < c.s.size() && std::isdigit(static_cast<unsigned char>(c.s[c.i])))
        { ++c.i; digits = true; }
    if (c.i < c.s.size() && c.s[c.i] == '.') {
        ++c.i;
        while (c.i < c.s.size() && std::isdigit(static_cast<unsigned char>(c.s[c.i])))
            { ++c.i; digits = true; }
    }
    if (digits && c.i < c.s.size() && (c.s[c.i] == 'e' || c.s[c.i] == 'E')) {
        ++c.i;
        if (c.i < c.s.size() && (c.s[c.i] == '+' || c.s[c.i] == '-')) ++c.i;
        while (c.i < c.s.size() && std::isdigit(static_cast<unsigned char>(c.s[c.i])))
            ++c.i;
    }
    if (!digits) { ok = false; return 0.0; }
    std::string num(c.s.substr(start, c.i - start));
    ok = true;
    return std::strtod(num.c_str(), nullptr);
}

} // namespace detail

inline std::vector<dom::PathCommand> parse_path(std::string_view d) {
    std::vector<dom::PathCommand> out;
    detail::PathCursor c{d};
    char cmd = 0;
    bool first_command = true;
    // After the first pair of a moveto, subsequent pairs (without a new letter)
    // become implicit lineto. This flag tracks that state for the current cmd.
    bool moveto_pair_emitted = false;

    while (true) {
        c.skip_sep();
        if (c.eof()) break;

        char ch = c.s[c.i];
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            cmd = ch;
            ++c.i;
            moveto_pair_emitted = false; // new letter resets
        } else if (cmd == 0) {
            break;
        }

        const char uc = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd)));
        bool rel = std::islower(static_cast<unsigned char>(cmd)) != 0;

        // SVG spec: a leading relative 'm' is treated as absolute 'M'.
        if (first_command && uc == 'M' && rel) rel = false;
        first_command = false;

        if (uc == 'Z') {
            dom::PathCommand pc;
            pc.kind = dom::PathCommand::Close;
            out.push_back(std::move(pc));
            moveto_pair_emitted = false;
            continue;
        }

        auto read = [&](int n) {
            std::vector<double> v;
            bool ok = true;
            for (int k = 0; k < n && ok; ++k) v.push_back(detail::parse_number(c, ok));
            return ok ? std::optional<std::vector<double>>(std::move(v)) : std::nullopt;
        };

        dom::PathCommand::Kind kind;
        int need = 0;
        switch (uc) {
            case 'M': kind = dom::PathCommand::Move;  need = 2; break;
            case 'L': kind = dom::PathCommand::Line;  need = 2; break;
            case 'H': kind = dom::PathCommand::HLine; need = 1; break;
            case 'V': kind = dom::PathCommand::VLine; need = 1; break;
            case 'C': kind = dom::PathCommand::Cubic; need = 6; break;
            case 'S': kind = dom::PathCommand::SCubic;need = 4; break;
            case 'Q': kind = dom::PathCommand::Quad;  need = 4; break;
            case 'T': kind = dom::PathCommand::SQuad; need = 2; break;
            case 'A': kind = dom::PathCommand::Arc;   need = 7; break;
            default: return out;
        }

        // After the first pair of a moveto, further pairs become lineto.
        if (uc == 'M' && moveto_pair_emitted) {
            kind = dom::PathCommand::Line;
        }

        auto v = read(need);
        if (!v) return out;

        out.push_back({kind, rel, std::move(*v)});

        if (uc == 'M') {
            moveto_pair_emitted = true;
        }
    }
    return out;
}

} // namespace svgpp2::parser
