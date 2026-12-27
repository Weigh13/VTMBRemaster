#include "openbl/ui/pad_text.hpp"

#include "openbl/render/pad_glyphs.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace openbl::ui {
namespace {

// The words, in lower case, and what they become; {a}, {ud}... are the
// buttons. The first that fits at a place is taken, so the longer stand
// before what they hold. A first letter that was a capital stays one.
constexpr std::pair<std::string_view, std::string_view> kWords[] = {
    // Reading on.
    {"left-click to continue", "press {a} to continue"},
    {"left click to continue", "press {a} to continue"},
    {"left-click to exit", "press {a} to continue"},
    {"click to continue", "press {a} to continue"},
    {"(press 1 to continue)", "{a} to continue"},
    {"[press 'enter' to continue]", "[press {y} to continue]"},
    {"press 'enter'", "press {y}"},
    // The powers.
    {"scroll to it using the ] and [ keys or with the mousewheel", "choose it with {ud}"},
    {"use the mousewheel or the ] and [ keys to scroll through", "use {ud} to go through"},
    {"use the ] and [ keys or the mousewheel to scroll through", "use {ud} to go through"},
    {"scroll your mousewheel until", "press {ud} until"},
    {"scroll the mouse wheel to select", "press {ud} to select"},
    {"] and [ keys", "{ud} buttons"},
    {"then click the right mouse button", "then press {zl}"},
    {"click the right mouse button", "press {zl}"},
    {"right-clicking again", "pressing {zl} again"},
    {"right-clicking", "pressing {zl}"},
    {"right-click", "press {zl}"},
    {"use right click", "press {zl}"},
    {"right click", "{zl}"},
    {"right mouse button", "{zl} button"},
    {"place your cursor over", "aim at"},
    // The weapons.
    {"press (f1) until", "press {left}, then {ud}, until"},
    {"press (f2) until", "press {right}, then {ud}, until"},
    {"then click the left mouse button", "then press {zr}"},
    {"clicking the left mouse button again", "pressing {zr} again"},
    {"press the left mouse button", "press {zr}"},
    {"click the left mouse button", "press {zr}"},
    {"left mouse button", "{zr} button"},
    {"left-clicking again", "pressing {zr} again"},
    {"you may left click to throw", "you may press {zr} to throw"},
    {"left-click", "press {zr}"},
    {"left click", "press {zr}"},
    {"press (tab)", "press {r}"},
    {"use alt-fire", "use {r} (alt-fire)"},
    {"press the (h) key", "hold {y}"},
    // Moving about.
    {"use the mouse to look", "use {rs} (the right stick) to look"},
    {"use the (w), (a), (s) and (d) keys to move", "use {ls} (the left stick) to move"},
    {"w, a, s, and d keys", "{ls} stick"},
    {"w, a, s and d keys", "{ls} stick"},
    {"w, a, s, and d", "{ls}"},
    {"w, a, s and d", "{ls}"},
    {"press the (space bar)", "press {b}"},
    {"use the space bar", "use {b}"},
    {"(space bar)", "{b}"},
    {"space bar", "{b}"},
    {"pressing the (ctrl) key", "pressing in {ls} (the left stick)"},
    {"the (ctrl) key", "{ls} (the left stick)"},
    {"the ctrl key", "{ls} (the left stick)"},
    {"(ctrl) key", "{ls} (the left stick)"},
    // Using, feeding.
    {"press the use (e) key", "press {a}"},
    {"press the use (e)", "press {a}"},
    {"the use (e) key", "{a}"},
    {"use (e) key", "{a} button"},
    {"the e key", "{a}"},
    {"the (e) key", "{a}"},
    {"the (f) key", "{x}"},
    {"the f key", "{x}"},
    {"(f)", "{x}"},
    // The screens.
    {"the (c) key", "{minus}"},
    {"the c key", "{minus}"},
    {"the (l) key", "{minus}, then {r} to turn to it"},
    {"the l key", "{minus}, then {r} to turn to it"},
    {"the (i) key", "{minus}, then {r} to turn to it"},
    {"the i key", "{minus}, then {r} to turn to it"},
    {"use the (z) key", "press in {rs} (the right stick)"},
    {"use the z key", "press in {rs} (the right stick)"},
    {"the (z) key", "{rs} (the right stick)"},
    {"the z key", "{rs} (the right stick)"},
    {"the (k) key", "{minus}, then {l} to turn to it"},
    {"the k key", "{minus}, then {l} to turn to it"},
    {"the (q) key", "{ud}"},
    {"the q key", "{ud}"},
    {"hovering your mouse pointer over", "moving to"},
    {"hover the mouse pointer over", "move to"},
    {"hover your mouse pointer over", "move to"},
    {"double-click", "press {a} on"},
    {"clicking the bubble again", "pressing {zl} on it"},
    {"click on the left and right arrow buttons", "press {a} on the left and right arrows"},
    {"click on", "press {a} on"},
    // Computers.
    {"press ctrl-c", "press {x}"},
    {"hit ctrl-c", "press {x}"},
    {"ctrl-c", "{x}"},
    // The load menu's help.
    {"then click 'load game'", "then press {a}"},
};

struct Button {
    std::string_view name;
    char glyph;
    std::string_view plain;
};
namespace pad = render::pad;
constexpr Button kButtons[] = {
    {"a", pad::kA, "(A)"},          {"b", pad::kB, "(B)"},           {"x", pad::kX, "(X)"},
    {"y", pad::kY, "(Y)"},          {"l", pad::kL, "(L)"},           {"r", pad::kR, "(R)"},
    {"zl", pad::kZL, "(ZL)"},       {"zr", pad::kZR, "(ZR)"},        {"up", pad::kUp, "(Up)"},
    {"right", pad::kRight, "(Right)"}, {"down", pad::kDown, "(Down)"}, {"left", pad::kLeft, "(Left)"},
    {"ud", pad::kUpDown, "(Up/Down)"}, {"lr", pad::kLeftRight, "(Left/Right)"}, {"ls", pad::kLeftStick, "(L stick)"},
    {"rs", pad::kRightStick, "(R stick)"}, {"plus", pad::kPlus, "(+)"}, {"minus", pad::kMinus, "(-)"},
};

char low(char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
bool word(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

std::string said(std::string_view words, bool plain) {
    std::string out;
    for (std::size_t i = 0; i < words.size();) {
        const std::size_t end = words[i] == '{' ? words.find('}', i) : std::string_view::npos;
        if (end == std::string_view::npos) {
            out += words[i++];
            continue;
        }
        const std::string_view name = words.substr(i + 1, end - i - 1);
        for (const Button& b : kButtons) {
            if (b.name == name) {
                plain ? void(out += b.plain) : void(out += b.glyph);
            }
        }
        i = end + 1;
    }
    return out;
}

} // namespace

bool pad_in_use() {
#ifdef __SWITCH__
    return true;
#else
    static const bool on = [] {
        const char* v = std::getenv("OPENBL_PAD");
        return v && std::atoi(v) != 0;
    }();
    return on;
#endif
}

std::string pad_words(std::string_view text, bool plain) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size();) {
        bool found = false;
        for (const auto& [from, to] : kWords) {
            if (from.size() > text.size() - i || (word(from.front()) && i > 0 && word(text[i - 1])) ||
                (word(from.back()) && i + from.size() < text.size() && word(text[i + from.size()])) ||
                !std::equal(from.begin(), from.end(), text.begin() + static_cast<std::ptrdiff_t>(i), [](char a, char b) {
                    return a == low(b) || (a == ' ' && b == '\n'); // A line broken in the middle of one.
                })) {
                continue;
            }
            std::string words = said(to, plain);
            if (std::isupper(static_cast<unsigned char>(text[i])) && !words.empty()) {
                words[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(words[0])));
            }
            out += words;
            i += from.size();
            found = true;
            break;
        }
        if (!found) {
            out += text[i++];
        }
    }
    return out;
}

std::string pad_text(std::string_view text) { return pad_in_use() ? pad_words(text, false) : std::string(text); }
std::string pad_text_plain(std::string_view text) { return pad_in_use() ? pad_words(text, true) : std::string(text); }
std::string pad_label(std::string_view words) { return said(words, false); }

std::string hotkey_glyphs(std::size_t slot) {
    constexpr char kKeys[] = {pad::kUp, pad::kRight, pad::kDown, pad::kLeft, pad::kX, pad::kA, pad::kB, pad::kY};
    return slot < std::size(kKeys) ? std::string(1, kKeys[slot]) : std::string();
}

std::string reply_glyphs(std::size_t n) {
    constexpr char kWays[] = {pad::kUp, pad::kRight, pad::kDown, pad::kLeft};
    if (n >= 8) {
        return {};
    }
    return (n >= 4 ? std::string(1, pad::kL) : std::string()) + kWays[n % 4];
}

} // namespace openbl::ui
