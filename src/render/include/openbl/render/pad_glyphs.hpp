#pragma once

// Pictures of a controller's buttons in the UI's text: characters no text of
// the game has (Windows-1252's control codes but for tab and line ends),
// which UiRenderer draws, measures and wraps like any other.

namespace openbl::render::pad {

inline constexpr char kA = 0x01, kB = 0x02, kX = 0x03, kY = 0x04, kL = 0x05, kR = 0x06, kZL = 0x07, kZR = 0x08;
inline constexpr char kUp = 0x0e, kRight = 0x0f, kDown = 0x10, kLeft = 0x11;
inline constexpr char kLeftStick = 0x12, kRightStick = 0x13, kPlus = 0x14, kMinus = 0x15;
inline constexpr char kUpDown = 0x16, kLeftRight = 0x17;
inline constexpr int kFirst = 0x01, kLast = 0x17;

inline constexpr bool is_glyph(unsigned char c) {
    return (c >= 0x01 && c <= 0x08) || (c >= 0x0e && c <= 0x17);
}

} // namespace openbl::render::pad
