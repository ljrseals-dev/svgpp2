# Master PR Strategy: feat: svgpp 2.0 – modernize, integrate, innovate

This document captures the full blueprint that motivated the creation of this repository.

## 1. Core Modernization (The Foundation)

- **Toolchain Upgrade**: Drop the C++11 requirement. Modernize to C++17 or C++20 to leverage `std::optional`, `std::variant`, `std::string_view`, and concepts for cleaner, safer template code.
- **Dependency Overhaul**: Remove the heavy dependency on Boost.Spirit. Replace it with a modern, lightweight parsing library (or hand-written PEG) to drastically reduce compile times and memory usage.
- **Resolve Deprecation**: Fix the obsolete `libboost-system-dev` dependency for modern systems (Fedora, Debian, etc.).

## 2. “Brute Force” Innovation: Systematic Search & Integration

- Systematically review feature sets of **nanosvg** (simplicity, single-header, cubic Bézier output) and **plutosvg** (compact C rendering for OpenType fonts, minimal memory).
- **Key Innovation – Syntax for Editing**: Both nanosvg and plutosvg are primarily parsers/renderers, not editors. Introduce an in-memory Document Object Model (DOM) / AST that allows programmatic editing, modification, and serialization of SVG documents. This is a major capability gap in the lightweight SVG C++ space.
- **Feature Synthesis**: Adopt the single-header simplicity ethos of nanosvg for distribution while implementing plutosvg’s focus on minimal memory. Provide a modern C++ API that is far more ergonomic than the current template-heavy framework.

## 3. Deliverables

- **New `svgpp2::dom` Module**: Classes for `Document`, `Element`, `Attribute`, path command lists, with `load()`, `modify()`, and `save()`.
- **Modernized parser**: Refactored on C++17/20, zero external dependencies.
- **`svgpp2::render` Backend Interface** (future): Pluggable rendering so AGG / Skia / software / GPU backends can be swapped.
- **Documentation & Samples**: Tutorials that showcase the new editing capabilities.

## 4. Execution of the “Brute Genus” Search

1. Define the search space: spreadsheet of features (path parsing, gradients, filters, text, CSS, editing API) across svgpp, nanosvg, plutosvg, librsvg, and other modern alternatives.
2. Brute-force evaluation of implementation complexity vs. user value.
3. Prototype to prove faster compile times and lower memory usage than the 1.x baseline.

---

This repository is the concrete starting point for that master PR.
