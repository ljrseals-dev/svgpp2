#pragma once
// Minimal geometry primitives – zero deps, header-only.

#include <algorithm>
#include <cmath>
#include <optional>

namespace svgpp2::geom {

struct Point {
    double x = 0, y = 0;
};

struct Rect {
    double x = 0, y = 0, w = 0, h = 0;

    bool empty() const noexcept { return w <= 0 || h <= 0; }
    bool contains(Point p) const noexcept {
        return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
    }
    Rect united(Rect o) const {
        if (empty()) return o;
        if (o.empty()) return *this;
        double x1 = std::min(x, o.x);
        double y1 = std::min(y, o.y);
        double x2 = std::max(x + w, o.x + o.w);
        double y2 = std::max(y + h, o.y + o.h);
        return {x1, y1, x2 - x1, y2 - y1};
    }
};

struct Matrix {
    // column-major 3x2 affine: [a c e; b d f; 0 0 1]
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

    static Matrix identity() { return {}; }
    static Matrix translate(double tx, double ty) { return {1, 0, 0, 1, tx, ty}; }
    static Matrix scale(double sx, double sy) { return {sx, 0, 0, sy, 0, 0}; }

    Matrix operator*(const Matrix& o) const {
        return {
            a * o.a + c * o.b,
            b * o.a + d * o.b,
            a * o.c + c * o.d,
            b * o.c + d * o.d,
            a * o.e + c * o.f + e,
            b * o.e + d * o.f + f
        };
    }
    Point map(Point p) const {
        return {a * p.x + c * p.y + e, b * p.x + d * p.y + f};
    }
};

} // namespace svgpp2::geom
