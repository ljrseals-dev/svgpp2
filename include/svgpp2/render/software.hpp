#pragma once
// Simple software rasterizer backend – fills an RGBA buffer.
// Covers rect / circle / basic path fills for sprite & icon use.
// Zero external deps.  Pair with png.hpp for file output.
//
// Hardened for MCP / untrusted input:
//   - explicit max dimension and pixel-count caps
//   - overflow-safe size arithmetic
//   - rejected frames leave the previous buffer unchanged

#include "svgpp2/render/backend.hpp"
#include "svgpp2/geom/types.hpp"
#include "svgpp2/parser/path.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace svgpp2::render {

struct RasterLimits {
    int max_width  = 8192;
    int max_height = 8192;
    // max_pixels prevents width*height overflow and runaway memory
    std::size_t max_pixels = 8192ull * 8192ull; // 64M pixels ≈ 256 MiB RGBA
};

class SoftwareBackend : public Backend {
public:
    explicit SoftwareBackend(int w = 0, int h = 0,
                             RasterLimits limits = {})
        : limits_(limits)
    {
        resize(w, h);
    }

    const RasterLimits& limits() const noexcept { return limits_; }
    void set_limits(RasterLimits lim) { limits_ = lim; }

    // Returns false if dimensions are rejected (overflow / over limit).
    bool resize(int w, int h) {
        if (w < 0 || h < 0) return false;
        if (w > limits_.max_width || h > limits_.max_height) return false;

        // Overflow-safe pixel count: w * h
        if (w > 0 && static_cast<std::size_t>(h) >
                limits_.max_pixels / static_cast<std::size_t>(w)) {
            return false;
        }
        const std::size_t pixels = static_cast<std::size_t>(w) *
                                   static_cast<std::size_t>(h);

        // Overflow-safe byte count: pixels * 4
        if (pixels > (std::numeric_limits<std::size_t>::max)() / 4) {
            return false;
        }
        const std::size_t bytes = pixels * 4;

        try {
            pixels_.assign(bytes, 0);
        } catch (...) {
            return false;
        }
        width_ = w;
        height_ = h;
        return true;
    }

    int width()  const noexcept { return width_; }
    int height() const noexcept { return height_; }
    const std::vector<std::uint8_t>& pixels() const noexcept { return pixels_; }
    std::vector<std::uint8_t>&       pixels()       noexcept { return pixels_; }

    // True if the last begin_frame was accepted.
    bool frame_ok() const noexcept { return frame_ok_; }

    void begin_frame(int w, int h) override {
        frame_ok_ = false;
        if (w == width_ && h == height_ && !pixels_.empty()) {
            std::fill(pixels_.begin(), pixels_.end(), 0);
            frame_ok_ = true;
            return;
        }
        frame_ok_ = resize(w, h);
    }

    void end_frame() override {}

    void clear(Color c) override {
        if (!frame_ok_ || pixels_.empty()) return;
        auto r = to_u8(c.r), g = to_u8(c.g), b = to_u8(c.b), a = to_u8(c.a);
        const std::size_t n = static_cast<std::size_t>(width_) *
                              static_cast<std::size_t>(height_);
        // Guard: buffer must hold n*4 bytes
        if (pixels_.size() < n * 4) return;
        for (std::size_t i = 0; i < n; ++i) {
            pixels_[i*4+0] = r; pixels_[i*4+1] = g;
            pixels_[i*4+2] = b; pixels_[i*4+3] = a;
        }
    }

    void draw_path(const std::vector<dom::PathCommand>& cmds,
                   const PathStyle& style,
                   const geom::Matrix& xf) override {
        if (!frame_ok_ || style.fill.kind == Paint::Kind::None) return;
        std::vector<geom::Point> poly;
        poly.reserve(cmds.size() * 4);
        double cx = 0, cy = 0;
        for (const auto& c : cmds) {
            using K = dom::PathCommand::Kind;
            const auto& p = c.params;
            auto map = [&](double x, double y) { return xf.map({x, y}); };
            switch (c.kind) {
                case K::Move:
                case K::Line:
                    if (p.size() >= 2) {
                        cx = c.relative ? cx + p[0] : p[0];
                        cy = c.relative ? cy + p[1] : p[1];
                        poly.push_back(map(cx, cy));
                    }
                    break;
                case K::HLine:
                    if (!p.empty()) {
                        cx = c.relative ? cx + p[0] : p[0];
                        poly.push_back(map(cx, cy));
                    }
                    break;
                case K::VLine:
                    if (!p.empty()) {
                        cy = c.relative ? cy + p[0] : p[0];
                        poly.push_back(map(cx, cy));
                    }
                    break;
                case K::Cubic:
                    if (p.size() >= 6) {
                        double x0 = cx, y0 = cy;
                        double x1 = c.relative ? cx + p[0] : p[0];
                        double y1 = c.relative ? cy + p[1] : p[1];
                        double x2 = c.relative ? cx + p[2] : p[2];
                        double y2 = c.relative ? cy + p[3] : p[3];
                        double x3 = c.relative ? cx + p[4] : p[4];
                        double y3 = c.relative ? cy + p[5] : p[5];
                        for (int s = 1; s <= 8; ++s) {
                            double t = s / 8.0, u = 1 - t;
                            double x = u*u*u*x0 + 3*u*u*t*x1 + 3*u*t*t*x2 + t*t*t*x3;
                            double y = u*u*u*y0 + 3*u*u*t*y1 + 3*u*t*t*y2 + t*t*t*y3;
                            poly.push_back(map(x, y));
                        }
                        cx = x3; cy = y3;
                    }
                    break;
                case K::Close:
                    if (!poly.empty()) poly.push_back(poly.front());
                    break;
                default: break;
            }
        }
        if (poly.size() >= 3)
            fill_polygon(poly, style.fill.solid);
    }

