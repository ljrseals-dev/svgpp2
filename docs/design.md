# svgpp2 Design Notes

## Why a DOM?
`nanosvg` and `plutosvg` are parsers/renderers. `svgpp` 1.x is a visitor-based
parser with heavy Boost.Spirit grammar. None provide a mutable in-memory
document. `svgpp2::dom` fills that gap.

## Ownership model
- `Element` inherits `std::enable_shared_from_this`.
- Children are `shared_ptr<Element>`; parent is `weak_ptr<Element>` (no cycles).
- Elements must be created via `Document::make(...)` or `make_shared<Element>`
  so `append()` can resolve `shared_from_this()`.

## Parsing strategy
- **XML**: a compact hand-written recursive-descent parser (~120 LOC) handles
  elements, attributes, comments, PIs, DOCTYPE and the standard entity set.
  Not a full XML engine — sufficient for SVG.
- **Path `d`**: hand-written parser that emits `PathCommand` records. Relative
  vs. absolute is preserved (`relative` flag). Leading relative `m` is
  normalized to absolute `M` per the SVG spec.

## Serialization
- `serialize(el, indent)` — `indent == -1` produces compact output,
  `indent >= 0` produces pretty output. `Document::to_string(bool pretty)`
  forwards to it.

## Deliberately out of scope (v0.1)
- CSS / `<style>` cascade
- `<use>` resolution
- gradient / filter evaluation
- rendering backends
