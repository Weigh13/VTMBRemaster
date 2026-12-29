#pragma once

// Native window and input, backed by SDL3. Graphics-API handles are passed as
// opaque integers so that this header does not depend on Vulkan or D3D.

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct SDL_Window;
struct SDL_Gamepad;

namespace openbl::platform {

enum class Key : std::uint8_t {
    W, A, S, D, Q, E, C, F, I, L, P, R, V, Z, Space, Ctrl, Shift, Escape, Tab, F1, F2, F3, F4, F8, F9, F12, Backspace, Enter,
    Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9, // The number row (and keypad).
    Count
};

// Where OpenBL keeps what it writes for the user (its saves): the system's
// per-user application data folder (%APPDATA%/OpenBL/OpenBL on Windows),
// created if missing; empty if there is none.
std::filesystem::path user_data_dir();

enum class MouseButton : std::uint8_t { Left, Right, Middle, Count };

class Input {
public:
    bool down(Key k) const { return keys_[static_cast<std::size_t>(k)]; }
    bool pressed(Key k) const { return pressed_[static_cast<std::size_t>(k)]; }
    bool down(MouseButton b) const { return buttons_[static_cast<std::size_t>(b)]; }
    // Went down since the previous poll.
    bool pressed(MouseButton b) const { return buttons_pressed_[static_cast<std::size_t>(b)]; }
    // Mouse movement since the previous poll, in pixels.
    float mouse_dx() const { return mouse_dx_; }
    float mouse_dy() const { return mouse_dy_; }
    float wheel() const { return wheel_; }
    // Where the cursor is, in window pixels from the top left.
    float mouse_x() const { return mouse_x_; }
    float mouse_y() const { return mouse_y_; }
    // Text typed since the previous poll (UTF-8), while text input is on.
    const std::string& text() const { return text_; }
    // Keys and buttons by the original's names (scripts/kb_keys.lst: "w",
    // "UPARROW", "SHIFT", "MOUSE1", "MWHEELUP"...), compared without case,
    // for the key bindings: held now, and gone down since the previous poll
    // (the wheel's two only that).
    bool down(std::string_view name) const;
    bool pressed(std::string_view name) const;
    const std::vector<std::string>& pressed_names() const { return pressed_names_; }
    // Keys gone down since the previous poll and keys repeating as they are
    // held, by name, in order: a text field's editing keys (Backspace, the
    // arrows) repeat as typing does.
    const std::vector<std::string>& typed_names() const { return typed_names_; }
    // This input without its keyboard (keys, names, text); the mouse kept.
    Input without_keyboard() const {
        Input out;
        out.buttons_ = buttons_;
        out.buttons_pressed_ = buttons_pressed_;
        out.mouse_dx_ = mouse_dx_;
        out.mouse_dy_ = mouse_dy_;
        out.wheel_ = wheel_;
        out.mouse_x_ = mouse_x_;
        out.mouse_y_ = mouse_y_;
        for (const std::string& n : pressed_names_) {
            if (n.rfind("MOUSE", 0) == 0 || n.rfind("MWHEEL", 0) == 0) {
                out.pressed_names_.push_back(n);
            }
        }
        for (const std::string& n : down_names_) {
            if (n.rfind("MOUSE", 0) == 0) {
                out.down_names_.push_back(n);
            }
        }
        return out;
    }
    static std::string_view name_of(Key k);
    static std::string_view name_of(MouseButton b);
    // Holds a key down as if it were (scripted runs).
    void hold(Key k) {
        keys_[static_cast<std::size_t>(k)] = true;
        name_down(name_of(k), false);
    }
    // Presses a key as if it went down this frame (scripted runs).
    void press(Key k) {
        keys_[static_cast<std::size_t>(k)] = true;
        pressed_[static_cast<std::size_t>(k)] = true;
        name_down(name_of(k), true);
    }
    // A key by the original's name held, or gone down this frame (scripted
    // runs: keys the Key list lacks, "h", "LEFTARROW", "\\").
    void hold(std::string_view name) { name_down(name, false); }
    void press(std::string_view name) { name_down(name, true); }
    // Text typed this frame (scripted runs).
    void type(std::string_view text) { text_ += text; }
    // Turns the mouse wheel this frame (scripted runs; positive: up).
    void scroll(float amount) {
        wheel_ += amount;
        if (amount != 0) {
            pressed_names_.emplace_back(amount > 0 ? "MWHEELUP" : "MWHEELDOWN");
        }
    }
    // Puts the pointer there, in window pixels (the controller's D-pad).
    void place_mouse(float x, float y) {
        mouse_x_ = x;
        mouse_y_ = y;
    }
    // Presses a mouse button as if it went down this frame (scripted runs).
    void press(MouseButton b) {
        buttons_[static_cast<std::size_t>(b)] = true;
        buttons_pressed_[static_cast<std::size_t>(b)] = true;
        name_down(name_of(b), true);
    }

private:
    friend class Window;
    void name_down(std::string_view name, bool pressed);
    void name_up(std::string_view name);
    std::vector<std::string> down_names_, pressed_names_, typed_names_;
    std::array<bool, static_cast<std::size_t>(Key::Count)> keys_{};
    std::array<bool, static_cast<std::size_t>(Key::Count)> pressed_{};
    std::array<bool, static_cast<std::size_t>(MouseButton::Count)> buttons_{};
    std::array<bool, static_cast<std::size_t>(MouseButton::Count)> buttons_pressed_{};
    float mouse_dx_ = 0;
    float mouse_dy_ = 0;
    float wheel_ = 0;
    float mouse_x_ = 0, mouse_y_ = 0;
    std::string text_;
};

// Waits `seconds` as closely as the system allows: short sleeps, then a
// spin for the last of it (the frame rate limit's; needs a Window made).
void wait_precisely(double seconds);

struct WindowDesc {
    std::string title = "OpenBL";
    std::uint32_t width = 1600;
    std::uint32_t height = 900;
};

// What the controller's buttons are for just now (window.cpp's layouts).
enum class PadMode : std::uint8_t {
    Play,     // Walking about.
    ItemMenu, // The same, a weapon menu open: the D-pad moves in it, A picks.
    Pointer,  // A menu or screen: A clicks, the D-pad moves ("PADUP"...).
    Talk,     // A conversation's replies are up: the D-pad picks one.
    Listen,   // An NPC speaks, or the line waits: A goes on.
    Sign,     // A sign or pop-up is read: A closes it.
    Reading,  // The same, the game waiting: the sticks are the reader's (pad_sticks).
    Computer, // At a computer: A types.
    Items,    // The inventory: as Pointer, the left stick moving as the D-pad does, ZL and ZR "PADLESS" and "PADMORE".
};

class Window {
public:
    // Throws std::runtime_error.
    explicit Window(const WindowDesc& desc);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Shown each event of the system's (an SDL_Event) before poll_events takes
    // it: for an interface with input of its own (the mod editor's).
    void set_event_hook(std::function<void(const void* sdl_event)> hook) { event_hook_ = std::move(hook); }
    // Processes pending events. Returns false once the user asked to quit.
    bool poll_events();
    // Takes what the system has for the window without looking at it: the
    // next poll_events() does. For a long load, so that the system does not
    // take the program for hung.
    void pump_events();

