#include "openbl/render/pad_glyphs.hpp"
#include "openbl/ui/pad_focus.hpp"
#include "openbl/ui/pad_text.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

using openbl::render::UiRect;
using openbl::ui::PadFocus;
using openbl::ui::pad_words;
using Target = openbl::render::UiRenderer::Target;

TEST_CASE("the game's words for its keys are said of a controller") {
    CHECK(pad_words("Left-click to continue.", true) == "Press (A) to continue.");
    CHECK(pad_words("left-click to continue", true) == "press (A) to continue");
    CHECK(pad_words("To use Presence, scroll to it using the ] and [ keys or with the mousewheel, then right-click to "
                    "activate it.",
                    true) == "To use Presence, choose it with (Up/Down), then press (ZL) to activate it.");
    CHECK(pad_words("press (F1) until your fists icon is highlighted, and then click the left mouse button.", true) ==
          "press (Left), then (Up/Down), until your fists icon is highlighted, and then press (ZR).");
    CHECK(pad_words("Use the (W), (A), (S) and (D) keys to move.", true) == "Use (L stick) (the left stick) to move.");
    CHECK(pad_words("Press the Use (E) to pick up the lockpick.", true) == "Press (A) to pick up the lockpick.");
    CHECK(pad_words("To access your quest log, press the (L) key.", true) ==
          "To access your quest log, press (-), then (R) to turn to it.");
    CHECK(pad_words("Press CTRL-C to use the Hacking feat", true) == "Press (X) to use the Hacking feat");
    // As pictures.
    CHECK(pad_words("Left-click to continue", false) ==
          std::string("Press ") + openbl::render::pad::kA + " to continue");
    // Other words stay: a click inside one, keys that open doors.
    CHECK(pad_words("The key to the office", true) == "The key to the office");
    CHECK(pad_words("Uneclipsed", true) == "Uneclipsed");
}

TEST_CASE("the D-pad moves over a screen's targets") {
    // Three rows, and two buttons side by side below them.
    const std::vector<Target> targets{{{100, 100, 400, 20}}, {{100, 120, 400, 20}}, {{100, 140, 400, 20}},
                                      {{100, 300, 90, 24}, true}, {{300, 300, 90, 24}}};
    PadFocus focus;
    auto step = focus.update("a", targets, 0, 0, {0, 0}, false);
    REQUIRE(step.pointer); // The one marked, as the screen comes up.
    CHECK(step.pointer->first == doctest::Approx(145));
    CHECK(step.pointer->second == doctest::Approx(312));
    step = focus.update("a", targets, 1, 0, *step.pointer, false);
    REQUIRE(step.pointer);
    CHECK(step.pointer->first == doctest::Approx(345));
    step = focus.update("a", targets, 0, -1, *step.pointer, false);
    REQUIRE(step.pointer);
    CHECK(step.pointer->second == doctest::Approx(150));
    step = focus.update("a", targets, 0, -1, *step.pointer, false);
    step = focus.update("a", targets, 0, -1, *step.pointer, false);
    REQUIRE(step.pointer);
    CHECK(step.pointer->second == doctest::Approx(110));
    // At the top: what scrolls does.
    step = focus.update("a", targets, 0, -1, *step.pointer, false);
    CHECK(!step.pointer);
    CHECK(step.scroll == 1);
    // A stick lets go of it, and the D-pad takes hold again from there.
    focus.update("a", targets, 0, 0, {345, 200}, true);
    CHECK(!focus.focus());
    step = focus.update("a", targets, 0, 1, {345, 200}, false);
    REQUIRE(step.pointer);
    CHECK(step.pointer->second == doctest::Approx(312));
}

TEST_CASE("replies and hotkeys have their ways on the D-pad") {
    using namespace openbl::render;
    CHECK(openbl::ui::reply_glyphs(0) == std::string(1, pad::kUp));
    CHECK(openbl::ui::reply_glyphs(3) == std::string(1, pad::kLeft));
    CHECK(openbl::ui::reply_glyphs(4) == std::string{pad::kL, pad::kUp});
    CHECK(openbl::ui::reply_glyphs(8).empty());
}
