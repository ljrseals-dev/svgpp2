#pragma once
// Minimal PNG writer – pure C++17, zero external deps.
// Uses uncompressed deflate stored blocks (valid PNG, larger files).
// BSL-1.0 compatible; no libpng required.
//
// Hardened:
//   - CRC table is function-local static with C++11 magic-static init (thread-safe)
//   - dimension / pointer validation before encoding
//   - output size capped to avoid pathological allocations

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace svgpp2::render {

namespace png_detail {

inline void put32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    o.push_back(static_cast<std::uint8_t>((v >> 24) & 0xff));
    o.push_back(static_cast<std::uint8_t>((v >> 16) & 0xff));
    o.push_back(static_cast<std::uint8_t>((v >>  8) & 0xff));
    o.push_back(static_cast<std::uint8_t>( v        & 0xff));
}

// Thread-safe: C++11 guarantees concurrent initialization of function-local
// statics is performed exactly once.
inline std::uint32_t crc32(const std::uint8_t* data, std::size_t len) {
    // Function-local static array: initialized exactly once, thread-safe (C++11).
    static const auto table = []() {
        std::uint32_t t[256];
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
            t[i] = c;
        }
        return std::vector<std::uint32_t>(t, t + 256);
    }();

    std::uint32_t c = 0xffffffffu;
    for (std::size_t i = 0; i < len; ++i)
        c = table[(c ^ data[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

inline void chunk(std::vector<std::uint8_t>& o, const char type[4],
                  const std::vector<std::uint8_t>& data) {
    put32(o, static_cast<std::uint32_t>(data.size()));
    std::size_t type_pos = o.size();
    o.insert(o.end(), type, type + 4);
    o.insert(o.end(), data.begin(), data.end());
    std::uint32_t crc = crc32(o.data() + type_pos, 4 + data.size());
    put32(o, crc);
}

inline std::uint32_t adler32(const std::uint8_t* data, std::size_t len) {
    std::uint32_t a = 1, b = 0;
    for (std::size_t i = 0; i < len; ++i) {
        a = (a + data[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

} // namespace png_detail

// Encode RGBA8 buffer to PNG bytes (uncompressed deflate).
// Returns empty vector on invalid input or allocation failure.
inline std::vector<std::uint8_t>
encode_png_rgba(const std::uint8_t* rgba, int width, int height) {
    using namespace png_detail;
    std::vector<std::uint8_t> out;
    if (!rgba || width <= 0 || height <= 0) return out;
    // Hard cap consistent with SoftwareBackend defaults
    if (width > 8192 || height > 8192) return out;
    if (static_cast<std::size_t>(height) >
        (std::numeric_limits<std::size_t>::max)() / static_cast<std::size_t>(width))
        return out;
    const std::size_t pixels = static_cast<std::size_t>(width) *
                               static_cast<std::size_t>(height);
    if (pixels > 8192ull * 8192ull) return out;
    if (pixels > (std::numeric_limits<std::size_t>::max)() / 4) return out;

    try {
        static const std::uint8_t sig[] = {137,80,78,71,13,10,26,10};
        out.insert(out.end(), sig, sig + 8);

        std::vector<std::uint8_t> ihdr;
        put32(ihdr, static_cast<std::uint32_t>(width));
        put32(ihdr, static_cast<std::uint32_t>(height));
        ihdr.push_back(8);
        ihdr.push_back(6);
        ihdr.push_back(0);
        ihdr.push_back(0);
        ihdr.push_back(0);
        chunk(out, "IHDR", ihdr);

        std::vector<std::uint8_t> raw;
        raw.reserve(pixels * 4 + static_cast<std::size_t>(height));
        for (int y = 0; y < height; ++y) {
            raw.push_back(0);
            const std::uint8_t* row = rgba + static_cast<std::size_t>(y) * width * 4;
            raw.insert(raw.end(), row, row + width * 4);
        }

        std::vector<std::uint8_t> zbuf;
        zbuf.push_back(0x78);
        zbuf.push_back(0x01);

        std::size_t pos = 0;
        while (pos < raw.size()) {
            std::size_t chunk_len = std::min<std::size_t>(65535, raw.size() - pos);
            bool last = (pos + chunk_len >= raw.size());
            zbuf.push_back(last ? 0x01 : 0x00);
            zbuf.push_back(static_cast<std::uint8_t>(chunk_len & 0xff));
            zbuf.push_back(static_cast<std::uint8_t>((chunk_len >> 8) & 0xff));
            std::uint16_t nlen = static_cast<std::uint16_t>(~chunk_len);
            zbuf.push_back(static_cast<std::uint8_t>(nlen & 0xff));
            zbuf.push_back(static_cast<std::uint8_t>((nlen >> 8) & 0xff));
            zbuf.insert(zbuf.end(),
                        raw.begin() + static_cast<std::ptrdiff_t>(pos),
                        raw.begin() + static_cast<std::ptrdiff_t>(pos + chunk_len));
            pos += chunk_len;
        }
        put32(zbuf, adler32(raw.data(), raw.size()));
        chunk(out, "IDAT", zbuf);
        chunk(out, "IEND", {});
    } catch (...) {
        out.clear();
    }
    return out;
}

inline bool write_png_file(const std::string& path,
                           const std::uint8_t* rgba, int width, int height) {
    auto data = encode_png_rgba(rgba, width, height);
    if (data.empty()) return false;
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    std::fclose(f);
    return ok;
}

} // namespace svgpp2::render
