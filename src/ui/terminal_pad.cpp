#include "openbl/ui/terminal_pad.hpp"

#include "openbl/ui/pad_help.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>

namespace openbl::ui {
namespace {

constexpr std::string_view kKeys[] = {"1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm.-_"};
constexpr int kRows = static_cast<int>(std::size(kKeys)), kColumns = 10;

int wrapped(int v, int n) { return (v % n + n) % n; }

} // namespace

void TerminalPad::reset() {
    *this = {};
}

std::string TerminalPad::update(game::Terminal& terminal, const Buttons& buttons) {
    choices_ = terminal.choices();
    std::string list;
    for (const game::Terminal::Choice& c : choices_) {
        list += c.shown + "\n";
    }
    if (list != list_) {
        list_ = list;
        const auto left = at_.find(list_);
        chosen_ = left == at_.end() ? 0 : left->second;
        asked_ = false;
    }
    chosen_ = choices_.empty() ? 0 : std::min(chosen_, choices_.size() - 1);
    keyboard_ = asked_ || choices_.empty();
    if (terminal.hacking() || terminal.closed()) {
        return {};
    }
    if (!keyboard_) {
        if (const int way = buttons.dy != 0 ? buttons.dy : buttons.dx; way != 0) {
            chosen_ = static_cast<std::size_t>(wrapped(static_cast<int>(chosen_) + way, static_cast<int>(choices_.size())));
        }
        at_[list_] = chosen_;
        if (buttons.a) {
            const game::Terminal::Choice choice = choices_[chosen_];
            if (choice.enter) {
                terminal.clear_typed(); // Half a word typed before is not part of this one.
            }
            terminal.type(choice.type);
            if (choice.enter) {
                terminal.enter();
            }
        } else if (buttons.x) {
            asked_ = keyboard_ = true;
        } else if (buttons.b) {
            terminal.escape();
        }
        return {};
    }
    row_ = wrapped(row_ + buttons.dy, kRows);
    column_ = wrapped(column_ + buttons.dx, kColumns);
    std::string typed;
    if (buttons.a) {
        typed = std::string(1, kKeys[row_][static_cast<std::size_t>(column_)]);
    } else if (buttons.space) {
        typed = " ";
    }
    if (!typed.empty()) {
        terminal.type(typed);
    } else if (buttons.enter) {
        terminal.enter();
    } else if (buttons.x) {
        if (terminal.asks_password()) {
            terminal.ctrl_c();
        } else if (!choices_.empty()) {
            asked_ = keyboard_ = false;
        }
    } else if (buttons.b) {
        if (!terminal.typed().empty()) {
            terminal.backspace();
        } else if (!choices_.empty()) {
            asked_ = keyboard_ = false;
        } else {
            terminal.escape();
        }
    }
    return typed;
}

void TerminalPad::mark(game::TerminalDisplay& display) const {
    if (keyboard_ || chosen_ >= choices_.size()) {
        return;
    }
    const game::Terminal::Choice& choice = choices_[chosen_];
    const std::vector<std::string> lines = display.lines();
    // From the foot up: a menu's name can stand in the screen's head too.
    for (std::size_t y = lines.size(); y-- > 0;) {
        const std::string& line = lines[y];
        const std::size_t first = line.find_first_not_of(' ');
        if (first == std::string::npos) {
            continue;
        }
        if (choice.row) {
            // A row that is these words, or starts with them (an email's
            // number, before its subject; words wrapped onto the next row).
            const std::string_view words = std::string_view(line).substr(first);
            if (words == choice.shown || (choice.starts && words.starts_with(choice.shown))) {
                display.mark(static_cast<int>(first), static_cast<int>(y), static_cast<int>(words.size()));
                return;
            }
        } else if (const std::size_t at = line.find(choice.shown); at != std::string::npos) {
            display.mark(static_cast<int>(at), static_cast<int>(y), static_cast<int>(choice.shown.size()));
            return;
        }
    }
}

void TerminalPad::draw(render::UiRenderer& ui, const game::Terminal& terminal) const {
    if (terminal.hacking()) {
        return;
    }
    if (!keyboard_) {
        draw_pad_hint(ui, "{ud} Choose     {a} Enter     {x} Keyboard     {b} Leave");
        return;
    }
    const float s = ui.height() / 720.0f;
    const float key_w = 62 * s, key_h = 42 * s, gap = 4 * s;
    const float wide = kColumns * (key_w + gap) - gap;
    const float x0 = std::round((ui.width() - wide) / 2);
    const float y0 = std::round(ui.height() - 34 * s - kRows * (key_h + gap));
    using render::UiColor;
    ui.fill({x0 - 12 * s, y0 - 8 * s, wide + 24 * s, ui.height() - y0 + 8 * s}, UiColor{0, 0, 0, 0.8f});
    const render::UiFont* font = ui.face("Trebuchet_MS", ui.text_px(22), 900);
    if (font) {
        for (int r = 0; r < kRows; ++r) {
            for (int c = 0; c < kColumns; ++c) {
                const bool on = r == row_ && c == column_;
                const float x = std::round(x0 + static_cast<float>(c) * (key_w + gap));
                const float y = std::round(y0 + static_cast<float>(r) * (key_h + gap));
                ui.fill({x, y, key_w, key_h}, on ? UiColor::rgba8(200, 40, 40) : UiColor::rgba8(44, 40, 38));
                const std::string glyph(1, kKeys[r][static_cast<std::size_t>(c)]);
                ui.text(*font, std::round(x + (key_w - ui.text_width(*font, glyph)) / 2), std::round(y + key_h * 0.70f), glyph,
                        on ? UiColor::rgba8(255, 255, 255) : UiColor::rgba8(226, 214, 190));
            }
        }
    }
    const bool erase = !terminal.typed().empty();
    std::string line = "{a} Type    {r} Space    {y} Enter    ";
    line += terminal.asks_password() ? "{x} Hack    " : choices_.empty() ? "" : "{x} Words    ";
    line += erase ? "{b} Erase" : choices_.empty() ? "{b} Leave" : "{b} Words";
    draw_pad_hint(ui, line);
}

} // namespace openbl::ui
