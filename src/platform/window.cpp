#include "openbl/platform/window.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <span>
#include <stdexcept>

namespace openbl::platform {

namespace {

int key_index(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_W: return static_cast<int>(Key::W);
    case SDL_SCANCODE_A: return static_cast<int>(Key::A);
    case SDL_SCANCODE_S: return static_cast<int>(Key::S);
    case SDL_SCANCODE_D: return static_cast<int>(Key::D);
    case SDL_SCANCODE_Q: return static_cast<int>(Key::Q);
    case SDL_SCANCODE_E: return static_cast<int>(Key::E);
    case SDL_SCANCODE_C: return static_cast<int>(Key::C);
    case SDL_SCANCODE_I: return static_cast<int>(Key::I);
    case SDL_SCANCODE_L: return static_cast<int>(Key::L);
    case SDL_SCANCODE_P: return static_cast<int>(Key::P);
    case SDL_SCANCODE_V: return static_cast<int>(Key::V);
    case SDL_SCANCODE_Z: return static_cast<int>(Key::Z);
    case SDL_SCANCODE_F: return static_cast<int>(Key::F);
    case SDL_SCANCODE_SPACE: return static_cast<int>(Key::Space);
    case SDL_SCANCODE_LCTRL: return static_cast<int>(Key::Ctrl);
    case SDL_SCANCODE_LSHIFT: return static_cast<int>(Key::Shift);
    case SDL_SCANCODE_ESCAPE: return static_cast<int>(Key::Escape);
    case SDL_SCANCODE_TAB: return static_cast<int>(Key::Tab);
    case SDL_SCANCODE_F1: return static_cast<int>(Key::F1);
    case SDL_SCANCODE_F2: return static_cast<int>(Key::F2);
    case SDL_SCANCODE_F3: return static_cast<int>(Key::F3);
    case SDL_SCANCODE_F4: return static_cast<int>(Key::F4);
    case SDL_SCANCODE_F8: return static_cast<int>(Key::F8);
    case SDL_SCANCODE_F9: return static_cast<int>(Key::F9);
    case SDL_SCANCODE_F12: return static_cast<int>(Key::F12);
    case SDL_SCANCODE_BACKSPACE: return static_cast<int>(Key::Backspace);
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return static_cast<int>(Key::Enter);
    case SDL_SCANCODE_1: case SDL_SCANCODE_KP_1: return static_cast<int>(Key::Num1);
    case SDL_SCANCODE_2: case SDL_SCANCODE_KP_2: return static_cast<int>(Key::Num2);
    case SDL_SCANCODE_3: case SDL_SCANCODE_KP_3: return static_cast<int>(Key::Num3);
    case SDL_SCANCODE_4: case SDL_SCANCODE_KP_4: return static_cast<int>(Key::Num4);
    case SDL_SCANCODE_5: case SDL_SCANCODE_KP_5: return static_cast<int>(Key::Num5);
    case SDL_SCANCODE_6: case SDL_SCANCODE_KP_6: return static_cast<int>(Key::Num6);
    case SDL_SCANCODE_7: case SDL_SCANCODE_KP_7: return static_cast<int>(Key::Num7);
    case SDL_SCANCODE_8: case SDL_SCANCODE_KP_8: return static_cast<int>(Key::Num8);
    case SDL_SCANCODE_9: case SDL_SCANCODE_KP_9: return static_cast<int>(Key::Num9);
    case SDL_SCANCODE_R: return static_cast<int>(Key::R);
    default: return -1;
    }
}

// A key's name as the original's (scripts/kb_keys.lst); null: none it names.
const char* key_name(SDL_Scancode code) {
    static constexpr const char* kLetters[] = {"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m",
                                               "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z"};
    static constexpr const char* kDigits[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
    static constexpr const char* kFunction[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) {
        return kLetters[code - SDL_SCANCODE_A];
    }
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_0) {
        return kDigits[code - SDL_SCANCODE_1];
    }
    if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_0) {
        return kDigits[code - SDL_SCANCODE_KP_1]; // (The list names no keypad keys.)
    }
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12) {
        return kFunction[code - SDL_SCANCODE_F1];
    }
    switch (code) {
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return "ENTER";
    case SDL_SCANCODE_ESCAPE: return "ESCAPE";
    case SDL_SCANCODE_BACKSPACE: return "BACKSPACE";
    case SDL_SCANCODE_TAB: return "TAB";
    case SDL_SCANCODE_SPACE: return "SPACE";
    case SDL_SCANCODE_MINUS: return "-";
    case SDL_SCANCODE_EQUALS: return "=";
    case SDL_SCANCODE_LEFTBRACKET: return "[";
    case SDL_SCANCODE_RIGHTBRACKET: return "]";
    case SDL_SCANCODE_BACKSLASH: return "\\";
    case SDL_SCANCODE_SEMICOLON: return ";";
    case SDL_SCANCODE_APOSTROPHE: return "'";
    case SDL_SCANCODE_GRAVE: return "`";
    case SDL_SCANCODE_COMMA: return ",";
    case SDL_SCANCODE_PERIOD: return ".";
    case SDL_SCANCODE_SLASH: return "/";
    case SDL_SCANCODE_PAUSE: return "PAUSE";
    case SDL_SCANCODE_INSERT: return "INS";
    case SDL_SCANCODE_DELETE: return "DEL";
    case SDL_SCANCODE_HOME: return "HOME";
    case SDL_SCANCODE_END: return "END";
    case SDL_SCANCODE_PAGEUP: return "PGUP";
    case SDL_SCANCODE_PAGEDOWN: return "PGDN";
    case SDL_SCANCODE_UP: return "UPARROW";
    case SDL_SCANCODE_DOWN: return "DOWNARROW";
    case SDL_SCANCODE_LEFT: return "LEFTARROW";
    case SDL_SCANCODE_RIGHT: return "RIGHTARROW";
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return "ALT";
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return "CTRL";
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return "SHIFT";
    default: return nullptr;
    }
}

