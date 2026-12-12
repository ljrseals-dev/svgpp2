#pragma once
// Hit-testing: find the top-most element under a point.
// Implements a practical subset of SVG pointer-events semantics
// without requiring a full rendering backend.

#include "svgpp2/geom/bbox.hpp"
#include "svgpp2/dom/document.hpp"
#include <cmath>
#include <string_view>

namespace svgpp2::geom {

struct HitTestOptions {
    bool fill   = true;   // test filled area
    bool stroke = true;   // test stroked outline (approx via expanded bbox)
    double stroke_slop = 2.0; // extra pixels around stroke for picking
};

namespace detail {

inline bool point_in_circle(Point p, double cx, double cy, double r) {
    double dx = p.x - cx, dy = p.y - cy;
    return dx * dx + dy * dy <= r * r;
}

inline bool point_in_ellipse(Point p, double cx, double cy, double rx, double ry) {
    if (rx <= 0 || ry <= 0) return false;
    double dx = (p.x - cx) / rx, dy = (p.y - cy) / ry;
    return dx * dx + dy * dy <= 1.0;
}

inline bool point_in_rect(Point p, double x, double y, double w, double h) {
    return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h;
}

// Very cheap path hit: point inside the path's axis-aligned bbox
// (conservative; a real winding-number test would be a follow-on).
inline bool point_near_path(Point p, const dom::Element& el, double slop) {
    Rect bb = local_bbox(el);
    if (bb.empty()) return false;
    bb.x -= slop; bb.y -= slop; bb.w += 2 * slop; bb.h += 2 * slop;
    return bb.contains(p);
}

inline bool element_hits(const dom::Element& el, Point p, const HitTestOptions& opt) {
    // honour pointer-events="none"
    if (auto pe = el.get("pointer-events")) {
        if (*pe == "none") return false;
    }

    const auto& tag = el.tag();

    if (tag == "rect") {
        double x = attr_d(el, "x"), y = attr_d(el, "y");
        double w = attr_d(el, "width"), h = attr_d(el, "height");
        if (opt.fill && point_in_rect(p, x, y, w, h)) return true;
        if (opt.stroke) {
            // expanded rect
            double s = opt.stroke_slop;
            if (point_in_rect(p, x - s, y - s, w + 2*s, h + 2*s) &&
                !point_in_rect(p, x + s, y + s, std::max(0.0, w - 2*s), std::max(0.0, h - 2*s)))
                return true;
        }
        return false;
    }
    if (tag == "circle") {
        double cx = attr_d(el, "cx"), cy = attr_d(el, "cy"), r = attr_d(el, "r");
        if (opt.fill && point_in_circle(p, cx, cy, r)) return true;
        if (opt.stroke && point_in_circle(p, cx, cy, r + opt.stroke_slop) &&
            !point_in_circle(p, cx, cy, std::max(0.0, r - opt.stroke_slop)))
            return true;
        return false;
    }
    if (tag == "ellipse") {
        double cx = attr_d(el, "cx"), cy = attr_d(el, "cy");
        double rx = attr_d(el, "rx"), ry = attr_d(el, "ry");
        if (opt.fill && point_in_ellipse(p, cx, cy, rx, ry)) return true;
        if (opt.stroke && point_in_ellipse(p, cx, cy, rx + opt.stroke_slop, ry + opt.stroke_slop) &&
            !point_in_ellipse(p, cx, cy, std::max(0.0, rx - opt.stroke_slop),
                                         std::max(0.0, ry - opt.stroke_slop)))
            return true;
        return false;
    }
    if (tag == "path") {
        return point_near_path(p, el, opt.stroke ? opt.stroke_slop : 0);
    }
    // groups / svg / text: no intrinsic geometry
    return false;
}

// Depth-first, reverse-child order so later siblings (top of paint order) win.
inline dom::ElementPtr hit_test_rec(const dom::ElementPtr& el, Point p,
                                    const HitTestOptions& opt) {
    if (!el) return nullptr;

    // children first (top-most last in paint order → walk reverse)
    const auto& kids = el->children();
    for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
        if (auto hit = hit_test_rec(*it, p, opt)) return hit;
    }
    if (element_hits(*el, p, opt)) return el;
    return nullptr;
}

} // namespace detail

inline dom::ElementPtr hit_test(const dom::ElementPtr& root, Point p,
                                HitTestOptions opt = {}) {
    return detail::hit_test_rec(root, p, opt);
}

inline dom::ElementPtr hit_test(const dom::Document& doc, Point p,
                                HitTestOptions opt = {}) {
    return hit_test(doc.root(), p, opt);
}

} // namespace svgpp2::geom