    void draw_rect(geom::Rect r, const PathStyle& style,
                   const geom::Matrix& xf) override {
        if (!frame_ok_ || style.fill.kind == Paint::Kind::None) return;
        if (xf.a == 1 && xf.b == 0 && xf.c == 0 && xf.d == 1) {
            int x0 = clamp_x(static_cast<int>(std::floor(r.x + xf.e)));
            int y0 = clamp_y(static_cast<int>(std::floor(r.y + xf.f)));
            int x1 = clamp_x(static_cast<int>(std::ceil(r.x + r.w + xf.e)));
            int y1 = clamp_y(static_cast<int>(std::ceil(r.y + r.h + xf.f)));
            if (x1 <= x0 || y1 <= y0) return;
            auto col = style.fill.solid;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                    put(x, y, col);
            return;
        }
        Backend::draw_rect(r, style, xf);
    }

    void draw_circle(geom::Point center, double radius,
                     const PathStyle& style,
                     const geom::Matrix& xf) override {
        if (!frame_ok_ || style.fill.kind == Paint::Kind::None || radius <= 0) return;
        auto c = xf.map(center);
        double sx = std::sqrt(xf.a * xf.a + xf.b * xf.b);
        double rad = radius * sx;
        if (!(rad > 0) || !std::isfinite(rad)) return;
        int x0 = clamp_x(static_cast<int>(std::floor(c.x - rad)));
        int y0 = clamp_y(static_cast<int>(std::floor(c.y - rad)));
        int x1 = clamp_x(static_cast<int>(std::ceil(c.x + rad)));
        int y1 = clamp_y(static_cast<int>(std::ceil(c.y + rad)));
        double r2 = rad * rad;
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                double dx = x + 0.5 - c.x, dy = y + 0.5 - c.y;
                if (dx*dx + dy*dy <= r2)
                    put(x, y, style.fill.solid);
            }
        }
    }

private:
    static std::uint8_t to_u8(float v) {
        v = std::max(0.f, std::min(1.f, v));
        return static_cast<std::uint8_t>(v * 255.f + 0.5f);
    }
    int clamp_x(int x) const { return std::max(0, std::min(width_, x)); }
    int clamp_y(int y) const { return std::max(0, std::min(height_, y)); }

    void put(int x, int y, Color c) {
        if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
        const std::size_t i = static_cast<std::size_t>(y) *
                              static_cast<std::size_t>(width_) * 4u +
                              static_cast<std::size_t>(x) * 4u;
        if (i + 3 >= pixels_.size()) return; // belt-and-suspenders
        float sa = c.a;
        float da = pixels_[i+3] / 255.f;
        float out_a = sa + da * (1 - sa);
        if (out_a <= 0) return;
        auto blend = [&](float s, std::uint8_t d) {
            return static_cast<std::uint8_t>(
                ((s * sa + (d/255.f) * da * (1-sa)) / out_a) * 255.f + 0.5f);
        };
        pixels_[i+0] = blend(c.r, pixels_[i+0]);
        pixels_[i+1] = blend(c.g, pixels_[i+1]);
        pixels_[i+2] = blend(c.b, pixels_[i+2]);
        pixels_[i+3] = to_u8(out_a);
    }

    void fill_polygon(const std::vector<geom::Point>& poly, Color col) {
        if (poly.size() < 3) return;
        double miny = poly[0].y, maxy = poly[0].y;
        for (auto& p : poly) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) return;
            miny = std::min(miny, p.y); maxy = std::max(maxy, p.y);
        }
        int y0 = clamp_y(static_cast<int>(std::floor(miny)));
        int y1 = clamp_y(static_cast<int>(std::ceil(maxy)));
        for (int y = y0; y < y1; ++y) {
            double scan = y + 0.5;
            std::vector<double> xs;
            xs.reserve(poly.size());
            for (std::size_t i = 0, n = poly.size(); i < n; ++i) {
                auto a = poly[i], b = poly[(i+1)%n];
                if ((a.y <= scan && b.y > scan) || (b.y <= scan && a.y > scan)) {
                    double t = (scan - a.y) / (b.y - a.y);
                    xs.push_back(a.x + t * (b.x - a.x));
                }
            }
            std::sort(xs.begin(), xs.end());
            for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
                int x0 = clamp_x(static_cast<int>(std::floor(xs[i])));
                int x1 = clamp_x(static_cast<int>(std::ceil(xs[i+1])));
                for (int x = x0; x < x1; ++x) put(x, y, col);
            }
        }
    }

    RasterLimits limits_;
    int width_ = 0, height_ = 0;
    bool frame_ok_ = false;
    std::vector<std::uint8_t> pixels_;
};

} // namespace svgpp2::render
