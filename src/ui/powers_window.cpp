#include "openbl/ui/powers_window.hpp"

#include "openbl/formats/vdata.hpp"
#include "openbl/ui/pad_text.hpp"
#include "openbl/ui/vgui.hpp"

#include <algorithm>
#include <cmath>

namespace openbl::ui {

namespace {

using render::UiColor;
using render::UiRect;
using HotkeyType = sim::Character::HotkeyType;

const UiColor kText = UiColor::rgba8(232, 221, 206);
const UiColor kHeading = UiColor::rgba8(200, 40, 40);
const UiColor kFaint = UiColor::rgba8(130, 120, 110);

// In units of a screen 720 tall.
constexpr float kPanelW = 1080, kPanelH = 590, kPanelY = 48;
constexpr float kRowsY = 78, kRowH = 58, kCellsX = 206, kCellW = 58, kCellH = 44, kDetailX = 536;

// Stats.txt has "Level1" where a level has no words of its own.
bool words(const std::string& text) { return text.find(' ') != std::string::npos; }

} // namespace

std::string hotkey_words(const sim::Character& c, int slot) {
    const sim::Character::Hotkey& h = c.hotkeys[static_cast<std::size_t>(slot)];
    switch (h.type) {
    case HotkeyType::Discipline: {
        if (h.name.empty()) {
            return {};
        }
        const formats::StatDef* d = c.rules().stat(h.name);
        const std::string discipline = d && !d->name.empty() ? d->name : h.name;
        return h.level > 0 ? c.power_name(h.name, h.level) : discipline;
    }
    case HotkeyType::Melee:
    case HotkeyType::Ranged: {
        const auto it = c.rules().item_defs.find(h.name);
        return it == c.rules().item_defs.end() || it->second.print_name.empty() ? h.name : it->second.print_name;
    }
    case HotkeyType::Bloodpack: return "Bloodpack";
    case HotkeyType::BlueBloodpack: return "Blue Bloodpack";
    case HotkeyType::ElderVitae: return "Elder Bloodpack";
    case HotkeyType::None: break;
    }
    return {};
}

void PowersWindow::open(const sim::Character& c) {
    rows_.clear();
    for (const formats::StatCategory& category : c.rules().stats) {
        if (!formats::iequals(category.key, "Disciplines")) {
            continue;
        }
        for (const formats::StatDef& d : category.stats) {
            if (d.disabled || c.current(d.internal_name) < 0) {
                continue;
            }
            rows_.push_back({d.internal_name, d.name.empty() ? d.internal_name : d.name, d.help_text,
                             formats::vdata_field(d.fields, "Is_Passive") != "1", d.level_help, d.level_text});
        }
    }
    // On the power in use.
    row_ = 0;
    level_ = 1;
    if (const auto shown = c.shown_discipline()) {
        for (std::size_t i = 0; i < rows_.size(); ++i) {
            if (formats::iequals(rows_[i].discipline, shown->discipline)) {
                row_ = i;
                level_ = std::clamp(shown->level, 1, 5);
            }
        }
    }
    said_.clear();
    asking_ = false;
    open_ = true;
}

void PowersWindow::close() {
    open_ = asking_ = false;
}

UiRect PowersWindow::panel() const {
    const float s = ui_.height() / 720.0f;
    return {std::floor((ui_.width() - kPanelW * s) / 2), std::floor(kPanelY * s), std::round(kPanelW * s), std::round(kPanelH * s)};
}

UiRect PowersWindow::cell(std::size_t row, int level) const {
    const float s = ui_.height() / 720.0f;
    const UiRect p = panel();
    // More disciplines than there is height for (a mod's): closer.
    const float h = std::min(kRowH, (kPanelH - kRowsY - 20) / static_cast<float>(std::max<std::size_t>(rows_.size(), 1)));
    return {std::floor(p.x + (kCellsX + kCellW * static_cast<float>(level - 1)) * s),
            std::floor(p.y + (kRowsY + h * static_cast<float>(row)) * s), std::round((kCellW - 6) * s),
            std::round(std::min(kCellH, h - 4) * s)};
}

void PowersWindow::point(float x, float y) {
    for (std::size_t r = 0; r < rows_.size(); ++r) {
        for (int level = 1; level <= 5; ++level) {
            if (vgui::inside(cell(r, level), x, y) && (r != row_ || level != level_)) {
                row_ = r;
                level_ = level;
                said_.clear();
            }
        }
    }
}

bool PowersWindow::usable(const sim::Character& c) const {
    return row_ < rows_.size() && level_ <= c.current(rows_[row_].discipline);
}

int PowersWindow::kept_level() const {
    return rows_[row_].chosen_level ? level_ : 0;
}

bool PowersWindow::choose(sim::Character& c) {
    if (!usable(c)) {
        said_ = "You do not have this one yet. Powers are raised on the character sheet.";
        return false;
    }
    c.selected_discipline = rows_[row_].discipline;
    c.selected_level = kept_level();
    said_ = pad_label("Ready: {zl} uses it.");
    return true;
}

void PowersWindow::ask_hotkey(const sim::Character& c) {
    if (!usable(c)) {
        said_ = "You do not have this one yet. Powers are raised on the character sheet.";
        return;
    }
    asking_ = true;
}

void PowersWindow::give_hotkey(sim::Character& c, std::optional<int> slot) {
    asking_ = false;
    if (!slot || !usable(c) || *slot < 0 || *slot > 7) {
        said_.clear();
        return;
    }
    c.hotkeys[static_cast<std::size_t>(*slot)] = {HotkeyType::Discipline, rows_[row_].discipline, kept_level()};
    said_ = pad_label("In play: hold {l} and press ") + hotkey_glyphs(static_cast<std::size_t>(*slot)) + pad_label(", then {zl} uses it.");
}

void PowersWindow::draw(const sim::Character& c) {
    if (!open_) {
        return;
    }
    const float s = ui_.height() / 720.0f;
    const UiRect p = panel();
    const render::UiFont* head = ui_.face("Vamp_MainFont", ui_.text_px(28));
    const render::UiFont* font = ui_.face("Trebuchet_MS", ui_.text_px(20), 900);
    if (!head || !font) {
        return;
    }
    ui_.screen("powers");
    ui_.fill(p, UiColor{0, 0, 0, 0.88f});
    vgui::box(ui_, p);
    ui_.text(*head, p.x + 28 * s, p.y + 46 * s, "Blood powers", kHeading);
    const auto shown = c.shown_discipline();
    for (std::size_t r = 0; r < rows_.size(); ++r) {
        const Row& row = rows_[r];
        const int has = c.current(row.discipline);
        const UiRect first = cell(r, 1);
        ui_.text(*font, p.x + 28 * s, std::round(first.y + first.h * 0.68f), row.name, has > 0 ? kText : kFaint);
        for (int level = 1; level <= 5; ++level) {
            const UiRect b = cell(r, level);
            const bool mine = level <= has, on = r == row_ && level == level_;
            const bool used = shown && mine && formats::iequals(shown->discipline, row.discipline) && shown->level == level;
            ui_.target(b);
            ui_.fill(b, used ? UiColor::rgba8(120, 20, 24) : mine ? UiColor::rgba8(58, 46, 40) : UiColor::rgba8(20, 18, 18));
            vgui::box(ui_, b);
            // Its hotkey's button, else its level.
            std::string label = std::to_string(level);
            for (int k = 0; k < 8 && mine; ++k) {
                const sim::Character::Hotkey& h = c.hotkeys[static_cast<std::size_t>(k)];
                if (h.type == HotkeyType::Discipline && formats::iequals(h.name, row.discipline) &&
                    (row.chosen_level ? h.level == level : level == has)) {
                    label += " " + hotkey_glyphs(static_cast<std::size_t>(k));
                    break;
                }
            }
            ui_.text(*font, std::round(b.x + (b.w - ui_.text_width(*font, label)) / 2), std::round(b.y + b.h * 0.68f), label,
                     mine ? on ? vgui::kBright : kText : kFaint);
        }
    }
    if (row_ >= rows_.size()) {
        return;
    }
    // What the one pointed at is and does.
    const Row& row = rows_[row_];
    const float x = p.x + kDetailX * s, wide = p.x + p.w - 28 * s - x;
    const float step = std::round((font->ascent() + font->descent()) * 1.08f);
    float y = p.y + 46 * s;
    const auto paragraph = [&](const std::string& text, UiColor color) {
        for (const std::string& line : ui_.wrap(*font, text, wide)) {
            y += step;
            ui_.text(*font, x, std::round(y), line, color);
        }
        y += step * 0.45f;
    };
    ui_.text(*head, x, y, row.name, kHeading);
    y += 8 * s;
    paragraph(row.about, kText);
    y += 26 * s;
    const auto at = [&](const std::vector<std::string>& of) {
        return static_cast<std::size_t>(level_) <= of.size() ? of[static_cast<std::size_t>(level_ - 1)] : std::string();
    };
    const std::string title = at(row.titles), text = at(row.texts);
    ui_.text(*head, x, y, title.empty() ? "Level " + std::to_string(level_) : title, kHeading);
    y += 6 * s;
    if (words(text)) {
        paragraph(text, kText);
    }
    const int has = c.current(row.discipline);
    if (!row.chosen_level && has > 0) {
        paragraph("It always works at your highest level.", kFaint);
    }
    if (level_ > has) {
        paragraph("Not learned yet.", kFaint);
    }
    // The foot: the button asked for, or what the last one did.
    const std::string foot = asking_ ? pad_label("Now press the button for it: {up} {right} {down} {left} {x} {a} {b} {y}")
                                     : said_;
    if (!foot.empty()) {
        const float w = ui_.text_width(*font, foot);
        const float fx = std::round(p.x + (p.w - w) / 2), fy = p.y + p.h - 18 * s;
        ui_.fill({p.x + 1, fy - 26 * s, p.w - 2, 42 * s}, asking_ ? UiColor::rgba8(110, 16, 20) : UiColor::rgba8(40, 32, 28));
        ui_.text(*font, fx, fy, foot, vgui::kBright);
    }
}

} // namespace openbl::ui
