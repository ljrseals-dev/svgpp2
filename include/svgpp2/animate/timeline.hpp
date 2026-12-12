#pragma once
#include <cstdio>
#include <cctype>
// svgpp2 animation – minimal SMIL-inspired timeline for sprite / micro-UI use.
// Zero deps, header-only, C++17.
//
// Supports linear interpolation of numeric attributes over time with
// begin / dur / repeatCount.  Designed for icon sprites, loading indicators,
// and simple UI motion – not a full SMIL engine.

#include "svgpp2/dom/element.hpp"
#include "svgpp2/dom/element_inl.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace svgpp2::animate {

// ---- time helpers ----

using Time = double; // seconds

inline double parse_time(std::string_view s, double fallback = 0) {
    if (s.empty()) return fallback;
    // accepts "1s", "500ms", "2", "1.5s"
    double scale = 1.0;
    std::string buf(s);
    if (buf.size() >= 2 && buf.back() == 's') {
        if (buf.size() >= 3 && buf[buf.size()-2] == 'm') {
            scale = 0.001;
            buf.resize(buf.size() - 2);
        } else {
            buf.resize(buf.size() - 1);
        }
    }
    char* end = nullptr;
    double v = std::strtod(buf.c_str(), &end);
    if (end == buf.c_str()) return fallback;
    return v * scale;
}

// ---- keyframe / track ----

struct Keyframe {
    double t = 0;          // 0..1 normalized within one cycle
    double value = 0;
};

struct Track {
    dom::ElementPtr target;
    std::string attribute;           // e.g. "x", "opacity", "cx"
    std::vector<Keyframe> keys;      // sorted by t
    Time begin = 0;
    Time dur = 1;
    int  repeat = 1;                 // -1 = indefinite
    bool additive = false;           // if true, add to base value

    // Evaluate at absolute time `now` (seconds). Returns nullopt if inactive.
    std::optional<double> sample(Time now) const {
        if (keys.empty() || dur <= 0) return std::nullopt;
        if (now < begin) return std::nullopt;

        Time local = now - begin;
        int cycle = static_cast<int>(local / dur);
        if (repeat >= 0 && cycle >= repeat) {
            // freeze at last key after final repeat
            return keys.back().value;
        }
        double u = std::fmod(local, dur) / dur; // 0..1

        // find surrounding keys
        if (u <= keys.front().t) return keys.front().value;
        if (u >= keys.back().t)  return keys.back().value;

        for (std::size_t i = 1; i < keys.size(); ++i) {
            if (u <= keys[i].t) {
                double t0 = keys[i-1].t, t1 = keys[i].t;
                double v0 = keys[i-1].value, v1 = keys[i].value;
                double f = (t1 > t0) ? (u - t0) / (t1 - t0) : 0;
                return v0 + f * (v1 - v0);
            }
        }
        return keys.back().value;
    }
};

// ---- timeline ----

class Timeline {
public:
    Track& add(Track t) {
        tracks_.push_back(std::move(t));
        return tracks_.back();
    }

    // Convenience: animate a single attribute from `from` to `to`.
    Track& animate(dom::ElementPtr el, std::string attr,
                   double from, double to,
                   Time begin, Time dur, int repeat = 1) {
        Track t;
        t.target = std::move(el);
        t.attribute = std::move(attr);
        t.keys = {{0.0, from}, {1.0, to}};
        t.begin = begin;
        t.dur = dur;
        t.repeat = repeat;
        return add(std::move(t));
    }

    // Multi-value keyframes (values are evenly spaced in time).
    Track& animate_values(dom::ElementPtr el, std::string attr,
                          std::vector<double> values,
                          Time begin, Time dur, int repeat = 1) {
        Track t;
        t.target = std::move(el);
        t.attribute = std::move(attr);
        if (!values.empty()) {
            if (values.size() == 1) {
                t.keys.push_back({0.0, values[0]});
            } else {
                for (std::size_t i = 0; i < values.size(); ++i) {
                    double u = static_cast<double>(i) / (values.size() - 1);
                    t.keys.push_back({u, values[i]});
                }
            }
        }
        t.begin = begin;
        t.dur = dur;
        t.repeat = repeat;
        return add(std::move(t));
    }

