#include "openbl/ui/wizard_screen.hpp"

#include "openbl/ui/pad_text.hpp"
#include "openbl/ui/vgui.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace openbl::ui {

namespace {

using render::UiColor;
using render::UiRect;

const UiColor kText = UiColor::rgba8(236, 236, 236);

// "Interface/Pop_Ups/Pop_Up_1": a material under materials/, in any case.
std::string material(std::string path) {
    std::replace(path.begin(), path.end(), '\\', '/');
    std::transform(path.begin(), path.end(), path.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return path;
}

} // namespace

UiRect WizardScreen::rect(const game::Wizard::Rect& r) const {
    const float sx = ui_.width() / 1024.0f, sy = ui_.height() / 768.0f;
    return {std::floor(r.x * sx), std::floor(r.y * sy), std::round(r.w * sx), std::round(r.h * sy)};
}

void WizardScreen::draw(const game::Wizard& wizard) {
    const game::Wizard::Popup* p = wizard.current();
    if (!p) {
        return;
    }
    const float h = ui_.height();
    // The largest text that fits: up to a third over the original's 15.
    std::string text = pad_text(p->text);
    std::erase(text, '\r');
    int size = 15;
    const render::UiFont* body = nullptr;
    const auto lines_of = [&](std::string_view words, float width) {
        std::vector<std::string> lines;
        for (std::size_t at = 0; at <= words.size();) {
            const std::size_t end = std::min(words.find('\n', at), words.size());
            for (std::string& line : ui_.wrap(*body, words.substr(at, end - at), width)) {
                lines.push_back(std::move(line));
            }
            // A line break leaves a line empty, as in a sign's text (the
            // same RichText). Only Prelude I's pop-ups have any.
            if (end < words.size()) {
                lines.emplace_back();
            }
            at = end + 1;
        }
        return lines;
    };
    const UiRect words_at = rect(p->text_region);
    const float inset = 2 * std::round(10 * h / 720.0f);
    for (size = ui_.text_px(15, 1.0f) * 720 / static_cast<int>(h); size >= 15; --size) {
        body = ui_.face("Vamp_Dialog_Base", ui_.text_px(static_cast<float>(size)), 900);
        if (!body || size == 15) {
            break;
        }
        const float line = static_cast<float>(size) * h / 720.0f;
        bool fits = line * static_cast<float>(lines_of(text, words_at.w - inset).size()) + line * 0.4f <= words_at.h;
        for (const std::size_t i : wizard.shown_actions()) {
            const game::Wizard::Action& a = p->actions[i];
            const UiRect r = rect(a.region);
            if (a.check_box) {
                continue;
            }
            const std::size_t n = a.centred || !a.multi_line ? 1 : ui_.wrap(*body, a.text, r.w - inset / 2).size();
            fits = fits && line * static_cast<float>(n) + line * 0.3f <= r.h &&
                   (a.multi_line || ui_.text_width(*body, a.text) <= r.w - inset / 2);
        }
        if (fits) {
            break;
        }
    }
    size = std::max(size, 15);
    ui_.screen("wizard", static_cast<int>(std::hash<std::string>{}(p->text) & 0xffff));
    const render::UiFont* small = ui_.font("Copperplate");
    if (!wizard.background().empty()) {
        ui_.image(material(wizard.background()), rect(p->region));
    }
    if (body) {
        // The text from its region's corner, wrapped to its width.
        const UiRect& t = words_at;
        const float pitch = std::round(static_cast<float>(size) * h / 720.0f);
        float y = t.y + std::round(static_cast<float>(size - 1) * h / 720.0f);
        for (const std::string& line : lines_of(text, t.w - inset)) {
            ui_.text(*body, t.x + std::round(4 * h / 720.0f), y, line, kText);
            y += pitch;
        }
    }
    bool first = true;
    for (const std::size_t i : wizard.shown_actions()) {
        const game::Wizard::Action& a = p->actions[i];
        const UiRect r = rect(a.region);
        ui_.target(r, !a.check_box && std::exchange(first, false)); // An answer or button before a box to tick.
        if (a.check_box) {
            // A light box, ticked or not, and its label.
            const float s = std::round(14 * h / 720.0f);
            const UiRect box{r.x + std::round(4 * h / 720.0f), std::floor(r.y + (r.h - s) / 2), s, s};
            vgui::box(ui_, box, UiColor::rgba8(160, 166, 150));
            if (std::find(ticked_.begin(), ticked_.end(), i) != ticked_.end()) {
                ui_.fill({box.x + s / 4, box.y + s / 4, s / 2, s / 2}, UiColor{0, 0, 0, 1});
            }
            if (small) {
                ui_.text(*small, box.x + s + std::round(8 * h / 720.0f), box.y + s - 1, a.text, kText);
            }
            continue;
        }
        if (a.border) {
            // The button's art (its frame 43..212 of 256 across, 2..61 of 64 down).
            ui_.image("interface/pop_ups/pop_up_button", r);
        }
        if (!body) {
            continue;
        }
        if (a.centred) {
            const float w = ui_.text_width(*body, a.text);
            ui_.text(*body, std::round(r.x + (r.w - w) / 2), std::round(r.y + r.h / 2 + body->ascent() / 2), a.text, kText);
        } else {
            float y = r.y + std::round(static_cast<float>(size - 1) * h / 720.0f);
            for (const std::string& line : a.multi_line ? ui_.wrap(*body, a.text, r.w) : std::vector<std::string>{a.text}) {
                ui_.text(*body, r.x + std::round(4 * h / 720.0f), y, line, kText);
                y += std::round(static_cast<float>(size) * h / 720.0f);
            }
        }
    }
}

std::optional<std::size_t> WizardScreen::click(const game::Wizard& wizard, float x, float y) {
    const game::Wizard::Popup* p = wizard.current();
    if (!p) {
        return std::nullopt;
    }
    for (const std::size_t i : wizard.shown_actions()) {
        const game::Wizard::Action& a = p->actions[i];
        if (!vgui::inside(rect(a.region), x, y)) {
            continue;
        }
        if (a.check_box) {
            const auto it = std::find(ticked_.begin(), ticked_.end(), i);
            if (it == ticked_.end()) {
                ticked_.push_back(i);
            } else {
                ticked_.erase(it);
            }
            return std::nullopt;
        }
        return i;
    }
    return std::nullopt;
}

std::optional<std::size_t> WizardScreen::key(const game::Wizard& wizard, int number) const {
    const game::Wizard::Popup* p = wizard.current();
    if (!p) {
        return std::nullopt;
    }
    // The answer numbered so ("1. ..."), or the one its KeyLookup names.
    const std::string prefix = std::to_string(number) + ".";
    for (const std::size_t i : wizard.shown_actions()) {
        const game::Wizard::Action& a = p->actions[i];
        if (!a.check_box && (a.text.starts_with(prefix) || (a.key && *a.key == number - 1))) {
            return i;
        }
    }
    return std::nullopt;
}

} // namespace openbl::ui