    const Input& input() const { return input_; }
    std::pair<std::uint32_t, std::uint32_t> framebuffer_size() const;
    // In window points, as the mouse position is (the framebuffer may be larger).
    std::pair<int, int> size() const;
    bool minimized() const;
    void set_title(const std::string& title);
    // The screen (the options' Resolution and Fullscreen; OpenBL's).
    // Sizes are in pixels. The full-screen sizes the window's display
    // offers, largest first, each once; and its desktop's.
    std::vector<std::pair<std::uint32_t, std::uint32_t>> display_sizes() const;
    std::pair<std::uint32_t, std::uint32_t> desktop_size() const;
    // In a window: its size.
    void set_size(std::uint32_t width, std::uint32_t height);
    // The whole screen: borderless at the desktop's size when width x height
    // is 0 x 0 or the desktop's, else in that display mode (the nearest the
    // display offers). Off: a window again.
    void set_fullscreen(bool on, std::uint32_t width = 0, std::uint32_t height = 0);
    bool fullscreen() const;
    // Alt+Enter went down since the previous poll (the Enter is not pressed).
    bool fullscreen_toggled() const { return fullscreen_toggled_; }
    // Hides the cursor and reports unbounded relative motion while enabled.
    void set_relative_mouse(bool enabled);
    // The controller moves the pointer, which the system does not show then.
    bool pointer_by_pad() const { return gamepad_ && pad_pointer_ && !relative_mouse_; }
    // What its buttons do from the next poll on. As it changes, those held
    // do nothing until they are let go: what closes a menu does not strike
    // a blow in the game behind it. Returns whether it changed.
    bool set_pad_mode(PadMode mode);
    bool has_pad() const { return gamepad_ != nullptr; }
    // A stick moved the pointer in the last poll.
    bool pad_moved_pointer() const { return pad_moved_; }
    // The sticks (left x, y; right x, y; -1 to 1) while Reading; else still.
    const std::array<float, 4>& pad_sticks() const { return pad_sticks_; }
    // How long L has been held while walking about, in seconds.
    float pad_shift_held() const { return pad_shift_; }
    // Puts the pointer there, in window pixels.
    void place_pointer(float x, float y) { input_.place_mouse(x, y); }
    // Typing into a field: Input::text() gets what is typed. On the Switch
    // the system's keyboard comes up for A at a computer and for Y in a
    // menu; what was typed is there on the next poll, with an Enter.
    void set_text_input(bool enabled);
    // The Switch's keyboard for one text, over the game, which waits for it:
    // `text` to begin with, at most `most` bytes. Nothing if cancelled (or
    // where there is no such keyboard: kAsksForText).
    std::optional<std::string> ask_text(const std::string& what, const std::string& text, std::size_t most);
#ifdef __SWITCH__
    static constexpr bool kAsksForText = true;
#else
    static constexpr bool kAsksForText = false;
#endif
    // While held, text input stays on whatever set_text_input asks (the
    // console, over screens that turn it off each frame).
    void hold_text_input(bool held);
    // The system clipboard's text (UTF-8); empty if none.
    std::string clipboard_text() const;
    // Puts UTF-8 text on the system clipboard. Returns false on failure.
    bool set_clipboard_text(const std::string& text);

