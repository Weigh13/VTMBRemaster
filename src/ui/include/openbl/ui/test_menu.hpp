#pragma once

// Help for playing through quickly and for testing (OpenBL's, asked for with
// OPENBL_TEST_MENU): switches for the game being played (no harm, unseen,
// through walls), things given to the character, and the city's parts to
// start a character of its own in.

#include "openbl/render/ui_renderer.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace openbl::ui {

class TestMenu {
public:
    explicit TestMenu(render::UiRenderer& ui) : ui_(ui) {}

    enum class Do { None, Harmless, Unseen, NoWalls, Heal, Experience, Weapons, Measure, Area, OwnGame, Back };
    struct Item {
        Do does = Do::None;
        std::string label;
        std::string map; // Area's.
        bool on = false; // A switch that is on.
    };
    // `in_game`: with a character to help; `in_area`: that one is a test area's.
    void open(bool in_game, bool in_area);
    void close() { open_ = false; }
    bool is_open() const { return open_; }
    // The switches as they are.
    void set(bool harmless, bool unseen, bool no_walls);
    // What the last choice did, told under the list.
    void say(std::string text) { said_ = std::move(text); }

    std::optional<Item> click(float x, float y) const;
    void point(float x, float y);
    void draw();

private:
    render::UiRect panel() const;
    render::UiRect rect(std::size_t column, std::size_t row) const;

    render::UiRenderer& ui_;
    bool open_ = false, in_area_ = false;
    std::array<std::vector<Item>, 2> columns_;
    std::optional<std::pair<std::size_t, std::size_t>> hovered_;
    std::string said_;
};

} // namespace openbl::ui
