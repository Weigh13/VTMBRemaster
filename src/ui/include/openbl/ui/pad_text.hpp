#pragma once

// The game's words for its keys and mouse, said of a controller (OpenBL's,
// for the Switch): "Left-click to continue" becomes "Press (A) to continue",
// the buttons as render::pad glyphs the UI draws as pictures. The words are
// those of the shipped signs, pop-ups and descriptions; anything else is
// left as it is.

#include <cstddef>
#include <string>
#include <string_view>

namespace openbl::ui {

// Whether the texts are said of a controller: on the Switch, or with
// OPENBL_PAD=1.
bool pad_in_use();
// `text` so, if they are.
std::string pad_text(std::string_view text);
// The same with the buttons in plain letters ("(X)"), for a computer's screen.
std::string pad_text_plain(std::string_view text);
// What the two do, whether or not a controller is in use.
std::string pad_words(std::string_view text, bool plain);
// "{a} Use  {ud} Power": the buttons named in it as their glyphs.
std::string pad_label(std::string_view words);
// What a conversation's reply `n` (from 0) is picked with: the D-pad's four
// ways from the top clockwise, then the same with L held; empty past those.
std::string reply_glyphs(std::size_t n);
// What hotkey `slot` (from 0) is, with L held: the D-pad's four ways, then
// X, A, B and Y; empty past those.
std::string hotkey_glyphs(std::size_t slot);

} // namespace openbl::ui
