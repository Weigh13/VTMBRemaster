// The controller buttons' pictures (pad_glyphs.hpp), drawn here from lines
// and circles: a light ring or key on a dark face, OpenBL's own plain look.

#include "openbl/render/pad_glyphs.hpp"
#include "openbl/render/ui_renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace openbl::render {
namespace {

constexpr int kSize = 64;

struct Point {
    float x, y;
};
using Stroke = std::vector<Point>;

float to_segment(Point p, Point a, Point b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float l = dx * dx + dy * dy;
    const float t = l > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / l, 0.0f, 1.0f) : 0.0f;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// A letter's strokes in a box from (0, 0) to (1, 1), its top at 0.
std::vector<Stroke> letter(char c) {
    switch (c) {
    case 'A': return {{{0, 1}, {0.5f, 0}, {1, 1}}, {{0.2f, 0.66f}, {0.8f, 0.66f}}};
    case 'B':
        return {{{0.08f, 0}, {0.08f, 1}},
                {{0.08f, 0}, {0.6f, 0}, {0.82f, 0.1f}, {0.86f, 0.25f}, {0.78f, 0.4f}, {0.6f, 0.48f}, {0.08f, 0.48f}},
                {{0.6f, 0.48f}, {0.86f, 0.58f}, {0.94f, 0.74f}, {0.86f, 0.91f}, {0.62f, 1}, {0.08f, 1}}};
    case 'X': return {{{0.05f, 0}, {0.95f, 1}}, {{0.95f, 0}, {0.05f, 1}}};
    case 'Y': return {{{0.03f, 0}, {0.5f, 0.5f}, {0.97f, 0}}, {{0.5f, 0.5f}, {0.5f, 1}}};
    case 'L': return {{{0.12f, 0}, {0.12f, 1}, {0.9f, 1}}};
    case 'R':
        return {{{0.08f, 1}, {0.08f, 0}, {0.6f, 0}, {0.84f, 0.1f}, {0.9f, 0.28f}, {0.8f, 0.46f}, {0.6f, 0.54f}, {0.08f, 0.54f}},
                {{0.52f, 0.54f}, {0.94f, 1}}};
    case 'Z': return {{{0.05f, 0}, {0.95f, 0}, {0.05f, 1}, {0.95f, 1}}};
    case '+': return {{{0.5f, 0.05f}, {0.5f, 0.95f}}, {{0.05f, 0.5f}, {0.95f, 0.5f}}};
    case '-': return {{{0.05f, 0.5f}, {0.95f, 0.5f}}};
    default: return {};
    }
}

struct Canvas {
    int w, h;
    std::vector<std::uint8_t> rgba;
    Canvas(int width, int height) : w(width), h(height), rgba(static_cast<std::size_t>(width * height * 4), 0) {}
    // `shade` where `distance` (in pixels, negative inside) says, over what is there.
    template <typename Distance>
    void paint(Distance distance, float shade, float alpha = 1.0f) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const float cover = std::clamp(0.5f - distance(Point{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f}),
                                               0.0f, 1.0f) * alpha;
                if (cover <= 0) {
                    continue;
                }
                std::uint8_t* p = &rgba[static_cast<std::size_t>((y * w + x) * 4)];
                const float under = static_cast<float>(p[3]) / 255.0f, out = cover + under * (1 - cover);
                const float v = (shade * cover + static_cast<float>(p[0]) / 255.0f * under * (1 - cover)) / out;
                p[0] = p[1] = p[2] = static_cast<std::uint8_t>(std::lround(v * 255));
                p[3] = static_cast<std::uint8_t>(std::lround(out * 255));
            }
        }
    }
    void write(char c, float x, float y, float width, float height, float thick, float shade) {
        for (const Stroke& s : letter(c)) {
            paint([&](Point p) {
                float d = 1e9f;
                for (std::size_t i = 0; i + 1 < s.size(); ++i) {
                    d = std::min(d, to_segment(p, {x + s[i].x * width, y + s[i].y * height},
                                               {x + s[i + 1].x * width, y + s[i + 1].y * height}));
                }
                return d - thick / 2;
            }, shade);
        }
    }
};

