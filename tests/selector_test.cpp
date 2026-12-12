#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::css;

    // Build a small tree
    auto svg = Document::make("svg");
    svg->set("id", "root").set("width", "200");

    auto g = Document::make("g");
    g->set("class", "layer primary");
    svg->append(g);

    auto rect = Document::make("rect");
    rect->set("id", "box").set("class", "shape").set("fill", "red");
    g->append(rect);

    auto circle = Document::make("circle");
    circle->set("class", "shape accent").set("cx", "50");
    g->append(circle);

    auto text = Document::make("text");
    text->set("id", "label");
    svg->append(text);

    Document doc{svg};

    // 1. tag selector
    {
        auto all = doc.query_selector_all("rect");
        assert(all.size() == 1);
        assert(all[0]->tag() == "rect");
    }

    // 2. #id
    {
        auto el = doc.query_selector("#box");
        assert(el && el->tag() == "rect");
        auto missing = doc.query_selector("#nope");
        assert(!missing);
    }

    // 3. .class
    {
        auto shapes = doc.query_selector_all(".shape");
        assert(shapes.size() == 2);
    }

    // 4. attribute present / equals
    {
        auto filled = doc.query_selector_all("[fill]");
        assert(filled.size() == 1);
        auto red = doc.query_selector_all("[fill=red]");
        assert(red.size() == 1);
        auto blue = doc.query_selector_all("[fill=blue]");
        assert(blue.empty());
    }

    // 5. descendant combinator
    {
        auto nested = doc.query_selector_all("svg rect");
        assert(nested.size() == 1);
        auto none = doc.query_selector_all("text rect");
        assert(none.empty());
    }

    // 6. child combinator
    {
        auto direct = doc.query_selector_all("g > rect");
        assert(direct.size() == 1);
        auto not_direct = doc.query_selector_all("svg > rect");
        assert(not_direct.empty()); // rect is under g, not direct child of svg
    }

    // 7. compound: tag + class + id
    {
        auto el = doc.query_selector("rect#box.shape");
        assert(el && el->get("fill") && *el->get("fill") == "red");
    }

    // 8. matches() on element
    {
        assert(matches(*rect, "rect"));
        assert(matches(*rect, "#box"));
        assert(matches(*rect, ".shape"));
        assert(matches(*rect, "[fill=red]"));
        assert(!matches(*rect, "circle"));
    }

    // 9. multi-class
    {
        auto accents = doc.query_selector_all(".accent");
        assert(accents.size() == 1);
        assert(accents[0]->tag() == "circle");
    }

    std::cout << "All selector tests passed.\n";
    return 0;
}