bool same(std::string_view a, std::string_view b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
               return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
           });
}

int button_index(Uint8 button) {
    switch (button) {
    case SDL_BUTTON_LEFT: return static_cast<int>(MouseButton::Left);
    case SDL_BUTTON_RIGHT: return static_cast<int>(MouseButton::Right);
    case SDL_BUTTON_MIDDLE: return static_cast<int>(MouseButton::Middle);
    default: return -1;
    }
}

} // namespace

bool Input::down(std::string_view name) const {
    return std::any_of(down_names_.begin(), down_names_.end(), [&](const std::string& n) { return same(n, name); });
}

bool Input::pressed(std::string_view name) const {
    return std::any_of(pressed_names_.begin(), pressed_names_.end(), [&](const std::string& n) { return same(n, name); });
}

void Input::name_down(std::string_view name, bool pressed) {
    if (name.empty()) {
        return;
    }
    if (!down(name)) {
        down_names_.emplace_back(name);
    }
    if (pressed) {
        pressed_names_.emplace_back(name);
    }
}

void Input::name_up(std::string_view name) {
    std::erase_if(down_names_, [&](const std::string& n) { return same(n, name); });
}

std::string_view Input::name_of(Key k) {
    static constexpr const char* kNames[] = {"w", "a", "s", "d", "q", "e", "c", "f", "i", "l", "p", "r", "v", "z",
                                             "SPACE", "CTRL", "SHIFT", "ESCAPE", "TAB", "F1", "F2", "F3", "F4", "F8",
                                             "F9", "F12", "BACKSPACE", "ENTER", "1", "2", "3", "4", "5", "6", "7",
                                             "8", "9"};
    static_assert(std::size(kNames) == static_cast<std::size_t>(Key::Count));
    return kNames[static_cast<std::size_t>(k)];
}

std::string_view Input::name_of(MouseButton b) {
    static constexpr const char* kNames[] = {"MOUSE1", "MOUSE2", "MOUSE3"};
    return kNames[static_cast<std::size_t>(b)];
}

std::filesystem::path user_data_dir() {
    char* path = SDL_GetPrefPath("OpenBL", "OpenBL");
    if (!path) {
        return {};
    }
    std::filesystem::path out(reinterpret_cast<const char8_t*>(path));
    SDL_free(path);
    return out;
}

void wait_precisely(double seconds) {
    if (seconds > 0.0) {
        SDL_DelayPrecise(static_cast<Uint64>(seconds * 1e9));
    }
}

