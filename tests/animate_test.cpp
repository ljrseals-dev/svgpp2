#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>
#include <cmath>

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::animate;

    auto el = Document::make("rect");
    el->set("x", "0");

    Timeline tl;
    tl.animate(el, "x", 0, 100, 0, 1.0, 1);

    tl.tick(0.0);
    assert(std::abs(std::strtod(el->get("x")->data(), nullptr) - 0) < 1e-6);

    tl.tick(0.5);
    double mid = std::strtod(el->get("x")->data(), nullptr);
    assert(std::abs(mid - 50) < 1e-3);

    tl.tick(1.0);
    assert(std::abs(std::strtod(el->get("x")->data(), nullptr) - 100) < 1e-6);

    // freeze after end
    tl.tick(2.0);
    assert(std::abs(std::strtod(el->get("x")->data(), nullptr) - 100) < 1e-6);

    // values keyframes
    auto c = Document::make("circle");
    c->set("r", "10");
    Timeline tl2;
    tl2.animate_values(c, "r", {10, 30, 10}, 0, 2.0, 1);
    tl2.tick(0.0);
    assert(std::abs(std::strtod(c->get("r")->data(), nullptr) - 10) < 1e-3);
    tl2.tick(1.0);
    assert(std::abs(std::strtod(c->get("r")->data(), nullptr) - 30) < 1e-3);

    // SMIL load
    auto svg = Document::make("svg");
    auto target = Document::make("rect");
    target->set("x", "0");
    svg->append(target);
    auto anim = Document::make("animate");
    anim->set("attributeName", "x").set("from", "0").set("to", "50")
         .set("dur", "1s").set("repeatCount", "1");
    target->append(anim);
    Document doc{svg};
    auto smil = load_smil(doc.root());
    smil.tick(0.5);
    double x = std::strtod(target->get("x")->data(), nullptr);
    assert(std::abs(x - 25) < 1e-3);

    std::cout << "All animate tests passed.\n";
    return 0;
}
