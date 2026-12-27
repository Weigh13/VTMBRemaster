#include "openbl/ui/pad_help.hpp"

#include "openbl/ui/pad_text.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace openbl::ui {
namespace {

using render::UiColor;

const UiColor kWords = UiColor::rgba8(226, 214, 190);
const UiColor kHeading = UiColor::rgba8(200, 40, 40);

constexpr std::pair<std::string_view, std::string_view> kAlone[] = {
    {"{zr}", "Attack"},          {"{r}", "Block / second fire"}, {"{zl}", "Use blood power"},
    {"{ud}", "Change blood power"}, {"{left}", "Melee weapons"}, {"{right}", "Guns"},
    {"{a}", "Use / talk"},       {"{b}", "Jump"},                {"{x}", "Feed"},
    {"{y}", "Reload; hold: holster"}, {"{ls}", "Click: sneak"},  {"{rs}", "Click: camera"},
    {"{minus}", "Sheet, journal, items"}, {"{plus}", "Menu"},
};
constexpr std::pair<std::string_view, std::string_view> kWithL[] = {
    {"{up}{right}{down}{left}", "Hotkeys 1 to 4"}, {"{x}{a}{b}{y}", "Hotkeys 5 to 8"},
    {"{zl}", "End all powers"},                    {"{zr}", "Last weapon"},
    {"{r}", "Armor"},                              {"{minus}", "Quick save"},
};

} // namespace

void draw_pad_hint(render::UiRenderer& ui, std::string_view words) {
    const render::UiFont* font = ui.face("Trebuchet_MS", ui.text_px(20), 900);
    if (!font || words.empty()) {
        return;
    }
    const float s = ui.height() / 720.0f;
    const std::string text = pad_label(words);
    const float w = ui.text_width(*font, text);
    const float x = std::round((ui.width() - w) / 2), y = ui.height() - 9 * s;
    ui.fill({x - 12 * s, y - 20 * s, w + 24 * s, 28 * s}, UiColor{0, 0, 0, 0.72f});
    ui.text(*font, x, y, text, kWords);
}

void draw_pad_controls(render::UiRenderer& ui) {
    const render::UiFont* font = ui.face("Trebuchet_MS", ui.text_px(20), 900);
    const render::UiFont* head = ui.face("Vamp_MainFont", ui.text_px(26));
    if (!font || !head) {
        return;
    }
    const float s = ui.height() / 720.0f;
    const float w = 860 * s, h = 560 * s;
    const float x = std::round((ui.width() - w) / 2), y = std::round((ui.height() - h) / 2);
    ui.fill({x, y, w, h}, UiColor{0, 0, 0, 0.82f});
    ui.text(*head, x + 30 * s, y + 42 * s, "Controls", kHeading);
    ui.text(*head, x + 470 * s, y + 42 * s, "With " + pad_label("{l}") + " held", kHeading);
    const auto list = [&](const auto& rows, float left, float words) {
        float line = y + 82 * s;
        for (const auto& [button, does] : rows) {
            ui.text(*font, left, line, pad_label(button), kWords);
            ui.text(*font, left + words, line, does, kWords);
            line += 33 * s;
        }
    };
    list(kAlone, x + 30 * s, 60 * s);
    list(kWithL, x + 470 * s, 130 * s);
}

} // namespace openbl::ui