Window::Window(const WindowDesc& desc) {
    // Without a controller subsystem the keyboard and mouse still play.
    if (SDL_Init(SDL_INIT_GAMEPAD)) {
        int count = 0;
        if (SDL_JoystickID* pads = SDL_GetGamepads(&count)) {
            if (count > 0) {
                gamepad_ = SDL_OpenGamepad(pads[0]);
            }
            SDL_free(pads);
        }
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
    }
    window_ = SDL_CreateWindow(desc.title.c_str(), static_cast<int>(desc.width), static_cast<int>(desc.height),
                               SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("SDL_CreateWindow failed: " + error);
    }
}

Window::~Window() {
    if (gamepad_) {
        SDL_CloseGamepad(gamepad_);
    }
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

bool Window::poll_events() {
    input_.pressed_.fill(false);
    input_.buttons_pressed_.fill(false);
    input_.mouse_dx_ = 0;
    input_.mouse_dy_ = 0;
    input_.wheel_ = 0;
    input_.text_.clear();
    input_.pressed_names_.clear();
    input_.typed_names_.clear();
    fullscreen_toggled_ = false;
    bool keep_running = true;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event_hook_) {
            event_hook_(&event);
        }
        switch (event.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            keep_running = false;
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            // Alt+Enter: the whole screen or a window (OpenBL's), not an Enter.
            if (event.type == SDL_EVENT_KEY_DOWN && (event.key.mod & SDL_KMOD_ALT) &&
                (event.key.scancode == SDL_SCANCODE_RETURN || event.key.scancode == SDL_SCANCODE_KP_ENTER)) {
                fullscreen_toggled_ = fullscreen_toggled_ || !event.key.repeat;
                break;
            }
            if (const char* name = key_name(event.key.scancode)) {
                if (event.type == SDL_EVENT_KEY_DOWN) {
                    input_.name_down(name, !event.key.repeat);
                    input_.typed_names_.emplace_back(name);
                } else {
                    input_.name_up(name);
                }
            }
            const int k = key_index(event.key.scancode);
            if (k >= 0) {
                const bool down = event.type == SDL_EVENT_KEY_DOWN;
                if (down && !event.key.repeat) {
                    input_.pressed_[static_cast<std::size_t>(k)] = true;
                }
                input_.keys_[static_cast<std::size_t>(k)] = down;
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            const int b = button_index(event.button.button);
            if (b >= 0) {
                input_.buttons_[static_cast<std::size_t>(b)] = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
                const std::string_view name = Input::name_of(static_cast<MouseButton>(b));
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    input_.buttons_pressed_[static_cast<std::size_t>(b)] = true;
                    input_.name_down(name, true);
                } else {
                    input_.name_up(name);
                }
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
            input_.mouse_dx_ += event.motion.xrel;
            input_.mouse_dy_ += event.motion.yrel;
            pad_pointer_ = false;
            input_.mouse_x_ = event.motion.x;
            input_.mouse_y_ = event.motion.y;
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            input_.wheel_ += event.wheel.y;
            if (event.wheel.y != 0) {
                input_.pressed_names_.emplace_back(event.wheel.y > 0 ? "MWHEELUP" : "MWHEELDOWN");
            }
            break;
        case SDL_EVENT_TEXT_INPUT:
            input_.text_ += event.text.text;
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            if (!gamepad_) {
                gamepad_ = SDL_OpenGamepad(event.gdevice.which);
            }
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (gamepad_ && SDL_GetGamepadID(gamepad_) == event.gdevice.which) {
                SDL_CloseGamepad(gamepad_);
                gamepad_ = nullptr;
            }
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            input_.keys_.fill(false);
            input_.buttons_.fill(false);
            input_.down_names_.clear();
            pad_held_.clear();
            break;
        default:
            break;
        }
    }
    keep_running = poll_gamepad() && keep_running;
#ifdef __SWITCH__
    if (typed_) {
        input_.text_ += *typed_;
        typed_.reset();
        press_named("ENTER", true);
        press_named("ENTER", false);
    } else if (text_input_ && pad_mode_ != PadMode::Computer && input_.pressed("PADY")) {
        ask_for_input(); // Y while a field waits for text (a computer has ui::TerminalPad).
    }
#endif
    return keep_running;
}

