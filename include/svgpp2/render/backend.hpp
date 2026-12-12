#pragma once
// Track C – abstract rendering backend interface.
// Header-only, zero dependencies.  Concrete backends (plutosvg, nanosvg,
// AGG, Skia, custom GPU, …) live outside this repository and implement
// the virtual interface.

#include "svgpp2/dom/document.hpp"
#include "svgpp2/dom/path.hpp"
#include "svgpp2/parser/path.hpp"
#include "svgpp2/geom/types.hpp"
#include "svgpp2/geom/bbox.hpp"
#include <cstdint>
#include <functional>

#include <string_view>
#include <vector>

namespace svgpp2::render {

struct Color {
    float r = 0, g = 0, b = 0, a = 1;
};

struct Paint {
    enum class Kind { None, Solid };
    Kind kind = Kind::None;
    Color solid;
};

struct PathStyle {
    Paint fill;
    Paint stroke;
    float stroke_width = 1.f;
};

class Backend {
public:
    virtual ~Backend() = default;

    virtual void begin_frame(int width, int height) = 0;
    virtual void end_frame() = 0;
    virtual void clear(Color c) { (void)c; }

    virtual void draw_path(const std::vector<dom::PathCommand>& cmds,
                           const PathStyle& style,
                           const geom::Matrix& transform) = 0;

    virtual void draw_rect(geom::Rect r, const PathStyle& style,
                           const geom::Matrix& transform) {
        std::vector<dom::PathCommand> cmds = {
            {dom::PathCommand::Move, false, {r.x, r.y}},
            {dom::PathCommand::Line, false, {r.x + r.w, r.y}},
            {dom::PathCommand::Line, false, {r.x + r.w, r.y + r.h}},
            {dom::PathCommand::Line, false, {r.x, r.y + r.h}},
            {dom::PathCommand::Close, false, {}}
        };
        draw_path(cmds, style, transform);
    }

    virtual void draw_circle(geom::Point /*center*/, double /*radius*/,
                             const PathStyle& /*style*/,
                             const geom::Matrix& /*transform*/) {}
};

class NullBackend : public Backend {
public:
    void begin_frame(int, int) override {}
    void end_frame() override {}
    void draw_path(const std::vector<dom::PathCommand>&,
                   const PathStyle&, const geom::Matrix&) override {
        ++path_count;
    }
    int path_count = 0;
};

inline void render_document(const dom::Document& doc, Backend& backend,
                            int width, int height) {
    backend.begin_frame(width, height);
    backend.clear({1, 1, 1, 1});

    if (!doc.root()) {
        backend.end_frame();
        return;
    }

    geom::Matrix identity;

    std::function<void(const dom::Element&, geom::Matrix)> walk;
    walk = [&](const dom::Element& el, geom::Matrix ctm) {
        PathStyle style;
        if (auto f = el.get("fill")) {
            if (*f == "none") {
                style.fill.kind = Paint::Kind::None;
            } else {
                style.fill.kind = Paint::Kind::Solid;
                if (*f == "red")        style.fill.solid = {1, 0, 0, 1};
                else if (*f == "green") style.fill.solid = {0, 1, 0, 1};
                else if (*f == "blue")  style.fill.solid = {0, 0, 1, 1};
                else if (*f == "black") style.fill.solid = {0, 0, 0, 1};
                else                    style.fill.solid = {0.5f, 0.5f, 0.5f, 1};
            }
        } else {
            style.fill.kind = Paint::Kind::Solid;
            style.fill.solid = {0, 0, 0, 1};
        }

        const auto& tag = el.tag();
        if (tag == "rect") {
            geom::Rect r{
                geom::detail::attr_d(el, "x"),
                geom::detail::attr_d(el, "y"),
                geom::detail::attr_d(el, "width"),
                geom::detail::attr_d(el, "height")
            };
            backend.draw_rect(r, style, ctm);
        } else if (tag == "circle") {
            geom::Point c{
                geom::detail::attr_d(el, "cx"),
                geom::detail::attr_d(el, "cy")
            };
            backend.draw_circle(c, geom::detail::attr_d(el, "r"), style, ctm);
        } else if (tag == "path") {
            if (auto d = el.get("d")) {
                auto cmds = parser::parse_path(*d);
                backend.draw_path(cmds, style, ctm);
            }
        }

        for (const auto& child : el.children())
            walk(*child, ctm);
    };

    walk(*doc.root(), identity);
    backend.end_frame();
}

} // namespace svgpp2::render
