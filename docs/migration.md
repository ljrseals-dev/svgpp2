# Migrating from svgpp 1.x to svgpp2

svgpp2 is **not** a drop-in fork. The two major conceptual differences:

1. **No Boost.Spirit, no Boost dependencies.** Replace your template-heavy
   `svgpp::svg_element_traits` usage with the DOM tree.
2. **Mutable DOM instead of a visitor.** Where 1.x required you to write a
   visitor to walk elements, svgpp2 lets you:

   ```cpp
   auto doc = svgpp2::dom::Document::load(svg_text);
   for (auto& rect : doc.root()->find_all("rect"))
       rect->set("fill", "#00f");
   auto out = doc.to_string(/*pretty=*/true);
   ```

If you need 1.x's compilation-time grammar policies, stay on 1.x. If you need
programmatic editing, round-tripping, or a much smaller dependency surface,
use svgpp2.
