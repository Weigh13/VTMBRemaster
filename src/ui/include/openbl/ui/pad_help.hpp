#pragma once

// What a controller's buttons do, told on the screen (OpenBL's).

#include "openbl/render/ui_renderer.hpp"

#include <string_view>

namespace openbl::ui {

// A line at the foot of the screen: pad_label's words ("{a} Raise  {b} Back").
void draw_pad_hint(render::UiRenderer& ui, std::string_view words);
// The whole layout for walking about, while L is held.
void draw_pad_controls(render::UiRenderer& ui);

} // namespace openbl::ui
