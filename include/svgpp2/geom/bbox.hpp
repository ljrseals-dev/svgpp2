#pragma once
// Axis-aligned bounding boxes for basic SVG shapes + path data.
// Sufficient for hit-testing and dirty-rect tracking without a full renderer.

#include "svgpp2/geom/types.hpp"
#include "svgpp2/dom/element.hpp"
#include "svgpp2/dom/path.hpp"
#include "svgpp2/parser/path.hpp"
#include <cstdlib>
#include <string>
#include <string_view>

namespace svgpp2::geom {

namespace detail {
inline double to_d(std::string_view s, double fallback = 0) {
    if (s.empty()) return fallback;
    char* end = nullptr;
    double v = std::strtod(s.data(), &end);
    return (end == s.data()) ? fallback : v;
}
inline double attr_d(const dom::Element& el, std::string_view name, double fb = 0) {
    auto v = el.get(name);
    return v ? to_d(*v, fb) : fb;
}
} // namespace detail

// Local (untransformed) bbox of a single element based on its geometry attributes.
inline Rect local_bbox(const dom::Element& el) {
    const auto& tag = el.tag();

    if (tag == "rect") {
        double x = detail::attr_d(el, "x");
        double y = detail::attr_d(el, "y");
        double w = detail::attr_d(el, "width");
        double h = detail::attr_d(el, "height");
        return {x, y, w, h};
    }
    if (tag == "circle") {
        double cx = detail::attr_d(el, "cx");
        double cy = detail::attr_d(el, "cy");
        double r  = detail::attr_d(el, "r");
        return {cx - r, cy - r, 2 * r, 2 * r};
    }
    if (tag == "ellipse") {
        double cx = detail::attr_d(el, "cx");
        double cy = detail::attr_d(el, "cy");
        double rx = detail::attr_d(el, "rx");
        double ry = detail::attr_d(el, "ry");
        return {cx - rx, cy - ry, 2 * rx, 2 * ry};
    }
    if (tag == "line") {
        double x1 = detail::attr_d(el, "x1");
        double y1 = detail::attr_d(el, "y1");
        double x2 = detail::attr_d(el, "x2");
        double y2 = detail::attr_d(el, "y2");
        double x = std::min(x1, x2), y = std::min(y1, y2);
        return {x, y, std::abs(x2 - x1), std::abs(y2 - y1)};
    }
    if (tag == "path") {
        auto d = el.get("d");
        if (!d) return {};
        auto cmds = parser::parse_path(*d);
        if (cmds.empty()) return {};
        double minx = 1e300, miny = 1e300, maxx = -1e300, maxy = -1e300;
        double cx = 0, cy = 0;
        for (const auto& c : cmds) {
            auto upd = [&](double x, double y) {
                minx = std::min(minx, x); miny = std::min(miny, y);
                maxx = std::max(maxx, x); maxy = std::max(maxy, y);
                cx = x; cy = y;
            };
            using K = dom::PathCommand::Kind;
            const auto& p = c.params;
            switch (c.kind) {
                case K::Move: case K::Line:
                    if (p.size() >= 2) {
                        double x = c.relative ? cx + p[0] : p[0];
                        double y = c.relative ? cy + p[1] : p[1];
                        upd(x, y);
                    }
                    break;
                case K::HLine:
                    if (!p.empty()) {
                        double x = c.relative ? cx + p[0] : p[0];
                        upd(x, cy);
                    }
                    break;
                case K::VLine:
                    if (!p.empty()) {
                        double y = c.relative ? cy + p[0] : p[0];
                        upd(cx, y);
                    }
                    break;
                case K::Cubic:
                    if (p.size() >= 6) {
                        // include control points for a conservative bbox
                        for (int i = 0; i < 6; i += 2) {
                            double x = c.relative ? cx + p[i] : p[i];
                            double y = c.relative ? cy + p[i+1] : p[i+1];
                            upd(x, y);
                        }
                    }
                    break;
                case K::Quad:
                    if (p.size() >= 4) {
                        for (int i = 0; i < 4; i += 2) {
                            double x = c.relative ? cx + p[i] : p[i];
                            double y = c.relative ? cy + p[i+1] : p[i+1];
                            upd(x, y);
                        }
                    }
                    break;
                case K::Close: break;
                default: break;
            }
        }
        if (minx > maxx) return {};
        return {minx, miny, maxx - minx, maxy - miny};
    }
    // <g>, <svg>, <text>, etc. – union of children computed by caller
    return {};
}

// Union of local_bbox of el and all descendants (no transforms applied).
inline Rect subtree_bbox(const dom::Element& el) {
    Rect r = local_bbox(el);
    for (const auto& c : el.children())
        r = r.united(subtree_bbox(*c));
    return r;
}

} // namespace svgpp2::geom
