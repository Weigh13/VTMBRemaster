#pragma once

// The character's blood powers on one page (OpenBL's, for a controller): a
// row for each discipline it has, its five levels in it, those it has not
// reached dark; what the level pointed at does and costs, in the game's own
// words (stats.txt's HelpText), and the hotkey it is on. A makes a power the
// one that is used; Y and then a button puts it on that hotkey.

#include "openbl/render/ui_renderer.hpp"
#include "openbl/sim/character.hpp"

#include <optional>
#include <string>
#include <vector>

namespace openbl::ui {

class PowersWindow {
public:
    explicit PowersWindow(render::UiRenderer& ui) : ui_(ui) {}

    void open(const sim::Character& character);
    void close();
    bool is_open() const { return open_; }

    // The pointer at (x, y), in the frame's pixels.
    void point(float x, float y);
    // The power pointed at made the one used; false: not one to use.
    bool choose(sim::Character& character);
    // Its hotkey asked for: the next button says which.
    void ask_hotkey(const sim::Character& character);
    bool asking() const { return open_ && asking_; }
    // The button given (a hotkey's slot, 0 to 7), or none after all.
    void give_hotkey(sim::Character& character, std::optional<int> slot);
    void draw(const sim::Character& character);

private:
    struct Row {
        std::string discipline, name, about;
        bool chosen_level = true; // Its power is picked; else it works at the character's level.
        std::vector<std::string> titles, texts;
    };
    render::UiRect panel() const;
    render::UiRect cell(std::size_t row, int level) const;
    bool usable(const sim::Character& c) const;
    // What a use of the level pointed at is kept as: 0 where none is picked.
    int kept_level() const;

    render::UiRenderer& ui_;
    bool open_ = false, asking_ = false;
    std::vector<Row> rows_;
    std::size_t row_ = 0;
    int level_ = 1;
    std::string said_; // What the last button did.
};

// What hotkey `slot` holds, in a few words ("Trance", ".38 Special"); empty: nothing.
std::string hotkey_words(const sim::Character& character, int slot);

} // namespace openbl::ui