namespace {

// The controller's buttons as bits: SDL's by number, then the triggers.
constexpr std::uint32_t bit(SDL_GamepadButton b) { return 1u << static_cast<unsigned>(b); }
// SDL names the face buttons by place: EAST is the Switch's A, SOUTH its B.
constexpr std::uint32_t kA = bit(SDL_GAMEPAD_BUTTON_EAST), kB = bit(SDL_GAMEPAD_BUTTON_SOUTH),
                        kX = bit(SDL_GAMEPAD_BUTTON_NORTH), kY = bit(SDL_GAMEPAD_BUTTON_WEST),
                        kL = bit(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER), kR = bit(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),
                        kLeftStick = bit(SDL_GAMEPAD_BUTTON_LEFT_STICK), kRightStick = bit(SDL_GAMEPAD_BUTTON_RIGHT_STICK),
                        kPlus = bit(SDL_GAMEPAD_BUTTON_START), kMinus = bit(SDL_GAMEPAD_BUTTON_BACK),
                        kUp = bit(SDL_GAMEPAD_BUTTON_DPAD_UP), kDown = bit(SDL_GAMEPAD_BUTTON_DPAD_DOWN),
                        kLeft = bit(SDL_GAMEPAD_BUTTON_DPAD_LEFT), kRight = bit(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
constexpr std::uint32_t kZL = 1u << 30, kZR = 1u << 31;

// What each is, by the names of the original's default keys
// (cfg/default.cfg), and for the program itself the names starting PAD.
struct PadButton {
    std::uint32_t button;
    std::string_view key;
};
constexpr PadButton kPlay[] = {
    {kZR, "MOUSE1"},        // Attack.
    {kZL, "MOUSE2"},        // Use the power shown.
    {kR, "TAB"},            // The weapon's second attack; block.
    {kA, "e"},              // Use.
    {kB, "SPACE"},          // Jump.
    {kX, "f"},              // Feed.
    {kLeftStick, "CTRL"},   // Sneak, or no longer.
    {kRightStick, "z"},     // First or third person.
    {kUp, "["},             // The next power, the one before.
    {kDown, "]"},
    {kLeft, "F1"},          // The weapons for close by, and for afar.
    {kRight, "F2"},
    {kPlus, "ESCAPE"},      // The menu.
    {kMinus, "PADSCREENS"}, // The character's screens.
};
// With L held: the hotkeys, and what is seldom needed. (Y alone reloads, or
// held puts the weapon away: poll_gamepad.)
constexpr PadButton kShift[] = {
    {kUp, "1"}, {kRight, "2"}, {kDown, "3"}, {kLeft, "4"}, {kX, "5"}, {kA, "6"}, {kB, "7"}, {kY, "8"},
    {kZL, "F8"},      // The powers at work, ended.
    {kZR, "\\"},      // The weapon before this one.
    {kR, "F3"},       // Armour.
    {kMinus, "F9"},   // Quick save.
    {kPlus, "ESCAPE"},
};
constexpr PadButton kItemMenu[] = {
    {kA, "MOUSE1"}, {kZR, "MOUSE1"}, {kB, "PADCLOSE"}, {kUp, "]"},    {kDown, "["},   {kLeft, "F1"},
    {kRight, "F2"}, {kR, "F3"},      {kPlus, "ESCAPE"},
};
constexpr PadButton kPointer[] = {
    {kA, "MOUSE1"},     {kZR, "MOUSE1"},      {kB, "ESCAPE"},    {kPlus, "ESCAPE"},   {kZL, "MOUSE2"},
    {kX, "PADX"},       {kY, "PADY"},         {kL, "PADPREV"},   {kR, "PADNEXT"},     {kMinus, "PADSCREENS"},
    {kUp, "PADUP"},     {kDown, "PADDOWN"},   {kLeft, "PADLEFT"}, {kRight, "PADRIGHT"},
};
constexpr PadButton kItems[] = {
    {kA, "MOUSE1"},     {kB, "ESCAPE"},     {kPlus, "ESCAPE"},   {kZL, "PADLESS"},  {kZR, "PADMORE"},
    {kX, "PADX"},       {kY, "PADY"},       {kL, "PADPREV"},     {kR, "PADNEXT"},   {kMinus, "PADSCREENS"},
    {kUp, "PADUP"},     {kDown, "PADDOWN"}, {kLeft, "PADLEFT"},  {kRight, "PADRIGHT"},
};
constexpr PadButton kTalk[] = {{kUp, "1"}, {kRight, "2"}, {kDown, "3"}, {kLeft, "4"}, {kY, "HOME"}};
constexpr PadButton kTalkShift[] = {{kUp, "5"}, {kRight, "6"}, {kDown, "7"}, {kLeft, "8"}};
constexpr PadButton kListen[] = {{kA, "1"}, {kB, "1"}, {kY, "HOME"}};
constexpr PadButton kSign[] = {{kA, "MOUSE1"}, {kB, "MOUSE1"}, {kPlus, "ESCAPE"}};
constexpr PadButton kReading[] = {{kA, "MOUSE1"}, {kB, "MOUSE1"}, {kPlus, "ESCAPE"}, {kY, "PADY"}};
constexpr PadButton kComputer[] = {{kA, "PADA"},      {kB, "PADB"},        {kX, "PADX"},       {kY, "ENTER"},
                                   {kZR, "ENTER"},    {kR, "PADSPACE"},    {kL, "BACKSPACE"},  {kPlus, "ESCAPE"},
                                   {kUp, "PADUP"},    {kDown, "PADDOWN"},  {kLeft, "PADLEFT"}, {kRight, "PADRIGHT"}};

} // namespace

void Window::press_named(std::string_view name, bool down) {
    if (down) {
        input_.name_down(name, true);
    } else {
        input_.name_up(name);
    }
    for (std::size_t i = 0; i < static_cast<std::size_t>(Key::Count); ++i) {
        if (same(Input::name_of(static_cast<Key>(i)), name)) {
            input_.keys_[i] = down;
            input_.pressed_[i] = input_.pressed_[i] || down;
        }
    }
    for (std::size_t i = 0; i < static_cast<std::size_t>(MouseButton::Count); ++i) {
        if (Input::name_of(static_cast<MouseButton>(i)) == name) {
            input_.buttons_[i] = down;
            input_.buttons_pressed_[i] = input_.buttons_pressed_[i] || down;
        }
    }
}

bool Window::set_pad_mode(PadMode mode) {
    if (mode == pad_mode_) {
        return false;
    }
    pad_mode_ = mode;
    pad_blocked_ |= pad_down_;
    pad_shift_ = pad_reload_ = pad_repeat_ = 0;
    return true;
}

bool Window::poll_gamepad() {
    const std::uint64_t now = SDL_GetTicksNS();
    const float dt = std::min(static_cast<float>(now - pad_time_) * 1e-9f, 0.1f);
    pad_time_ = now;
    pad_moved_ = false;
    std::vector<std::string_view> held;
    std::uint32_t down = 0;
    if (gamepad_) {
        const auto hold = [&](std::string_view name) {
            if (std::find(held.begin(), held.end(), name) == held.end()) {
                held.push_back(name);
            }
        };
        for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT && b < 30; ++b) {
            if (SDL_GetGamepadButton(gamepad_, static_cast<SDL_GamepadButton>(b))) {
                down |= 1u << b;
            }
        }
        // -1 to 1, 0 near the middle.
        const auto axis = [&](SDL_GamepadAxis a) {
            constexpr float kDead = 0.18f;
            const float v = std::clamp(static_cast<float>(SDL_GetGamepadAxis(gamepad_, a)) / 32767.0f, -1.0f, 1.0f);
            return std::abs(v) < kDead ? 0.0f : (v - std::copysign(kDead, v)) / (1.0f - kDead);
        };
        down |= axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 0.3f ? kZL : 0u;
        down |= axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 0.3f ? kZR : 0u;
        if ((down & kPlus) && (down & kMinus)) {
            return false;
        }
        const std::uint32_t before = pad_down_;
        pad_down_ = down;
        pad_blocked_ &= down;
        std::uint32_t heard = down & ~pad_blocked_;
        const auto use = [&](std::span<const PadButton> layout) {
            for (const PadButton& b : layout) {
                if (heard & b.button) {
                    hold(b.key);
                }
            }
        };
        pad_tap_ = {};
        const bool shift = (heard & kL) != 0;
        switch (pad_mode_) {
        case PadMode::Play:
            if (shift != (pad_shift_ > 0)) {
                // L pressed or let go: what is held keeps to what it was.
                pad_blocked_ |= heard & before & ~kL;
                heard &= ~pad_blocked_;
            }
            pad_shift_ = shift ? pad_shift_ + dt : 0.0f;
            use(shift ? std::span<const PadButton>(kShift) : std::span<const PadButton>(kPlay));
            if (!shift && (heard & kY)) {
                pad_reload_ += dt;
                if (pad_reload_ >= 0.45f) {
                    hold("h");
                }
            } else {
                if (!shift && pad_reload_ > 0 && pad_reload_ < 0.45f) {
                    pad_tap_ = "r";
                }
                pad_reload_ = 0;
            }
            break;
        case PadMode::ItemMenu: use(kItemMenu); break;
        case PadMode::Pointer: use(kPointer); break;
        case PadMode::Talk: use(shift ? std::span<const PadButton>(kTalkShift) : std::span<const PadButton>(kTalk)); break;
        case PadMode::Listen: use(kListen); break;
        case PadMode::Sign: use(kSign); break;
        case PadMode::Reading: use(kReading); break;
        case PadMode::Computer: use(kComputer); break;
        case PadMode::Items: use(kItems); break;
        }
        const float lx = axis(SDL_GAMEPAD_AXIS_LEFTX), ly = axis(SDL_GAMEPAD_AXIS_LEFTY);
        const float rx = axis(SDL_GAMEPAD_AXIS_RIGHTX), ry = axis(SDL_GAMEPAD_AXIS_RIGHTY);
        pad_sticks_ = {};
        bool stepped = false; // The left stick, as the D-pad.
        if (pad_mode_ == PadMode::Reading) {
            pad_sticks_ = {lx, ly, rx, ry};
        } else if (relative_mouse_) {
            constexpr float kStep = 0.3f;
            if (ly < -kStep) hold("w");
            if (ly > kStep) hold("s");
            if (lx < -kStep) hold("a");
            if (lx > kStep) hold("d");
            if (const float push = std::hypot(lx, ly); push > kStep && push < 0.65f) {
                hold("SHIFT"); // Pushed a little: walking.
            }
            // As the mouse, in pixels a second; gently near the middle.
            constexpr float kTurn = 1100.0f;
            input_.mouse_dx_ += rx * std::abs(rx) * kTurn * dt;
            input_.mouse_dy_ += ry * std::abs(ry) * kTurn * 0.7f * dt;
        } else if (pad_mode_ == PadMode::Items) {
            constexpr float kStep = 0.55f;
            if (std::max(std::abs(lx), std::abs(ly)) > kStep) {
                pad_pointer_ = stepped = true;
                if (std::abs(lx) > std::abs(ly)) {
                    hold(lx > 0 ? "PADRIGHT" : "PADLEFT");
                } else {
                    hold(ly > 0 ? "PADDOWN" : "PADUP");
                }
            }
        } else if (lx != 0 || ly != 0) {
            // The left stick moves the pointer.
            pad_pointer_ = pad_moved_ = true;
            const auto [w, h] = size();
            const float speed = static_cast<float>(w) * 0.6f * dt;
            input_.mouse_x_ = std::clamp(input_.mouse_x_ + lx * speed, 0.0f, static_cast<float>(w - 1));
            input_.mouse_y_ = std::clamp(input_.mouse_y_ + ly * speed, 0.0f, static_cast<float>(h - 1));
        }
        // The right stick scrolls, as the wheel; the D-pad repeats as it is held.
        const bool reading = (!relative_mouse_ && pad_mode_ != PadMode::Reading) || pad_mode_ == PadMode::Talk || pad_mode_ == PadMode::Listen;
        const bool scrolls = reading && std::abs(ry) > 0.35f;
        const bool steps = stepped || ((pad_mode_ == PadMode::Pointer || pad_mode_ == PadMode::Computer || pad_mode_ == PadMode::Items) &&
                                       (heard & (kUp | kDown | kLeft | kRight)));
        if (scrolls || steps) {
            const bool begins = pad_repeat_ == 0;
            pad_repeat_ += dt;
            const float again = scrolls ? 0.09f : 0.4f;
            if (scrolls && (begins || pad_repeat_ >= again)) {
                pad_repeat_ = 1e-4f;
                input_.scroll(ry > 0 ? -1.0f : 1.0f);
            } else if (!scrolls && pad_repeat_ >= again) {
                pad_repeat_ -= 0.11f;
                for (const std::string_view way : {"PADUP", "PADDOWN", "PADLEFT", "PADRIGHT"}) {
                    if (std::find(held.begin(), held.end(), way) != held.end()) {
                        press_named(way, false);
                        press_named(way, true);
                    }
                }
            }
        } else {
            pad_repeat_ = 0;
        }
    }
    for (const std::string_view name : pad_held_) {
        if (std::find(held.begin(), held.end(), name) == held.end()) {
            press_named(name, false);
        }
    }
    for (const std::string_view name : held) {
        if (std::find(pad_held_.begin(), pad_held_.end(), name) == pad_held_.end()) {
            press_named(name, true);
        }
    }
    if (!pad_tap_.empty()) {
        press_named(pad_tap_, true);
        held.push_back(pad_tap_); // Let go in the next poll.
    }
    pad_pointer_ = pad_pointer_ || down != 0;
    pad_held_ = std::move(held);
    return true;
}

