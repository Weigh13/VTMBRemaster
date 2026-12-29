#pragma once

// A computer worked with a controller (OpenBL's). The menus and commands its
// screen lists are gone through with the D-pad, the one chosen in inverse
// video on the monitor itself, and A gives it. What must be typed (a
// password), or whoever would rather type, has a keyboard along the foot of
// the view, the monitor in sight over it. What was typed is the terminal's:
// going from the one to the other loses nothing.

#include "openbl/game/terminal.hpp"
#include "openbl/render/ui_renderer.hpp"

#include <map>
#include <string>
#include <vector>

namespace openbl::ui {

class TerminalPad {
public:
    // The buttons pressed this frame.
    struct Buttons {
        int dx = 0, dy = 0;        // The D-pad's way.
        bool a = false, b = false, x = false;
        bool space = false, enter = false;
    };
    // How much of the view's height the keyboard takes.
    static constexpr float kHeight = 0.31f;

    // Sits down to a computer: its first word, no keyboard.
    void reset();
    // A frame with `terminal` in use. Returns what was typed into it (a
    // keypad's keys make a sound).
    std::string update(game::Terminal& terminal, const Buttons& buttons);
    // The screen with the chosen word marked.
    void mark(game::TerminalDisplay& display) const;
    // Whether the keyboard is up.
    bool keyboard() const { return keyboard_; }
    // The keyboard, or the line of what the buttons do.
    void draw(render::UiRenderer& ui, const game::Terminal& terminal) const;

private:
    std::vector<game::Terminal::Choice> choices_;
    std::string list_;                       // Which choices these are.
    std::map<std::string, std::size_t> at_;  // Where each list was left.
    std::size_t chosen_ = 0;
    bool asked_ = false;                     // The keyboard asked for where there are words.
    bool keyboard_ = false;
    int row_ = 1, column_ = 0;
};

} // namespace openbl::ui