auto circle(float cx, float cy, float r) {
    return [=](Point p) { return std::hypot(p.x - cx, p.y - cy) - r; };
}
auto rounded(float x0, float y0, float x1, float y1, float r) {
    return [=](Point p) {
        const float qx = std::abs(p.x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, qy = std::abs(p.y - (y0 + y1) / 2) - (y1 - y0) / 2 + r;
        return std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
    };
}

constexpr float kLight = 0.95f, kDark = 0.10f, kGrey = 0.45f;

Canvas picture(char glyph) {
    const float s = kSize;
    const auto face = [&](char c) {
        Canvas out(kSize, kSize);
        out.paint(circle(s / 2, s / 2, 30), kLight);
        out.paint(circle(s / 2, s / 2, 26), kDark);
        const bool sign = c == '+' || c == '-';
        out.write(c, sign ? 18.0f : 20.0f, sign ? 18.0f : 17.0f, sign ? 28.0f : 24.0f, sign ? 28.0f : 30.0f, 6.5f, kLight);
        return out;
    };
    const auto shoulder = [&](const char* name, bool trigger) {
        Canvas out(kSize * 3 / 2, kSize);
        const float w = static_cast<float>(out.w);
        out.paint(rounded(3, trigger ? 4.0f : 9.0f, w - 3, s - (trigger ? 4 : 9), trigger ? 20.0f : 13.0f), kLight);
        out.paint(rounded(7, trigger ? 8.0f : 13.0f, w - 7, s - (trigger ? 8 : 13), trigger ? 16.0f : 9.0f), kDark);
        if (name[1]) {
            out.write(name[0], 23, 19, 20, 26, 6, kLight);
            out.write(name[1], 53, 19, 20, 26, 6, kLight);
        } else {
            out.write(name[0], w / 2 - 11, 19, 22, 26, 6, kLight);
        }
        return out;
    };
    const auto cross = [&](bool up, bool right, bool down, bool left) {
        Canvas out(kSize, kSize);
        const auto both = [&](float in) {
            return [=](Point p) {
                return std::min(rounded(21 + in, 2 + in, 43 - in, 62 - in, 5)(p), rounded(2 + in, 21 + in, 62 - in, 43 - in, 5)(p));
            };
        };
        out.paint(both(0), 0.62f);
        out.paint(both(3), kDark);
        // The ways meant: their arms filled.
        const auto arm = [&](bool on, float x0, float y0, float x1, float y1) {
            if (on) {
                out.paint(rounded(x0, y0, x1, y1, 4), 1.0f);
            }
        };
        arm(up, 20, 1, 44, 23);
        arm(right, 41, 20, 63, 44);
        arm(down, 20, 41, 44, 63);
        arm(left, 1, 20, 23, 44);
        return out;
    };
    const auto stick = [&](char c) {
        Canvas out(kSize, kSize);
        out.paint(circle(s / 2, s / 2, 31), kLight);
        out.paint(circle(s / 2, s / 2, 28), kDark);
        out.paint(circle(s / 2, s / 2, 21), kGrey);
        out.paint(circle(s / 2, s / 2, 19), kDark);
        out.write(c, 23, 21, 18, 22, 5.5f, kLight);
        return out;
    };
    switch (glyph) {
    case pad::kA: return face('A');
    case pad::kB: return face('B');
    case pad::kX: return face('X');
    case pad::kY: return face('Y');
    case pad::kPlus: return face('+');
    case pad::kMinus: return face('-');
    case pad::kL: return shoulder("L", false);
    case pad::kR: return shoulder("R", false);
    case pad::kZL: return shoulder("ZL", true);
    case pad::kZR: return shoulder("ZR", true);
    case pad::kUp: return cross(true, false, false, false);
    case pad::kRight: return cross(false, true, false, false);
    case pad::kDown: return cross(false, false, true, false);
    case pad::kLeft: return cross(false, false, false, true);
    case pad::kUpDown: return cross(true, false, true, false);
    case pad::kLeftRight: return cross(false, true, false, true);
    case pad::kLeftStick: return stick('L');
    default: return stick('R');
    }
}

} // namespace

const rhi::Texture* UiRenderer::pad_glyph(unsigned char c) {
    auto& slot = pad_glyphs_[c];
    if (!slot) {
        const Canvas made = picture(static_cast<char>(c));
        // Its mips, each half the one above: text is smaller than it.
        std::vector<Canvas> levels{made};
        while (levels.back().h > 8) {
            const Canvas& from = levels.back();
            Canvas half(from.w / 2, from.h / 2);
            for (int y = 0; y < half.h; ++y) {
                for (int x = 0; x < half.w; ++x) {
                    float value = 0, alpha = 0;
                    for (const auto& [dx, dy] : {std::pair{0, 0}, {1, 0}, {0, 1}, {1, 1}}) {
                        const std::uint8_t* p = &from.rgba[static_cast<std::size_t>(((y * 2 + dy) * from.w + x * 2 + dx) * 4)];
                        value += static_cast<float>(p[0]) * static_cast<float>(p[3]);
                        alpha += static_cast<float>(p[3]);
                    }
                    std::uint8_t* p = &half.rgba[static_cast<std::size_t>((y * half.w + x) * 4)];
                    p[0] = p[1] = p[2] = static_cast<std::uint8_t>(alpha > 0 ? std::lround(value / alpha) : 0);
                    p[3] = static_cast<std::uint8_t>(std::lround(alpha / 4));
                }
            }
            levels.push_back(std::move(half));
        }
        std::vector<std::span<const std::byte>> mips;
        for (const Canvas& l : levels) {
            mips.push_back(std::as_bytes(std::span(l.rgba)));
        }
        slot = device_.create_texture({static_cast<std::uint32_t>(made.w), static_cast<std::uint32_t>(made.h),
                                       static_cast<std::uint32_t>(levels.size()), rhi::Format::RGBA8_UNorm},
                                      mips);
    }
    return slot.get();
}

} // namespace openbl::render
