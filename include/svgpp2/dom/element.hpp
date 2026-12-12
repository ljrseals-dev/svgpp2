#pragma once
#include "svgpp2/dom/fwd.hpp"
#include "svgpp2/dom/attribute.hpp"
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <cstddef>

namespace svgpp2::dom {

class Element : public std::enable_shared_from_this<Element> {
public:
    explicit Element(std::string tag) : tag_(std::move(tag)) {}

    const std::string& tag() const noexcept { return tag_; }

    // ---- Attributes ----
    Element& set(std::string name, std::string value);
    std::optional<std::string_view> get(std::string_view name) const;
    bool has(std::string_view name) const noexcept;
    bool remove_attr(std::string_view name) noexcept;
    const std::vector<Attribute>& attributes() const noexcept { return attrs_; }

    // ---- Children ----
    Element& append(ElementPtr child);
    Element& insert(std::size_t index, ElementPtr child);
    bool remove(const ElementPtr& child) noexcept;
    const std::vector<ElementPtr>& children() const noexcept { return children_; }
    std::size_t child_count() const noexcept { return children_.size(); }
    ElementPtr child(std::size_t index) const;
    ElementPtr parent() const noexcept { return parent_.lock(); }

    // ---- Text ----
    Element& set_text(std::string t) { text_ = std::move(t); return *this; }
    const std::string& text() const noexcept { return text_; }

    // ---- Search ----
    ElementPtr find_first(std::string_view tag) const;
    std::vector<ElementPtr> find_all(std::string_view tag) const;

    // ---- Traversal ----
    void accept(const std::function<void(Element&)>& visitor);

private:
    std::string tag_;
    std::vector<Attribute> attrs_;
    std::vector<ElementPtr> children_;
    std::weak_ptr<Element> parent_;
    std::string text_;
};

} // namespace svgpp2::dom
