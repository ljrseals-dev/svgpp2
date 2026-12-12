#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace svgpp2::dom;
    using namespace svgpp2::geom;
    using namespace svgpp2::render;

    // ---- bbox ----
    {
        auto rect = Document::make("rect");
        rect->set("x","10").set("y","20").set("width","30").set("height","40");
        Rect bb = local_bbox(*rect);
        assert(bb.x == 10 && bb.y == 20 && bb.w == 30 && bb.h == 40);

        auto circ = Document::make("circle");
        circ->set("cx","50").set("cy","50").set("r","25");
        bb = local_bbox(*circ);
        assert(bb.x == 25 && bb.y == 25 && bb.w == 50 && bb.h == 50);
    }

    // ---- hit-test ----
    {
        auto svg = Document::make("svg");
        auto r1 = Document::make("rect");
        r1->set("x","0").set("y","0").set("width","100").set("height","100").set("id","bg");
        auto r2 = Document::make("rect");
        r2->set("x","20").set("y","20").set("width","30").set("height","30").set("id","fg");
        svg->append(r1);
        svg->append(r2); // later sibling = top of paint order
        Document doc{svg};

        auto hit = hit_test(doc, {25, 25});
        assert(hit && hit->get("id") && *hit->get("id") == "fg");

        hit = hit_test(doc, {5, 5});
        assert(hit && *hit->get("id") == "bg");

        hit = hit_test(doc, {200, 200});
        assert(!hit);

        // pointer-events none
        r2->set("pointer-events", "none");
        hit = hit_test(doc, {25, 25});
        assert(hit && *hit->get("id") == "bg");
    }

    // ---- circle hit ----
    {
        auto svg = Document::make("svg");
        auto c = Document::make("circle");
        c->set("cx","50").set("cy","50").set("r","20").set("id","c");
        svg->append(c);
        Document doc{svg};
        assert(hit_test(doc, {50, 50}));
        assert(!hit_test(doc, {80, 80}));
    }

    // ---- dirty tracker ----
    {
        DirtyTracker dt;
        assert(!dt.has_dirty());
        auto rect = Document::make("rect");
        rect->set("x","10").set("y","10").set("width","50").set("height","50");
        dt.mark_dirty(*rect);
        assert(dt.has_dirty());
        Rect d = dt.take_dirty();
        assert(d.x == 10 && d.w == 50);
        assert(!dt.has_dirty());
    }

    // ---- null backend render ----
    {
        auto doc = Document::load(R"(<svg>
            <rect x="0" y="0" width="10" height="10" fill="red"/>
            <circle cx="5" cy="5" r="3" fill="blue"/>
            <path d="M0 0 L10 10" fill="none"/>
        </svg>)");
        NullBackend nb;
        render_document(doc, nb, 100, 100);
        assert(nb.path_count >= 2); // rect synthesises path + explicit path
    }

    std::cout << "All geom/render tests passed.\n";
    return 0;
}
