#include <svgpp2/svgpp2.hpp>
#include <iostream>

int main() {
    using namespace svgpp2::dom;

    auto doc = Document::load(R"(<?xml version="1.0"?>
<svg xmlns="http://www.w3.org/2000/svg" width="100" height="100">
  <rect x="10" y="10" width="80" height="80" fill="red"/>
</svg>)");

    if (!doc.root()) {
        std::cerr << "parse failed\n";
        return 1;
    }

    std::cout << "root = " << doc.root()->tag()
              << ", children = " << doc.root()->child_count() << "\n";

    if (auto rect = doc.root()->find_first("rect")) {
        rect->set("fill", "blue").set("stroke", "black").set("stroke-width", "2");
    }

    auto circle = Document::make("circle");
    circle->set("cx", "50").set("cy", "50").set("r", "20").set("fill", "green");
    doc.root()->append(circle);

    std::cout << "\n--- modified (compact) ---\n" << doc.to_string(false) << "\n";
    std::cout << "\n--- modified (pretty) ---\n"  << doc.to_string(true)  << "\n";

    auto cmds = svgpp2::parser::parse_path("M10 10 h80 v80 h-80 Z");
    std::cout << "\npath commands: " << cmds.size() << "\n";
    for (const auto& c : cmds)
        std::cout << "  " << PathCommand::kind_name(c.kind)
                  << (c.relative ? " (rel)" : " (abs)") << "\n";
    return 0;
}