std::pair<int, int> Window::size() const {
    int w = 0, h = 0;
    SDL_GetWindowSize(window_, &w, &h);
    return {w, h};
}

std::pair<std::uint32_t, std::uint32_t> Window::framebuffer_size() const {
    int w = 0;
    int h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    return {static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h)};
}

void Window::pump_events() {
    SDL_PumpEvents();
}

bool Window::minimized() const {
    return (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED) != 0;
}

void Window::set_title(const std::string& title) {
    SDL_SetWindowTitle(window_, title.c_str());
}

std::vector<std::pair<std::uint32_t, std::uint32_t>> Window::display_sizes() const {
    std::vector<std::pair<std::uint32_t, std::uint32_t>> sizes;
    int count = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(SDL_GetDisplayForWindow(window_), &count);
    if (!modes) {
        return sizes;
    }
    for (int i = 0; i < count; ++i) {
        const std::pair size{static_cast<std::uint32_t>(static_cast<float>(modes[i]->w) * modes[i]->pixel_density + 0.5f),
                             static_cast<std::uint32_t>(static_cast<float>(modes[i]->h) * modes[i]->pixel_density + 0.5f)};
        if (std::find(sizes.begin(), sizes.end(), size) == sizes.end()) {
            sizes.push_back(size);
        }
    }
    SDL_free(modes);
    std::sort(sizes.begin(), sizes.end(), [](const auto& a, const auto& b) {
        return a.first != b.first ? a.first > b.first : a.second > b.second;
    });
    return sizes;
}

