#include "openbl/ui/pad_focus.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace openbl::ui {
namespace {

using render::UiRect;

std::pair<float, float> middle(const UiRect& r) { return {r.x + r.w / 2, r.y + r.h / 2}; }

bool same(const UiRect& a, const UiRect& b) {
    return std::abs(a.x - b.x) < 2 && std::abs(a.y - b.y) < 2 && std::abs(a.w - b.w) < 2 && std::abs(a.h - b.h) < 2;
}

} // namespace

int PadFocus::next(std::span<const render::UiRenderer::Target> targets, const UiRect& from, int dx, int dy) {
    const auto [fx, fy] = middle(from);
    int best = -1;
    float least = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const UiRect& r = targets[i].rect;
        if (same(r, from)) {
            continue;
        }
        const auto [x, y] = middle(r);
        const float along = dx ? (x - fx) * static_cast<float>(dx) : (y - fy) * static_cast<float>(dy);
        if (along < 2) {
            continue;
        }
        // Beside each other they are in line; else by the gap between them.
        const float gap = dx ? std::max({0.0f, r.y - (from.y + from.h), from.y - (r.y + r.h)})
                             : std::max({0.0f, r.x - (from.x + from.w), from.x - (r.x + r.w)});
        const float off = dx ? std::abs(y - fy) : std::abs(x - fx);
        const float reach = dx ? std::max(0.0f, dx > 0 ? r.x - (from.x + from.w) : from.x - (r.x + r.w))
                               : std::max(0.0f, dy > 0 ? r.y - (from.y + from.h) : from.y - (r.y + r.h));
        // Sideways only to what is about level: off a list's row, not to a button far below it.
        if (dx && gap > 2.0f * std::max(from.h, r.h) + reach) {
            continue;
        }
        const float cost = reach + 0.2f * along + 3.0f * gap + 0.15f * off;
        if (cost < least) {
            least = cost;
            best = static_cast<int>(i);
        }
    }
    return best;
}

PadFocus::Step PadFocus::update(const std::string& screen, std::span<const render::UiRenderer::Target> targets, int dx,
                                int dy, std::pair<float, float> pointer, bool moved) {
    Step step;
    if (targets.empty()) {
        focus_.reset();
        step.scroll = -dy;
        return step;
    }
    if (screen != screen_) {
        screen_ = screen;
        const auto first = std::find_if(targets.begin(), targets.end(), [](const auto& t) { return t.first; });
        focus_ = (first != targets.end() ? *first : targets.front()).rect;
        step.pointer = middle(*focus_);
        return step;
    }
    if (moved) {
        focus_.reset();
        return step;
    }
    if (focus_ && std::none_of(targets.begin(), targets.end(), [&](const auto& t) { return same(t.rect, *focus_); })) {
        // It went (a list grew shorter, a button changed): the nearest one now.
        const auto [fx, fy] = middle(*focus_);
        const auto nearest = std::min_element(targets.begin(), targets.end(), [&](const auto& a, const auto& b) {
            const auto [ax, ay] = middle(a.rect);
            const auto [bx, by] = middle(b.rect);
            return std::hypot(ax - fx, ay - fy) < std::hypot(bx - fx, by - fy);
        });
        focus_ = nearest->rect;
        step.pointer = middle(*focus_);
    }
    if (dx == 0 && dy == 0) {
        return step;
    }
    const UiRect from = focus_ ? *focus_ : UiRect{pointer.first, pointer.second, 0, 0};
    if (const int i = next(targets, from, dx, dy); i >= 0) {
        focus_ = targets[static_cast<std::size_t>(i)].rect;
        step.pointer = middle(*focus_);
    } else {
        step.scroll = -dy; // Nothing further that way: what scrolls does.
    }
    return step;
}

} // namespace openbl::ui
