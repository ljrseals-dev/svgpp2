#include <svgpp2/svgpp2.hpp>
#include <svgpp2/animate/timeline.hpp>
#include <iostream>
#include <iomanip>

// Minimal "sprite" demo: a rect that slides and a circle that pulses opacity.
// In a real app you would call timeline.tick(t) once per frame and re-render.

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::animate;
    using namespace svgpp2::geom;

    // Build a simple sprite sheet-like scene
    auto svg = Document::make("svg");
    svg->set("width", "200").set("height", "100").set("viewBox", "0 0 200 100");

    auto sprite = Document::make("rect");
    sprite->set("id", "hero")
          .set("x", "0").set("y", "30")
          .set("width", "40").set("height", "40")
          .set("fill", "steelblue");
    svg->append(sprite);

    auto pulse = Document::make("circle");
    pulse->set("id", "orb")
          .set("cx", "160").set("cy", "50").set("r", "20")
          .set("fill", "tomato")
          .set("opacity", "1");
    svg->append(pulse);

    Document doc{svg};

    // Programmatic timeline (sprite walk + opacity pulse)
    Timeline tl;
    tl.animate(sprite, "x", 0, 160, /*begin*/0, /*dur*/2.0, /*repeat*/2);
    tl.animate_values(pulse, "opacity", {1.0, 0.2, 1.0}, 0, 1.0, /*repeat*/4);

    // Also demonstrate SMIL-in-DOM loading
    auto anim = Document::make("animate");
    anim->set("attributeName", "r")
         .set("values", "20;30;20")
         .set("dur", "1s")
         .set("repeatCount", "3");
    pulse->append(anim);
    Timeline smil = load_smil(doc.root());

    DirtyTracker dirty;

    std::cout << "=== sprite animation frames ===\n";
    for (double t = 0; t <= 4.0; t += 0.5) {
        dirty.clear();
        tl.tick(t);
        smil.tick(t);
        dirty.mark_dirty(*sprite);
        dirty.mark_dirty(*pulse);

        auto x = sprite->get("x");
        auto op = pulse->get("opacity");
        auto r  = pulse->get("r");
        std::cout << std::fixed << std::setprecision(1)
                  << "t=" << t
                  << "  hero.x=" << (x ? *x : "?")
                  << "  orb.opacity=" << (op ? *op : "?")
                  << "  orb.r=" << (r ? *r : "?")
                  << "  dirty=[" << dirty.dirty_rect().x << ","
                  << dirty.dirty_rect().y << " "
                  << dirty.dirty_rect().w << "x" << dirty.dirty_rect().h << "]\n";
    }

    std::cout << "\n=== final SVG ===\n" << doc.to_string(true);
    return 0;
}
