#include "openbl/ui/test_menu.hpp"

#include "openbl/ui/vgui.hpp"

#include <cmath>

namespace openbl::ui {

namespace {

using render::UiColor;
using render::UiRect;

const UiColor kText = UiColor::rgba8(232, 221, 206);
const UiColor kHeading = UiColor::rgba8(200, 40, 40);

// In units of a screen 720 tall.
constexpr float kPanelW = 1000, kPanelH = 540, kPanelY = 70;
constexpr float kRowsY = 122, kRowH = 48, kColumnW = 472;

} // namespace

void TestMenu::open(bool in_game, bool in_area) {
    columns_ = {};
    if (in_game) {
        columns_[0] = {{Do::Harmless, "Nothing can hurt me", {}, false},
                       {Do::Unseen, "Nobody notices me", {}, false},
                       {Do::NoWalls, "Fly, and through walls", {}, false},
                       {Do::Heal, "Full health and blood", {}, false},
                       {Do::Experience, "10 experience points", {}, false},
                       {Do::Weapons, "Weapons, armour and ammo", {}, false},
                       {Do::Measure, "Graphics test (stand still, 90 s)", {}, false}};
    }
    columns_[1] = {{Do::Area, "Santa Monica", "sm_hub_1", false},
                   {Do::Area, "Santa Monica pier", "sm_pier_1", false},
                   {Do::Area, "Downtown", "la_hub_1", false},
                   {Do::Area, "Hollywood", "hw_hub_1", false},
                   {Do::Area, "Chinatown", "ch_hub_1", false}};
    if (in_area) {
        columns_[1].push_back({Do::OwnGame, "Back to my own game", {}, false});
    }
    columns_[1].push_back({Do::Back, "Close", {}, false});
    in_area_ = in_area;
    hovered_.reset();
    said_.clear();
    open_ = true;
}

void TestMenu::set(bool harmless, bool unseen, bool no_walls) {
    for (Item& i : columns_[0]) {
        i.on = (i.does == Do::Harmless && harmless) || (i.does == Do::Unseen && unseen) || (i.does == Do::NoWalls && no_walls);
    }
}

UiRect TestMenu::panel() const {
    const float s = ui_.height() / 720.0f;
    return {std::floor((ui_.width() - kPanelW * s) / 2), std::floor(kPanelY * s), std::round(kPanelW * s), std::round(kPanelH * s)};
}

UiRect TestMenu::rect(std::size_t column, std::size_t row) const {
    const float s = ui_.height() / 720.0f;
    const UiRect p = panel();
    return {std::floor(p.x + (24 + static_cast<float>(column) * (kColumnW + 8)) * s),
            std::floor(p.y + (kRowsY + static_cast<float>(row) * kRowH) * s), std::round(kColumnW * s), std::round((kRowH - 6) * s)};
}

std::optional<TestMenu::Item> TestMenu::click(float x, float y) const {
    for (std::size_t c = 0; c < columns_.size(); ++c) {
        for (std::size_t r = 0; r < columns_[c].size(); ++r) {
            if (vgui::inside(rect(c, r), x, y)) {
                return columns_[c][r];
            }
        }
    }
    return std::nullopt;
}

void TestMenu::point(float x, float y) {
    hovered_.reset();
    for (std::size_t c = 0; c < columns_.size(); ++c) {
        for (std::size_t r = 0; r < columns_[c].size(); ++r) {
            if (vgui::inside(rect(c, r), x, y)) {
                hovered_ = std::pair{c, r};
            }
        }
    }
}

void TestMenu::draw() {
    if (!open_) {
        return;
    }
    const float s = ui_.height() / 720.0f;
    const UiRect p = panel();
    const render::UiFont* head = ui_.face("Vamp_MainFont", ui_.text_px(28));
    const render::UiFont* font = ui_.face("Trebuchet_MS", ui_.text_px(20), 900);
    const render::UiFont* small = font;
    if (!head || !font) {
        return;
    }
    ui_.screen("test", static_cast<int>(columns_[0].size()));
    ui_.fill(p, UiColor{0, 0, 0, 0.9f});
    vgui::box(ui_, p);
    ui_.text(*head, p.x + 28 * s, p.y + 46 * s, "Cheats and areas", kHeading);
    if (!columns_[0].empty()) {
        ui_.text(*small, rect(0, 0).x + 4 * s, p.y + 100 * s, "For the game you are in", kText);
    } else {
        ui_.text(*small, rect(0, 0).x + 4 * s, p.y + 100 * s, "For the cheats, load your game", kText);
        ui_.text(*small, rect(0, 0).x + 4 * s, p.y + 130 * s, "first, then open this again.", kText);
    }
    ui_.text(*small, rect(1, 0).x + 4 * s, p.y + 100 * s, "Try an area with a new character", kText);
    for (std::size_t c = 0; c < columns_.size(); ++c) {
        for (std::size_t r = 0; r < columns_[c].size(); ++r) {
            const Item& i = columns_[c][r];
            const UiRect b = rect(c, r);
            const bool here = hovered_ && *hovered_ == std::pair{c, r};
            ui_.target(b);
            ui_.fill(b, i.on ? UiColor::rgba8(120, 20, 24) : UiColor::rgba8(44, 36, 32));
            vgui::box(ui_, b);
            const bool turns = i.does == Do::Harmless || i.does == Do::Unseen || i.does == Do::NoWalls;
            ui_.text(*font, std::round(b.x + 14 * s), std::round(b.y + b.h * 0.68f), i.label, here ? vgui::kBright : kText);
            if (turns) {
                const char* state = i.on ? "On" : "Off";
                ui_.text(*font, std::round(b.x + b.w - 14 * s - ui_.text_width(*font, state)), std::round(b.y + b.h * 0.68f), state,
                         here ? vgui::kBright : kText);
            }
        }
    }
    const std::string note = !said_.empty() ? said_
                             : in_area_     ? "You are in a test area. Your own game and its saves are untouched."
                                            : "An area ends the game you are in: save first. Its saves are kept apart from yours.";
    ui_.text(*small, p.x + 28 * s, p.y + p.h - 22 * s, note, kText);
}

} // namespace openbl::ui
