#pragma once
#include "svgpp2/dom/element.hpp"
#include <algorithm>

namespace svgpp2::dom {

inline Element& Element::set(std::string name, std::string value) {
    for (auto& a : attrs_)
        if (a.name() == name) { a.value(std::move(value)); return *this; }
    attrs_.emplace_back(std::move(name), std::move(value));
    return *this;
}

inline std::optional<std::string_view> Element::get(std::string_view name) const {
    for (const auto& a : attrs_) if (a.name() == name) return a.value();
    return std::nullopt;
}

inline bool Element::has(std::string_view name) const noexcept {
    for (const auto& a : attrs_) if (a.name() == name) return true;
    return false;
}

inline bool Element::remove_attr(std::string_view name) noexcept {
    auto it = std::find_if(attrs_.begin(), attrs_.end(),
        [&](const Attribute& a) { return a.name() == name; });
    if (it == attrs_.end()) return false;
    attrs_.erase(it);
    return true;
}

inline Element& Element::append(ElementPtr child) {
    if (!child) return *this;
    child->parent_ = shared_from_this();
    children_.push_back(std::move(child));
    return *this;
}

inline Element& Element::insert(std::size_t index, ElementPtr child) {
    if (!child) return *this;
    if (index > children_.size()) index = children_.size();
    child->parent_ = shared_from_this();
    children_.insert(children_.begin() + static_cast<std::ptrdiff_t>(index), std::move(child));
    return *this;
}

inline bool Element::remove(const ElementPtr& child) noexcept {
    auto it = std::find(children_.begin(), children_.end(), child);
    if (it == children_.end()) return false;
    children_.erase(it);
    return true;
}

inline ElementPtr Element::child(std::size_t index) const {
    return index < children_.size() ? children_[index] : nullptr;
}

inline ElementPtr Element::find_first(std::string_view tag) const {
    for (const auto& c : children_) if (c->tag() == tag) return c;
    for (const auto& c : children_)
        if (auto r = c->find_first(tag)) return r;
    return nullptr;
}

inline std::vector<ElementPtr> Element::find_all(std::string_view tag) const {
    std::vector<ElementPtr> out;
    for (const auto& c : children_) {
        if (c->tag() == tag) out.push_back(c);
        auto sub = c->find_all(tag);
        out.insert(out.end(), sub.begin(), sub.end());
    }
    return out;
}

inline void Element::accept(const std::function<void(Element&)>& v) {
    v(*this);
    for (const auto& c : children_) c->accept(v);
}

} // namespace svgpp2::dom
