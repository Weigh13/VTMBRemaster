#pragma once

// Moving over a screen with a controller's D-pad (OpenBL's): the focus goes
// from one of the screen's targets (render::UiRenderer::target) to the next
// that way, and the pointer with it, so that A clicks what is framed. A new
// screen starts on its first target; a stick lets go of the focus and moves
// the pointer freely.

#include "openbl/render/ui_renderer.hpp"

#include <optional>
#include <span>
#include <string>
#include <utility>

namespace openbl::ui {

class PadFocus {
public:
    struct Step {
        std::optional<std::pair<float, float>> pointer; // Where the pointer goes.
        int scroll = 0;                                 // Lines to turn the wheel instead: 1 up, -1 down.
    };
    // Each frame a screen shows the pointer: the screen as last drawn, the
    // D-pad's way (dx, dy: -1, 0 or 1), the pointer, and whether a stick or
    // a mouse moved it.
    Step update(const std::string& screen, std::span<const render::UiRenderer::Target> targets, int dx, int dy,
                std::pair<float, float> pointer, bool moved);
    void reset() { screen_.clear(); focus_.reset(); }
    const std::optional<render::UiRect>& focus() const { return focus_; }
    // The target `way` from `from`; -1: none.
    static int next(std::span<const render::UiRenderer::Target> targets, const render::UiRect& from, int dx, int dy);

private:
    std::string screen_;
    std::optional<render::UiRect> focus_;
};

} // namespace openbl::ui