    // Advance all tracks to `now` and write results into the DOM.
    // Returns true if any attribute was written (useful for dirty tracking).
    bool tick(Time now) {
        bool changed = false;
        for (auto& tr : tracks_) {
            if (!tr.target) continue;
            auto v = tr.sample(now);
            if (!v) continue;
            // format with reasonable precision
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.6g", *v);
            tr.target->set(tr.attribute, buf);
            changed = true;
        }
        return changed;
    }

    // Total duration until every finite track has finished (or 0 if any indefinite).
    Time duration() const {
        Time max_end = 0;
        for (const auto& tr : tracks_) {
            if (tr.repeat < 0) return 0; // indefinite
            Time end = tr.begin + tr.dur * std::max(1, tr.repeat);
            max_end = std::max(max_end, end);
        }
        return max_end;
    }

    const std::vector<Track>& tracks() const noexcept { return tracks_; }
    void clear() { tracks_.clear(); }

private:
    std::vector<Track> tracks_;
};

// ---- SMIL-lite loader ----
// Reads a subset of <animate> elements already present in the DOM and
// builds a Timeline.  Supported attributes:
//   attributeName, from, to, values, begin, dur, repeatCount
// (values = semicolon-separated numbers)

inline Timeline load_smil(const dom::ElementPtr& root) {
    Timeline tl;
    if (!root) return tl;

    root->accept([&](dom::Element& el) {
        if (el.tag() != "animate") return;

        auto target = el.parent();
        if (!target) return;

        auto name = el.get("attributeName");
        if (!name) return;

        Time begin = parse_time(el.get("begin").value_or("0"), 0);
        Time dur   = parse_time(el.get("dur").value_or("1s"), 1);
        int  rep   = 1;
        if (auto rc = el.get("repeatCount")) {
            if (*rc == "indefinite") rep = -1;
            else {
                char* end = nullptr;
                long n = std::strtol(rc->data(), &end, 10);
                if (end != rc->data()) rep = static_cast<int>(n);
            }
        }

        Track track;
        track.target = target;
        track.attribute = std::string(*name);
        track.begin = begin;
        track.dur = dur;
        track.repeat = rep;

        if (auto vals = el.get("values")) {
            // split on ';'
            std::string_view sv = *vals;
            std::vector<double> nums;
            std::size_t i = 0;
            while (i < sv.size()) {
                while (i < sv.size() && (sv[i] == ';' || std::isspace(static_cast<unsigned char>(sv[i])))) ++i;
                std::size_t start = i;
                while (i < sv.size() && sv[i] != ';') ++i;
                if (i > start) {
                    std::string piece(sv.substr(start, i - start));
                    char* end = nullptr;
                    double v = std::strtod(piece.c_str(), &end);
                    if (end != piece.c_str()) nums.push_back(v);
                }
            }
            if (!nums.empty()) {
                if (nums.size() == 1) {
                    track.keys.push_back({0.0, nums[0]});
                } else {
                    for (std::size_t k = 0; k < nums.size(); ++k) {
                        double u = static_cast<double>(k) / (nums.size() - 1);
                        track.keys.push_back({u, nums[k]});
                    }
                }
            }
        } else {
            double from = 0, to = 0;
            if (auto f = el.get("from")) {
                char* end = nullptr;
                from = std::strtod(f->data(), &end);
            }
            if (auto t = el.get("to")) {
                char* end = nullptr;
                to = std::strtod(t->data(), &end);
            }
            track.keys = {{0.0, from}, {1.0, to}};
        }

        if (!track.keys.empty())
            tl.add(std::move(track));
    });

    return tl;
}

} // namespace svgpp2::animate
