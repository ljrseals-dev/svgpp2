#pragma once
#include <string>
#include <string_view>

namespace svgpp2::dom {

class Attribute {
public:
    Attribute() = default;
    Attribute(std::string name, std::string value)
        : name_(std::move(name)), value_(std::move(value)) {}

    const std::string& name()  const noexcept { return name_;  }
    const std::string& value() const noexcept { return value_; }

    Attribute& value(std::string v) { value_ = std::move(v); return *this; }

private:
    std::string name_;
    std::string value_;
};

} // namespace svgpp2::dom
