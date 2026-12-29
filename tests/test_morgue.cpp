// The dead by their names, as the scripts and the dialogue ask of them
// (vamputil.py's IsDead; vampire.dll 0x102bf3e4 runs MarkAsDead).

#include "test_support.hpp"

#include "openbl/game/session.hpp"
#include "openbl/sim/player.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <string>

using namespace openbl;

namespace {

bool offered(game::Session& s, std::string_view words) {
    const auto& replies = s.dialogue()->replies();
    return std::any_of(replies.begin(), replies.end(),
                       [&](const game::DialogueReply& r) { return r.text.find(words) != std::string::npos; });
}

} // namespace

TEST_CASE("The morgue integration: the vampire hunting Knox killed, saved, and Knox told") {
    const auto dir = test::game_dir();
    if (!dir) {
        MESSAGE("OPENBL_GAME_DIR not set; skipping");
        return;
    }
    const vfs::GameFileSystem gfs(*dir);
    if (!gfs.read("maps/sm_vamparena.bsp") || !gfs.read("maps/sm_asylum_1.bsp")) {
        return;
    }
    std::string text, old;
    {
        game::Session s(gfs, {});
        s.start("sm_vamparena");
        // Knox's job taken, and the explosives brought: Knox is in the Asylum.
        s.scripts().exec("G.Knox_Quest = 5; G.Knox_TT = 1; G.Mercurio_Quest = 2");
        s.scripts().exec("__main__.FindPlayer().SetQuest('Knox Asian', 1)");
        s.advance(0.1);
        REQUIRE(s.world().find("AsianVamp").size() == 1);
        CHECK(s.scripts().eval("__main__.IsDead('AsianVamp')") == "0");
        REQUIRE(s.world().kill_npc(s.world().find("AsianVamp").front(), s.world().player()->id()));
        for (int i = 0; i < 20; ++i) {
            s.advance(0.1);
        }
        CHECK(s.scripts().eval("__main__.IsDead('AsianVamp')") == "1");
        CHECK(s.scripts().eval("__main__.FindPlayer().GetQuestState('Knox Asian')") == "3");
        text = s.save_game({0.0f, 0.0f});
        // As a build before this one saved it: nobody told of the death.
        s.scripts().exec("G.morgue.clear()");
        old = s.save_game({0.0f, 0.0f});
    }
    for (const std::string& saved : {text, old}) {
        game::Session s(gfs, {});
        s.load_game(saved);
        CHECK(s.scripts().eval("__main__.IsDead('AsianVamp')") == "1");
        s.start("sm_asylum_1", *s.world().player()->character());
        for (int i = 0; i < 10; ++i) {
            s.advance(0.1);
        }
        REQUIRE(s.world().find("Knox").size() == 1);
        REQUIRE(s.start_dialogue(s.world().find("Knox").front()));
        REQUIRE(s.dialogue());
        CHECK(offered(s, "I did. You don't have to worry"));
    }
}
