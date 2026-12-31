#include "openbl/ui/main_menu.hpp"

#include <algorithm>
#include <cmath>

namespace openbl::ui {

namespace {

// client.dll's names for the buttons, in Button's order (the label is
// "VMainMenu_<name>" in the localization).
constexpr const char* kNames[] = {"BTN_NEWGAME", "BTN_LOADGAME", "BTN_RELOAD",   "BTN_SAVEGAME",
                                  "BTN_OPTIONS", "BTN_MULTIPLAYER", "BTN_MANUAL", "BTN_TUTORIAL",
                                  "BTN_VIEWINTRO", "BTN_MAINMENU", "BTN_QUIT",   "BTN_CONTINUE", "BTN_MODS",
                                  "BTN_TEST"};
// The English fallbacks client.dll keeps beside them.
constexpr const char* kFallbacks[] = {"New Game",   "Load Game",   "Reload",       "Save Game",
                                      "Options",    "Multiplayer", "Online Manual", "Play Tutorial",
                                      "View Intro", "Main Menu",   "Quit",         "Continue",
                                      "Mods",       "Cheats and Areas"};

// The buttons' text: dark red, three quarters opaque (CVMainMenu's 168 0 0 192).
const render::UiColor kText = render::UiColor::rgba8(168, 0, 0, 192);

// Large as it is: the original's size, whatever the text's scale.
const render::UiFont* menu_font(render::UiRenderer& ui) {
    const float scale = ui.text_scale();
    ui.set_text_scale(1.0f);
    const render::UiFont* font = ui.font("MainMenu");
    ui.set_text_scale(scale);
    return font;
}

} // namespace

std::vector<MainMenu::Button> MainMenu::buttons(Mode mode, bool mods, bool test) {
    using B = Button;
    if (test && mode != Mode::Dead) { // Before the last (Quit, Main Menu).
        std::vector<B> out = buttons(mode, mods);
        out.insert(out.end() - 1, B::Test);
        return out;
    }
    switch (mode) {
    case Mode::Start:
        return mods ? std::vector<B>{B::NewGame, B::LoadGame, B::Mods, B::Options, B::Quit}
                    : std::vector<B>{B::NewGame, B::LoadGame, B::Options, B::Quit};
    case Mode::InGame:
        return {B::Continue, B::Reload, B::LoadGame, B::SaveGame, B::Options, B::MainMenu};
    case Mode::NoSave:
        return {B::Continue, B::Reload, B::LoadGame, B::Options, B::MainMenu};
    case Mode::Dead:
        return {B::Reload, B::LoadGame, B::MainMenu};
    }
    return {};
}

std::string MainMenu::label(Button button) const {
    const auto i = static_cast<std::size_t>(button);
    std::string text = kFallbacks[i];
    if (const auto it = strings_.tokens.find(std::string("VMainMenu_") + kNames[i]); it != strings_.tokens.end()) {
        text = it->second;
    }
    // "&New Game": the ampersand marks a shortcut letter, not drawn.
    std::erase(text, '&');
    return text;
}

std::vector<MainMenu::Placed> MainMenu::layout() const {
    // CVMainMenu works in 1024x768 units scaled to the screen's height (a 4:3
    // screen as tall as this one): the title 636x256 at y 35, centred; under
    // it the buttons, each as wide as the widest label plus 20 and as tall as
    // the tallest plus 4, 2 apart, the labels centred 10 left of the middle.
    const float s = ui_.height() / 768.0f;
    const render::UiFont* font = menu_font(ui_);
    std::vector<Placed> out;
    float widest = 0, tallest = font ? font->ascent() + font->descent() : 0;
    for (const Button b : buttons(mode_, mods_, test_)) {
        Placed p{b, label(b), {}, {}};
        widest = std::max(widest, font ? ui_.text_width(*font, p.label) : 0.0f);
        out.push_back(std::move(p));
    }
    const float title_y = std::floor(35 * s), title_h = std::floor(256 * s);
    const float w = std::floor(widest + 20 * s), h = std::floor(tallest + 4 * s), pitch = std::floor(h + 2 * s);
    const float x = std::floor(ui_.width() / 2 - w / 2);
    float y = title_y + title_h + 2;
    for (Placed& p : out) {
        p.rect = {x, y, w, h};
        const float tw = font ? ui_.text_width(*font, p.label) : 0.0f;
        p.label_rect = {x + std::floor((widest - tw) / 2), y + std::floor((h - tallest) / 2), tw, tallest};
        y += pitch;
    }
    return out;
}

std::optional<MainMenu::Button> MainMenu::at(float x, float y) const {
    for (const Placed& p : layout()) {
        if (x >= p.rect.x && x < p.rect.x + p.rect.w && y >= p.rect.y && y < p.rect.y + p.rect.h) {
            return p.button;
        }
    }
    return std::nullopt;
}

std::optional<MainMenu::Button> MainMenu::point(float x, float y) {
    hovered_ = at(x, y);
    return hovered_;
}

std::optional<render::UiRect> MainMenu::hovered_label() const {
    if (hovered_) {
        for (const Placed& p : layout()) {
            if (p.button == *hovered_) {
                return p.label_rect;
            }
        }
    }
    return std::nullopt;
}

void MainMenu::draw(bool buttons) {
    const float s = ui_.height() / 768.0f;
    const float tw = std::floor(636 * s), th = std::floor(256 * s);
    ui_.image("interface/mainmenu/vtm_title", {std::floor(ui_.width() / 2 - tw / 2), std::floor(35 * s), tw, th});
    const render::UiFont* font = menu_font(ui_);
    if (!font || !buttons) {
        return;
    }
    // Each label in a black outline one pixel wide (footage of the original;
    // the font's pages are white, so it is drawn around the text).
    const float o = std::max(1.0f, std::round(s));
    ui_.screen("menu", static_cast<int>(mode_));
    for (const Placed& p : layout()) {
        ui_.target(p.rect, saves_ && mode_ == Mode::Start && p.button == Button::LoadGame);
        const float x = p.label_rect.x, y = p.label_rect.y + font->ascent();
        for (const auto [dx, dy] : {std::pair{-o, -o}, {0.0f, -o}, {o, -o}, {-o, 0.0f}, {o, 0.0f}, {-o, o}, {0.0f, o}, {o, o}}) {
            ui_.text(*font, x + dx, y + dy, p.label, render::UiColor{0, 0, 0, 1});
        }
        ui_.text(*font, x, y, p.label, kText);
    }
}

} // namespace openbl::ui
