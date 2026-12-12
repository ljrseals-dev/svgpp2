#pragma once
#include "svgpp2/dom/fwd.hpp"
#include "svgpp2/dom/element.hpp"
#include "svgpp2/dom/element_inl.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace svgpp2::dom {

class Document {
public:
    Document() : root_(make("svg")) {}
    explicit Document(ElementPtr root) : root_(std::move(root)) {}

    static ElementPtr make(std::string tag) {
        return std::make_shared<Element>(std::move(tag));
    }

    ElementPtr root() const noexcept { return root_; }
    void set_root(ElementPtr r) { root_ = std::move(r); }

    // Defined in <svgpp2/svgpp2.hpp>
    std::string to_string(bool pretty = false) const;
    static Document load(std::string_view text);

    // CSS query API (Track A) — defined in <svgpp2/svgpp2.hpp>
    ElementPtr query_selector(std::string_view selector) const;
    std::vector<ElementPtr> query_selector_all(std::string_view selector) const;

private:
    ElementPtr root_;
};

} // namespace svgpp2::dom
