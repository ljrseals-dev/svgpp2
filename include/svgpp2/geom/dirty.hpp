#pragma once
// Dirty-rectangle tracking: accumulate axis-aligned damage regions
// when the DOM is mutated.  Call mark_dirty() after any change that
// affects rendering; then consume dirty_rects() once per frame.

#include "svgpp2/geom/bbox.hpp"
#include "svgpp2/dom/document.hpp"
#include <vector>

namespace svgpp2::geom {

class DirtyTracker {
public:
    void mark_dirty(const dom::Element& el) {
        Rect r = subtree_bbox(el);
        if (!r.empty())
            dirty_ = dirty_.united(r);
        has_dirty_ = true;
    }

    void mark_dirty(Rect r) {
        if (!r.empty()) {
            dirty_ = dirty_.united(r);
            has_dirty_ = true;
        }
    }

    void mark_full() {
        dirty_ = {0, 0, 1e9, 1e9}; // caller should clip to viewport
        has_dirty_ = true;
    }

    bool has_dirty() const noexcept { return has_dirty_; }

    Rect dirty_rect() const noexcept { return dirty_; }

    // Consume and clear.
    Rect take_dirty() {
        Rect r = dirty_;
        dirty_ = {};
        has_dirty_ = false;
        return r;
    }

    void clear() {
        dirty_ = {};
        has_dirty_ = false;
    }

private:
    Rect dirty_;
    bool has_dirty_ = false;
};

} // namespace svgpp2::geom
