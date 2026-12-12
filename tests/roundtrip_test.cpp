#include <svgpp2/svgpp2.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace svgpp2::dom;

    // 1. build → serialize
    {
        auto svg = Document::make("svg");
        svg->set("width", "100").set("height", "100");
        auto rect = Document::make("rect");
        rect->set("x", "10").set("y", "20").set("fill", "red");
        svg->append(rect);
        Document doc{svg};
        auto s = doc.to_string();
        assert(s.find("width=\"100\"") != std::string::npos);
        assert(s.find("<rect") != std::string::npos);
        assert(s.find("fill=\"red\"") != std::string::npos);
    }

    // 2. load + edit
    {
        auto doc = Document::load(R"(<svg width="100"><rect x="10" fill="red"/></svg>)");
        assert(doc.root() && doc.root()->tag() == "svg");
        assert(doc.root()->child_count() == 1);
        auto rect = doc.root()->find_first("rect");
        assert(rect && rect->has("fill"));
        assert(*rect->get("fill") == "red");
        rect->set("fill", "blue");
        assert(*rect->get("fill") == "blue");
    }

    // 3. round-trip: load → save → load
    {
        auto doc = Document::load(R"(<svg width="200"><circle cx="50" cy="50" r="20"/></svg>)");
        auto doc2 = Document::load(doc.to_string());
        assert(doc2.root());
        auto c = doc2.root()->find_first("circle");
        assert(c && *c->get("cx") == "50");
    }

    // 4. parent linkage
    {
        auto svg = Document::make("svg");
        auto g   = Document::make("g");
        svg->append(g);
        assert(g->parent() == svg);
    }

    // 5. path parser
    {
        auto cmds = svgpp2::parser::parse_path("M 10 10 L 20 20 C 30 30 40 40 50 50 Z");
        assert(cmds.size() == 4);
        assert(cmds[0].kind == PathCommand::Move);
        assert(cmds[0].params[0] == 10.0);
        assert(cmds[2].kind == PathCommand::Cubic);
        assert(cmds[3].kind == PathCommand::Close);
    }

    // 6. implicit lineto after moveto + relative
    {
        auto cmds = svgpp2::parser::parse_path("m 0 0 10 0 0 10 z");
        assert(cmds.size() == 4);
        assert(cmds[0].kind == PathCommand::Move  && !cmds[0].relative); // first m → abs
        assert(cmds[1].kind == PathCommand::Line);
        assert(cmds[2].kind == PathCommand::Line);
        assert(cmds[3].kind == PathCommand::Close);
    }

    std::cout << "All tests passed.\n";
    return 0;
}