    // Vulkan integration.
    std::vector<const char*> vulkan_instance_extensions() const;
    // Returns a VkSurfaceKHR for the given VkInstance. Throws on failure.
    std::uint64_t create_vulkan_surface(void* vk_instance) const;

    SDL_Window* handle() const { return window_; }

private:
    // The controller as keys and a mouse (docs: window.cpp's kPadButtons).
    // Returns false once + and - are held together.
    bool poll_gamepad();
    void press_named(std::string_view name, bool down);
#ifdef __SWITCH__
    void ask_for_input();
#endif

    SDL_Window* window_ = nullptr;
    SDL_Gamepad* gamepad_ = nullptr;
    std::vector<std::string_view> pad_held_; // The keys the controller holds down.
    PadMode pad_mode_ = PadMode::Pointer;
    std::uint32_t pad_down_ = 0, pad_blocked_ = 0; // Its buttons: down now, and not heard until let go.
    std::array<float, 4> pad_sticks_{};
    float pad_shift_ = 0, pad_reload_ = 0, pad_repeat_ = 0;
    std::string_view pad_tap_; // A key pressed for this one poll.
    bool pad_moved_ = false;
    std::uint64_t pad_time_ = 0;
    bool relative_mouse_ = false;
    bool pad_pointer_ = false; // The controller was used after the mouse.
    Input input_;
    std::function<void(const void*)> event_hook_;
    bool fullscreen_toggled_ = false;
    bool text_input_ = false, text_input_held_ = false;
    std::optional<std::string> typed_; // From the Switch's keyboard, for the next poll.
};

} // namespace openbl::platform