std::pair<std::uint32_t, std::uint32_t> Window::desktop_size() const {
    const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(window_));
    if (!mode) {
        return {0, 0};
    }
    return {static_cast<std::uint32_t>(static_cast<float>(mode->w) * mode->pixel_density + 0.5f),
            static_cast<std::uint32_t>(static_cast<float>(mode->h) * mode->pixel_density + 0.5f)};
}

void Window::set_size(std::uint32_t width, std::uint32_t height) {
    // SDL sizes a window in points.
    const float density = std::max(SDL_GetWindowPixelDensity(window_), 0.01f);
    SDL_SetWindowSize(window_, static_cast<int>(static_cast<float>(width) / density + 0.5f),
                      static_cast<int>(static_cast<float>(height) / density + 0.5f));
}

void Window::set_fullscreen(bool on, std::uint32_t width, std::uint32_t height) {
    if (!on) {
        SDL_SetWindowFullscreen(window_, false);
        return;
    }
    const auto desktop = desktop_size();
    const SDL_DisplayMode* chosen = nullptr; // Borderless at the desktop's size.
    SDL_DisplayMode** modes = nullptr;
    if (width && height && std::pair{width, height} != desktop) {
        int count = 0;
        modes = SDL_GetFullscreenDisplayModes(SDL_GetDisplayForWindow(window_), &count);
        // The size's mode at its highest refresh rate (listed first), else the nearest.
        long best = -1;
        for (int i = 0; modes && i < count; ++i) {
            const long w = static_cast<long>(static_cast<float>(modes[i]->w) * modes[i]->pixel_density + 0.5f);
            const long h = static_cast<long>(static_cast<float>(modes[i]->h) * modes[i]->pixel_density + 0.5f);
            const long off = std::abs(w - static_cast<long>(width)) + std::abs(h - static_cast<long>(height));
            if (best < 0 || off < best) {
                best = off;
                chosen = modes[i];
            }
        }
    }
    SDL_SetWindowFullscreenMode(window_, chosen);
    SDL_SetWindowFullscreen(window_, true);
    SDL_free(modes);
}

