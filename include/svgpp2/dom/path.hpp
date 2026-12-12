#pragma once
#include <string>
#include <vector>

namespace svgpp2::dom {

struct PathCommand {
    enum Kind {
        Move, Line, HLine, VLine,
        Cubic, SCubic, Quad, SQuad,
        Arc, Close
    };
    Kind kind = Move;
    bool relative = false;
    std::vector<double> params;

    static const char* kind_name(Kind k) noexcept;
};

inline const char* PathCommand::kind_name(Kind k) noexcept {
    switch (k) {
        case Move:   return "M";  case Line:  return "L";
        case HLine:  return "H";  case VLine: return "V";
        case Cubic:  return "C";  case SCubic:return "S";
        case Quad:   return "Q";  case SQuad: return "T";
        case Arc:    return "A";  case Close: return "Z";
    }
    return "?";
}

} // namespace svgpp2::dom