bool Window::fullscreen() const {
    return (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN) != 0;
}

void Window::set_relative_mouse(bool enabled) {
    relative_mouse_ = enabled;
    SDL_SetWindowRelativeMouseMode(window_, enabled);
}

#ifdef __SWITCH__
// Not SDL's inline keyboard: once it is sent off it is no longer served, and
// a field that still wants text (asked every frame) had it up again at once,
// for ever.
std::optional<std::string> Window::ask_text(const std::string& what, const std::string& text, std::size_t most) {
    SwkbdConfig keyboard;
    if (R_FAILED(swkbdCreate(&keyboard, 0))) {
        return std::nullopt;
    }
    swkbdConfigMakePresetDefault(&keyboard);
    swkbdConfigSetType(&keyboard, SwkbdType_QWERTY);
    swkbdConfigSetReturnButtonFlag(&keyboard, 0);
    swkbdConfigSetHeaderText(&keyboard, what.c_str());
    swkbdConfigSetInitialText(&keyboard, text.c_str());
    swkbdConfigSetStringLenMax(&keyboard, static_cast<u32>(most));
    std::string out(most * 4 + 1, '\0');
    const Result rc = swkbdShow(&keyboard, out.data(), out.size());
    swkbdClose(&keyboard);
    // What was held as it came up was let go under it.
    for (const std::string_view name : pad_held_) {
        press_named(name, false);
    }
    pad_held_.clear();
    // What closed the keyboard is not for the game.
    pad_blocked_ = ~0u;
    pad_time_ = SDL_GetTicksNS();
    if (R_FAILED(rc)) {
        return std::nullopt;
    }
    out.resize(out.find('\0'));
    return out;
}

void Window::ask_for_input() {
    if (auto text = ask_text("Type", {}, 64)) {
        typed_ = std::move(text);
    }
}

void Window::set_text_input(bool enabled) {
    enabled = enabled || text_input_held_;
    if (enabled == text_input_) {
        return;
    }
    text_input_ = enabled; // Its keyboard comes up as asked for: poll_events().
}
#else
std::optional<std::string> Window::ask_text(const std::string&, const std::string&, std::size_t) {
    return std::nullopt;
}

void Window::set_text_input(bool enabled) {
    enabled = enabled || text_input_held_;
    if (enabled == text_input_ && enabled == SDL_TextInputActive(window_)) {
        return;
    }
    text_input_ = enabled;
    if (enabled) {
        SDL_StartTextInput(window_);
    } else {
        SDL_StopTextInput(window_);
    }
}
#endif

void Window::hold_text_input(bool held) {
    text_input_held_ = held;
    set_text_input(held || text_input_);
}

std::string Window::clipboard_text() const {
    char* text = SDL_GetClipboardText();
    if (!text) {
        return {};
    }
    std::string out(text);
    SDL_free(text);
    return out;
}

bool Window::set_clipboard_text(const std::string& text) {
    return SDL_SetClipboardText(text.c_str());
}

std::vector<const char*> Window::vulkan_instance_extensions() const {
    Uint32 count = 0;
    const char* const* names = SDL_Vulkan_GetInstanceExtensions(&count);
    if (!names) {
        throw std::runtime_error(std::string("SDL_Vulkan_GetInstanceExtensions failed: ") + SDL_GetError());
    }
    return {names, names + count};
}

std::uint64_t Window::create_vulkan_surface(void* vk_instance) const {
    VkSurfaceKHR surface{};
    if (!SDL_Vulkan_CreateSurface(window_, static_cast<VkInstance>(vk_instance), nullptr, &surface)) {
        throw std::runtime_error(std::string("SDL_Vulkan_CreateSurface failed: ") + SDL_GetError());
    }
    return reinterpret_cast<std::uint64_t>(surface);
}

} // namespace openbl::platform
